#include "VehicleFeatures.h"
#include "SafeNatives.h"
#include "VehicleList.h"
#include "Logger.h"

#include <cstdio>

namespace {
    void PruneDeadVehicles(TrainerState& state) {
        auto& list = state.spawnedVehicles;
        for (size_t i = 0; i < list.size(); ) {
            if (!SafeNatives::DoesVehicleExist(list[i])) {
                list.erase(list.begin() + static_cast<ptrdiff_t>(i));
            } else {
                ++i;
            }
        }
    }

    void ApplyVehicleProtection(u32 veh, bool protect) {
        SafeNatives::SetCarCanBeDamaged(veh, !protect);
        SafeNatives::SetCarCanBeVisiblyDamaged(veh, !protect);
        SafeNatives::SetCarProofs(veh, protect, protect, protect, protect, protect);
        SafeNatives::SetCanBurstCarTyres(veh, !protect);
        SafeNatives::SetCarStrong(veh, protect);
    }

    void FinalizeSpawn(const VehicleDef& def, u32 modelHash, u32 ped, TrainerState& state,
                       DWORD elapsedMs, u32 frames) {
        if (!ped || !SafeNatives::DoesCharExist(ped) || SafeNatives::IsCharDead(ped)) {
            SafeNatives::MarkModelAsNoLongerNeeded(modelHash);
            TrainerLog::Warn("Player became invalid while loading '%s'; aborting spawn.", def.model);
            return;
        }

        // Enforce FIFO max-5 spawned vehicles.
        PruneDeadVehicles(state);
        while (static_cast<int>(state.spawnedVehicles.size()) >= TrainerState::kMaxSpawnedVehicles) {
            u32 oldest = state.spawnedVehicles.front();
            state.spawnedVehicles.erase(state.spawnedVehicles.begin());
            if (SafeNatives::DoesVehicleExist(oldest)) {
                if (SafeNatives::IsCharInCar(ped, oldest)) {
                    SafeNatives::MarkCarAsNoLongerNeeded(&oldest);
                    TrainerLog::Info("Released oldest spawned vehicle (player inside).");
                } else {
                    SafeNatives::DeleteCar(&oldest);
                    TrainerLog::Info("Deleted oldest spawned vehicle to enforce max-%d cap.",
                                     TrainerState::kMaxSpawnedVehicles);
                }
            }
        }

        f32 forwardOffset = (def.category == VCAT_HELI || def.category == VCAT_BOAT || def.category == VCAT_TRAIN) ? 8.0f : 5.5f;
        f32 upOffset = (def.category == VCAT_HELI) ? 1.5f : 0.6f;

        f32 sx = 0.0f, sy = 0.0f, sz = 0.0f;
        f32 heading = 0.0f;
        if (!SafeNatives::GetOffsetFromCharInWorldCoords(ped, 0.0f, forwardOffset, upOffset, &sx, &sy, &sz)) {
            SafeNatives::MarkModelAsNoLongerNeeded(modelHash);
            TrainerLog::Error("GET_OFFSET_FROM_CHAR_IN_WORLD_COORDS failed.");
            return;
        }
        SafeNatives::GetCharHeading(ped, &heading);

        u32 veh = 0;
        bool created = SafeNatives::CreateCar(modelHash, sx, sy, sz, &veh, true);
        SafeNatives::MarkModelAsNoLongerNeeded(modelHash);

        if (!created || !veh || !SafeNatives::DoesVehicleExist(veh)) {
            TrainerLog::Error("CREATE_CAR failed for '%s'", def.model);
            SafeNatives::PrintNotification("Shree Trainer: Spawn failed.", 2000);
            return;
        }

        SafeNatives::SetCarHeading(veh, heading);
        if (def.category != VCAT_HELI && def.category != VCAT_BOAT) {
            SafeNatives::SetCarOnGroundProperly(veh);
        }

        state.spawnedVehicles.push_back(veh);

        if (state.warpIntoSpawned) {
            SafeNatives::WarpCharIntoCar(ped, veh);
        }

        TrainerLog::Info("Spawned '%s' (handle=0x%x, active=%u/%d, warp=%s, elapsed=%lu ms, frames=%u)",
                         def.model, veh,
                         static_cast<unsigned>(state.spawnedVehicles.size()),
                         TrainerState::kMaxSpawnedVehicles,
                         state.warpIntoSpawned ? "ON" : "OFF",
                         elapsedMs, frames);

        char msg[96];
        _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Shree Trainer: Spawned %s (%u/%d)",
                    def.label, static_cast<unsigned>(state.spawnedVehicles.size()),
                    TrainerState::kMaxSpawnedVehicles);
        SafeNatives::PrintNotification(msg, 2000);
    }
}

namespace VehicleFeatures {

    void CancelPendingSpawn(TrainerState& state, const char* reason) {
        if (!state.pendingSpawn.active) return;
        if (state.pendingSpawn.modelHash) {
            SafeNatives::MarkModelAsNoLongerNeeded(state.pendingSpawn.modelHash);
        }
        TrainerLog::Info("Canceled pending spawn (hash=0x%08x, reason=%s)",
                         state.pendingSpawn.modelHash, reason ? reason : "unspecified");
        state.pendingSpawn.active = false;
        state.pendingSpawn.vehicleIndex = -1;
        state.pendingSpawn.modelHash = 0;
        state.pendingSpawn.frames = 0;
        state.pendingSpawn.forcedLoadAll = false;
    }

    void QueueVehicleSpawn(int vehicleIndex, u32 ped, TrainerState& state) {
        if (vehicleIndex < 0 || vehicleIndex >= kVehicleCount) {
            TrainerLog::Error("QueueVehicleSpawn: invalid index %d", vehicleIndex);
            return;
        }
        if (!ped || !SafeNatives::DoesCharExist(ped) || SafeNatives::IsCharDead(ped)) {
            SafeNatives::PrintNotification("Shree Trainer: Player not ready.", 2000);
            return;
        }

        if (state.pendingSpawn.active) {
            SafeNatives::PrintNotification("Shree Trainer: Still loading previous vehicle...", 1500);
            return;
        }

        // Rate limit: 1 spawn per second.
        DWORD now = GetTickCount();
        if (state.lastSpawnTickMs != 0 && (now - state.lastSpawnTickMs) < TrainerState::kSpawnCooldownMs) {
            SafeNatives::PrintNotification("Shree Trainer: Wait 1s before spawning again.", 1500);
            return;
        }
        state.lastSpawnTickMs = now;

        const VehicleDef& def = kVehicles[vehicleIndex];
        u32 modelHash = SafeNatives::GetHashKey(def.model);
        if (!modelHash) {
            TrainerLog::Error("Failed to hash vehicle model '%s'", def.model);
            SafeNatives::PrintNotification("Shree Trainer: Invalid model hash.", 2000);
            return;
        }

        if (!SafeNatives::IsModelInCdimage(modelHash) || !SafeNatives::IsThisModelAVehicle(modelHash)) {
            TrainerLog::Warn("Model '%s' (%s) not available in current episode/CD image.", def.model, def.source);
            char msg[96];
            _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Shree Trainer: %s unavailable in this episode.", def.model);
            SafeNatives::PrintNotification(msg, 2500);
            return;
        }

        u32 reqBefore = SafeNatives::GetNumStreamingRequests();
        bool reqOk = SafeNatives::RequestModel(modelHash);
        u32 reqAfter = SafeNatives::GetNumStreamingRequests();
        u32 gameTimer = 0;
        SafeNatives::GetGameTimer(&gameTimer);

        TrainerLog::Info("Requesting vehicle '%s' (%s, hash=0x%08x, reqOk=%d, streamReqs=%u->%u)",
                         def.model, def.source, modelHash, reqOk ? 1 : 0, reqBefore, reqAfter);

        if (!reqOk) {
            SafeNatives::PrintNotification("Shree Trainer: RequestModel failed.", 2000);
            return;
        }

        // Fast path: already loaded in memory (e.g. street traffic).
        if (SafeNatives::HasModelLoaded(modelHash)) {
            FinalizeSpawn(def, modelHash, ped, state, 0, 0);
            return;
        }

        state.pendingSpawn.active = true;
        state.pendingSpawn.vehicleIndex = vehicleIndex;
        state.pendingSpawn.modelHash = modelHash;
        state.pendingSpawn.startTickMs = now;
        state.pendingSpawn.startGameTimer = gameTimer;
        state.pendingSpawn.frames = 0;
        state.pendingSpawn.streamReqsBefore = reqBefore;
        state.pendingSpawn.streamReqsAfter = reqAfter;
        state.pendingSpawn.forcedLoadAll = false;

        char msg[96];
        _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Shree Trainer: Loading %s...", def.label);
        SafeNatives::PrintNotification(msg, 2000);
    }

    void TickPendingSpawn(u32 ped, TrainerState& state) {
        auto& ps = state.pendingSpawn;
        if (!ps.active) return;

        ps.frames++;
        DWORD elapsed = GetTickCount() - ps.startTickMs;

        if (SafeNatives::HasModelLoaded(ps.modelHash)) {
            const VehicleDef& def = kVehicles[ps.vehicleIndex];
            u32 hash = ps.modelHash;
            u32 frames = ps.frames;
            ps.active = false;
            ps.vehicleIndex = -1;
            ps.modelHash = 0;
            FinalizeSpawn(def, hash, ped, state, elapsed, frames);
            return;
        }

        // After 750ms, re-request and flush streaming queue once via LOAD_ALL_OBJECTS_NOW.
        if (!ps.forcedLoadAll && elapsed >= 750) {
            ps.forcedLoadAll = true;
            u32 reqNow = SafeNatives::GetNumStreamingRequests();
            TrainerLog::Info("Model 0x%08x still loading at %lu ms (frames=%u, streamReqs=%u); trying LoadAllObjectsNow.",
                             ps.modelHash, elapsed, ps.frames, reqNow);
            SafeNatives::RequestModel(ps.modelHash);
            SafeNatives::LoadAllObjectsNow();
            if (SafeNatives::HasModelLoaded(ps.modelHash)) {
                const VehicleDef& def = kVehicles[ps.vehicleIndex];
                u32 hash = ps.modelHash;
                u32 frames = ps.frames;
                ps.active = false;
                ps.vehicleIndex = -1;
                ps.modelHash = 0;
                FinalizeSpawn(def, hash, ped, state, GetTickCount() - ps.startTickMs, frames);
                return;
            }
        }

        if (elapsed >= TrainerState::kModelLoadTimeoutMs) {
            u32 endTimer = 0;
            SafeNatives::GetGameTimer(&endTimer);
            u32 endReqs = SafeNatives::GetNumStreamingRequests();
            const VehicleDef& def = kVehicles[ps.vehicleIndex];
            TrainerLog::Error("Model load timed out for '%s' (hash=0x%08x, elapsed=%lu ms, frames=%u, gameTimerDelta=%u, streamReqs=%u->%u->%u)",
                              def.model, ps.modelHash, elapsed, ps.frames,
                              (endTimer >= ps.startGameTimer) ? (endTimer - ps.startGameTimer) : 0,
                              ps.streamReqsBefore, ps.streamReqsAfter, endReqs);
            SafeNatives::MarkModelAsNoLongerNeeded(ps.modelHash);
            ps.active = false;
            ps.vehicleIndex = -1;
            ps.modelHash = 0;
            SafeNatives::PrintNotification("Shree Trainer: Model load timed out.", 2500);
        }
    }

    void DeleteLastSpawned(u32 ped, TrainerState& state) {
        PruneDeadVehicles(state);
        if (state.spawnedVehicles.empty()) {
            SafeNatives::PrintNotification("Shree Trainer: No spawned vehicle to delete.", 2000);
            return;
        }

        u32 veh = state.spawnedVehicles.back();
        if (!SafeNatives::DoesVehicleExist(veh)) {
            state.spawnedVehicles.pop_back();
            SafeNatives::PrintNotification("Shree Trainer: Vehicle no longer exists.", 2000);
            return;
        }

        if (ped && SafeNatives::IsCharInCar(ped, veh)) {
            SafeNatives::PrintNotification("Shree Trainer: Exit vehicle first to delete it.", 2500);
            return;
        }

        state.spawnedVehicles.pop_back();
        if (state.lastGodVehicle == veh) {
            ApplyVehicleProtection(veh, false);
            state.lastGodVehicle = 0;
        }

        SafeNatives::DeleteCar(&veh);
        TrainerLog::Info("Deleted last spawned vehicle (remaining=%u).",
                         static_cast<unsigned>(state.spawnedVehicles.size()));
        SafeNatives::PrintNotification("Shree Trainer: Deleted last spawned vehicle.", 2000);
    }

    void ReleaseTrackedVehicles(TrainerState& state) {
        for (u32 veh : state.spawnedVehicles) {
            if (SafeNatives::DoesVehicleExist(veh)) {
                SafeNatives::MarkCarAsNoLongerNeeded(&veh);
            }
        }
        state.spawnedVehicles.clear();
    }

    void RepairAndFlipCurrentVehicle(u32 ped) {
        if (!ped || !SafeNatives::DoesCharExist(ped) || !SafeNatives::IsCharInAnyCar(ped)) {
            SafeNatives::PrintNotification("Shree Trainer: Enter a vehicle first.", 2000);
            return;
        }
        u32 veh = 0;
        if (!SafeNatives::GetCarCharIsUsing(ped, &veh) || !veh || !SafeNatives::DoesVehicleExist(veh)) {
            SafeNatives::PrintNotification("Shree Trainer: Vehicle not found.", 2000);
            return;
        }

        f32 heading = 0.0f;
        if (!SafeNatives::GetCarHeading(veh, &heading)) {
            SafeNatives::GetCharHeading(ped, &heading);
        }

        SafeNatives::FixCar(veh);
        SafeNatives::SetCarHealth(veh, 1000);
        SafeNatives::SetEngineHealth(veh, 1000.0f);
        SafeNatives::SetVehicleDirtLevel(veh, 0.0f);
        SafeNatives::SetCarOnGroundProperly(veh);
        SafeNatives::SetCarHeading(veh, heading);

        TrainerLog::Info("Repaired and flipped vehicle 0x%x (heading=%.1f)", veh, heading);
        SafeNatives::PrintNotification("Shree Trainer: Vehicle repaired & flipped.", 2000);
    }

    void RestoreVehicleGodMode(TrainerState& state) {
        if (state.lastGodVehicle != 0) {
            if (SafeNatives::DoesVehicleExist(state.lastGodVehicle)) {
                ApplyVehicleProtection(state.lastGodVehicle, false);
                TrainerLog::Info("Restored normal damageability on vehicle 0x%x", state.lastGodVehicle);
            }
            state.lastGodVehicle = 0;
        }
    }

    void UpdateVehicleGodMode(u32 ped, TrainerState& state) {
        FeatureHealth& fh = state.health[FEAT_VEH_GODMODE];
        if (!state.vehicleGodMode || fh.disabled) {
            RestoreVehicleGodMode(state);
            return;
        }

        if (!ped || !SafeNatives::DoesCharExist(ped) || !SafeNatives::IsCharInAnyCar(ped)) {
            RestoreVehicleGodMode(state);
            return;
        }

        u32 veh = 0;
        if (!SafeNatives::GetCarCharIsUsing(ped, &veh) || !veh || !SafeNatives::DoesVehicleExist(veh)) {
            fh.RecordError("Vehicle God Mode");
            if (fh.disabled) {
                state.vehicleGodMode = false;
                RestoreVehicleGodMode(state);
                SafeNatives::PrintNotification("Shree Trainer: Vehicle God Mode auto-disabled (errors).", 3000);
            }
            return;
        }

        if (state.lastGodVehicle != 0 && state.lastGodVehicle != veh) {
            if (SafeNatives::DoesVehicleExist(state.lastGodVehicle)) {
                ApplyVehicleProtection(state.lastGodVehicle, false);
            }
            TrainerLog::Info("Vehicle God Mode switched to vehicle 0x%x", veh);
        } else if (state.lastGodVehicle == 0) {
            TrainerLog::Info("Vehicle God Mode active on vehicle 0x%x", veh);
        }

        ApplyVehicleProtection(veh, true);

        // Keep health & engine topped up and auto-fix any deformation if hit hard.
        u32 ch = 1000;
        SafeNatives::GetCarHealth(veh, &ch);
        f32 eh = SafeNatives::GetEngineHealth(veh);
        if (ch < 1000 || eh < 999.0f) {
            SafeNatives::FixCar(veh);
            SafeNatives::SetCarHealth(veh, 1000);
            SafeNatives::SetEngineHealth(veh, 1000.0f);
        }

        state.lastGodVehicle = veh;
        fh.RecordSuccess();
    }

    const char* GetPerfPresetName(int preset) {
        switch (preset) {
            case 0: return "Sport";
            case 1: return "Race";
            case 2: return "Hyper";
            default: return "Sport";
        }
    }

    void UpdatePerformanceBoost(u32 ped, TrainerState& state, bool menuOpen) {
        FeatureHealth& fh = state.health[FEAT_PERF_BOOST];
        bool active = (state.perfBoost || state.extremeBoost) && !fh.disabled;
        if (!active) {
            state.lastPerfTickMs = 0;
            state.lastPerfVeh = 0;
            state.lastPerfLoggedEligible = false;
            state.lastPerfLoggedFired = false;
            return;
        }

        if (state.extremeBoost && state.extremePower <= 1 && !state.perfBoost) {
            // Level 1 = normal (no change).
            return;
        }

        if (!ped || !SafeNatives::DoesCharExist(ped) || !SafeNatives::IsCharInAnyCar(ped)) {
            state.lastPerfTickMs = 0;
            state.lastPerfVeh = 0;
            state.lastPerfLoggedEligible = false;
            state.lastPerfLoggedFired = false;
            return;
        }

        HWND fg = GetForegroundWindow();
        if (!fg) return;
        DWORD fgPid = 0;
        GetWindowThreadProcessId(fg, &fgPid);
        if (fgPid != GetCurrentProcessId()) return;

        u32 veh = 0;
        if (!SafeNatives::GetCarCharIsUsing(ped, &veh) || !veh || !SafeNatives::DoesVehicleExist(veh)) {
            return;
        }

        u32 driver = 0;
        if (!SafeNatives::GetDriverOfCar(veh, &driver) || driver != ped) {
            return;
        }

        struct PerfProfile {
            const char* model;
            bool isBike;
            f32 maxSpeedMs;     // Strong Sport target speed (m/s)
            f32 extraAccelMs2;  // Noticeable extra forward acceleration (m/s^2)
            f32 downforce;      // Gentle local -Z stability push above 30 m/s
            u32 cachedHash;
        };
        static PerfProfile kProfiles[] = {
            // Base IV Hyper/Super/Sports Cars (smooth basic accel, grounded controllable top speed)
            { "infernus",  false, 54.0f, 8.0f, 0.16f, 0 },
            { "turismo",   false, 54.0f, 8.0f, 0.16f, 0 },
            { "comet",     false, 52.0f, 7.5f, 0.15f, 0 },
            { "banshee",   false, 52.0f, 7.5f, 0.15f, 0 },
            { "coquette",  false, 51.0f, 7.0f, 0.14f, 0 },
            { "supergt",   false, 51.0f, 7.2f, 0.15f, 0 },
            { "sultanrs",  false, 52.0f, 7.8f, 0.16f, 0 },
            { "sultan",    false, 48.0f, 6.2f, 0.12f, 0 },
            { "feltzer",   false, 48.0f, 6.2f, 0.12f, 0 },
            // TBoGT Top Cars
            { "bullet",    false, 54.0f, 8.0f, 0.16f, 0 },
            { "f620",      false, 50.0f, 6.8f, 0.14f, 0 },
            { "buffalo",   false, 50.0f, 6.6f, 0.14f, 0 },
            { "superd",    false, 48.0f, 6.0f, 0.12f, 0 },
            { "superd2",   false, 48.0f, 6.0f, 0.12f, 0 },
            // Base IV / TLAD / TBoGT Top Bikes (lower top speed, crisp low-end pickup)
            { "nrg900",    true,  48.0f, 6.8f, 0.10f, 0 },
            { "pcj",       true,  46.0f, 6.2f, 0.09f, 0 },
            { "hakuchou",  true,  48.0f, 7.0f, 0.10f, 0 },
            { "hakuchou2", true,  48.0f, 7.0f, 0.10f, 0 },
            { "bati",      true,  48.0f, 6.8f, 0.10f, 0 },
            { "bati2",     true,  48.0f, 6.8f, 0.10f, 0 },
            { "double",    true,  46.0f, 6.4f, 0.09f, 0 },
            { "double2",   true,  46.0f, 6.4f, 0.09f, 0 },
            { "akuma",     true,  46.0f, 6.4f, 0.09f, 0 },
            { "vader",     true,  45.0f, 6.0f, 0.09f, 0 },
            { "sanchez",   true,  40.0f, 5.5f, 0.07f, 0 },
        };
        static bool s_hashesInit = false;
        if (!s_hashesInit) {
            for (auto& p : kProfiles) p.cachedHash = SafeNatives::GetHashKey(p.model);
            s_hashesInit = true;
        }

        u32 modelHash = 0;
        if (!SafeNatives::GetCarModel(veh, &modelHash) || !modelHash) {
            fh.RecordError("Top Cars/Bikes Boost");
            if (fh.disabled) {
                state.perfBoost = false;
                state.extremeBoost = false;
                SafeNatives::PrintNotification("Shree Trainer: Boost auto-disabled (errors).", 3000);
            }
            return;
        }

        const PerfProfile* prof = nullptr;
        for (const auto& p : kProfiles) {
            if (p.cachedHash == modelHash) {
                prof = &p;
                break;
            }
        }

        if (!prof) {
            state.lastPerfVeh = veh;
            state.lastPerfLoggedEligible = false;
            state.lastPerfLoggedFired = false;
            return;
        }

        if (state.lastPerfVeh != veh || !state.lastPerfLoggedEligible) {
            state.lastPerfVeh = veh;
            state.lastPerfLoggedEligible = true;
            state.lastPerfLoggedFired = false;
            if (state.extremeBoost) {
                TrainerLog::Info("Extreme Boost active on '%s' (power=%d)", prof->model, state.extremePower);
            } else {
                TrainerLog::Info("Top Cars/Bikes Boost active on '%s' (preset=%s)",
                                 prof->model, GetPerfPresetName(state.perfPreset));
            }
        }

        DWORD now = GetTickCount();
        f32 dt = 0.02f;
        if (state.lastPerfTickMs != 0 && now > state.lastPerfTickMs) {
            dt = static_cast<f32>(now - state.lastPerfTickMs) / 1000.0f;
            if (dt > 0.05f) dt = 0.05f;
            if (dt < 0.005f) dt = 0.005f;
        }
        state.lastPerfTickMs = now;

        bool throttleHeld = (GetAsyncKeyState('W') & 0x8000) != 0 ||
                            (!menuOpen && (GetAsyncKeyState(VK_UP) & 0x8000) != 0);
        bool brakeHeld    = ((GetAsyncKeyState('S') & 0x8000) != 0) ||
                            (!menuOpen && (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0) ||
                            ((GetAsyncKeyState(VK_SPACE) & 0x8000) != 0);

        f32 curSpeed = 0.0f;
        SafeNatives::GetCarSpeed(veh, &curSpeed);
        bool upright = SafeNatives::IsCarUpright(veh);
        bool inAir   = SafeNatives::IsCarInAirProper(veh);
        bool onAll   = SafeNatives::IsVehicleOnAllWheels(veh);
        f32 roll = 0.0f;
        SafeNatives::GetCarRoll(veh, &roll);

        if (!throttleHeld || brakeHeld) {
            fh.RecordSuccess();
            return;
        }

        // Strict ground & upright stability gates (confirmed reliable on 1.2.0.43 logs).
        // Prevents mid-air rocket launches and flipping over bumps.
        if (!upright || inAir) {
            fh.RecordSuccess();
            return;
        }
        if (!prof->isBike && !onAll) {
            fh.RecordSuccess();
            return;
        }
        f32 maxRoll = prof->isBike ? 35.0f : 22.0f;
        f32 absRoll = (roll < 0.0f) ? -roll : roll;
        if (absRoll > maxRoll) {
            fh.RecordSuccess();
            return;
        }

        // Only engage once gently rolling forward.
        if (curSpeed < 1.0f) {
            fh.RecordSuccess();
            return;
        }

        f32 speedMult = 1.0f;
        f32 accelMult = 1.0f;
        f32 dfMult    = 1.0f;

        if (state.extremeBoost && state.extremePower >= 2) {
            // Extreme Power 1..5: controllable, planted scaling (no mid-air shove).
            switch (state.extremePower) {
                case 2: speedMult = 1.30f; accelMult = 1.60f; dfMult = 1.5f; break;
                case 3: speedMult = 1.50f; accelMult = 2.10f; dfMult = 2.0f; break;
                case 4: speedMult = 1.70f; accelMult = 2.60f; dfMult = 2.5f; break;
                case 5: speedMult = 1.90f; accelMult = 3.10f; dfMult = 3.0f; break;
                default: break;
            }
        } else {
            // Balanced base-by-base Sport / Race / Hyper tiers.
            if (state.perfPreset == 1)      { speedMult = 1.12f; accelMult = 1.20f; dfMult = 1.2f; }
            else if (state.perfPreset == 2) { speedMult = 1.24f; accelMult = 1.40f; dfMult = 1.4f; }
        }

        f32 targetMax = prof->maxSpeedMs * speedMult;
        f32 accel     = prof->extraAccelMs2 * accelMult;

        if (curSpeed < targetMax) {
            // Focus extra boost on basic launch/mid-range acceleration, smoothly tapering to 0 at top speed
            // so the vehicle stays planted and never surges uncontrollably at high speed.
            f32 ratio = curSpeed / targetMax;
            f32 taper = 1.0f - ratio;
            taper = taper * taper * 1.4f;
            if (taper > 1.0f) taper = 1.0f;
            if (taper < 0.08f) taper = 0.08f;

            f32 launchScale = (curSpeed < 6.0f) ? (0.55f + 0.45f * (curSpeed / 6.0f)) : 1.0f;
            f32 newSpeed = curSpeed + accel * taper * launchScale * dt;
            if (newSpeed > targetMax) newSpeed = targetMax;
            SafeNatives::SetCarForwardSpeed(veh, newSpeed);

            if (!state.lastPerfLoggedFired) {
                state.lastPerfLoggedFired = true;
                TrainerLog::Info("Boost fired on '%s': %.1f -> %.1f m/s (target=%.1f m/s, baseAccel=%.1f, dt=%.3f)",
                                 prof->model, curSpeed, newSpeed, targetMax, accel, dt);
            }
        }

        // Gentle aerodynamic downforce only while grounded above 26 m/s.
        if (curSpeed > 26.0f) {
            f32 df = prof->downforce * dfMult * (curSpeed / 55.0f);
            if (df > 0.55f) df = 0.55f;
            SafeNatives::ApplyForceToCar(veh, 3, 0.0f, 0.0f, -df, 0.0f, 0.0f, 0.0f);
        }

        fh.RecordSuccess();
    }
}
