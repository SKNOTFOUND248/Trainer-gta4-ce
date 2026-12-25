#include "Features.h"
#include "SafeNatives.h"
#include "Logger.h"

#include <cstdio>

namespace {
    // Verified eWeapon values from ScriptHook/ScriptingEnums.h
    struct WeaponDef { u32 id; const char* name; };
    static const WeaponDef kBaseWeapons[] = {
        { 1,  "Baseball Bat" },
        { 3,  "Knife" },
        { 4,  "Grenade" },
        { 5,  "Molotov" },
        { 9,  "Combat Pistol (Deagle)" },
        { 11, "Combat Shotgun" },
        { 13, "SMG (MP5)" },
        { 14, "AK-47" },
        { 15, "M4" },
        { 17, "Combat Sniper (M40A1)" },
        { 18, "RPG" },
    };

    // Verified eWeather values from ScriptHook/ScriptingEnums.h
    static const Features::WeatherDef kWeathers[] = {
        { 0, "Extra Sunny" },
        { 1, "Sunny" },
        { 2, "Sunny Windy" },
        { 3, "Cloudy" },
        { 4, "Raining" },
        { 5, "Drizzle" },
        { 6, "Foggy" },
        { 7, "Lightning" },
    };

    // Verified BLIP_WAYPOINT = 8 from ScriptHook/ScriptingEnums.h
    static constexpr u32 kBlipWaypoint = 8;

    void MoveEntitySafe(u32 ped, u32 veh, f32 x, f32 y, f32 z, bool setGround) {
        SafeNatives::RequestCollisionAtPosn(x, y, z);
        if (veh && SafeNatives::DoesVehicleExist(veh)) {
            SafeNatives::SetCarCoordinates(veh, x, y, z);
            if (setGround) SafeNatives::SetCarOnGroundProperly(veh);
        } else if (ped && SafeNatives::DoesCharExist(ped)) {
            SafeNatives::SetCharCoordinates(ped, x, y, z);
        }
    }
}

namespace Features {

    const WeatherDef* GetWeatherList(int* outCount) {
        if (outCount) *outCount = static_cast<int>(sizeof(kWeathers) / sizeof(kWeathers[0]));
        return kWeathers;
    }

    // ---- Stage 3: Player ----
    void RestorePlayerGodMode(u32 playerIdx, u32 ped, TrainerState& state) {
        if (!state.appliedPlayerGod) return;
        SafeNatives::SetPlayerInvincible(playerIdx, false);
        u32 target = (ped && SafeNatives::DoesCharExist(ped)) ? ped : state.lastGodPed;
        if (target && SafeNatives::DoesCharExist(target)) {
            SafeNatives::SetCharInvincible(target, false);
            SafeNatives::SetCharProofs(target, false, false, false, false, false);
            SafeNatives::SetCharSuffersCriticalHits(target, true);
            SafeNatives::SetCharCanBeKnockedOffBike(target, true);
        }
        state.appliedPlayerGod = false;
        state.lastGodPed = 0;
        TrainerLog::Info("Player God Mode restored to normal.");
    }

    void UpdatePlayerGodMode(u32 playerIdx, u32 ped, TrainerState& state) {
        FeatureHealth& fh = state.health[FEAT_PLAYER_GODMODE];
        if (!state.playerGodMode || fh.disabled) {
            RestorePlayerGodMode(playerIdx, ped, state);
            return;
        }
        if (!ped || !SafeNatives::DoesCharExist(ped)) {
            fh.RecordError("Player God Mode");
            if (fh.disabled) {
                state.playerGodMode = false;
                RestorePlayerGodMode(playerIdx, ped, state);
                SafeNatives::PrintNotification("Shree Trainer: God Mode auto-disabled (errors).", 3000);
            }
            return;
        }

        SafeNatives::SetPlayerInvincible(playerIdx, true);
        SafeNatives::SetCharInvincible(ped, true);
        SafeNatives::SetCharProofs(ped, true, true, true, true, true);
        SafeNatives::SetCharSuffersCriticalHits(ped, false);
        SafeNatives::SetCharCanBeKnockedOffBike(ped, false);
        state.appliedPlayerGod = true;
        state.lastGodPed = ped;
        fh.RecordSuccess();
    }

    void GiveFullHealthAndArmour(u32 playerIdx, u32 ped) {
        if (!ped || !SafeNatives::DoesCharExist(ped) || SafeNatives::IsCharDead(ped)) {
            SafeNatives::PrintNotification("Shree Trainer: Player not ready.", 2000);
            return;
        }
        SafeNatives::SetCharHealth(ped, 200);
        u32 maxArmour = 100;
        SafeNatives::GetPlayerMaxArmour(playerIdx, &maxArmour);
        if (maxArmour < 100 || maxArmour > 200) maxArmour = 100;
        u32 curArmour = 0;
        SafeNatives::GetCharArmour(ped, &curArmour);
        if (curArmour < maxArmour) {
            SafeNatives::AddArmourToChar(ped, maxArmour - curArmour);
        }
        TrainerLog::Info("Restored full health (200) and armour (%u).", maxArmour);
        SafeNatives::PrintNotification("Shree Trainer: Full Health & Armour!", 2000);
    }

    void RestoreNeverWanted(u32 playerIdx, TrainerState& state) {
        if (!state.appliedNeverWanted) return;
        SafeNatives::SetMaxWantedLevel(6);
        SafeNatives::SetPoliceIgnorePlayer(playerIdx, false);
        SafeNatives::SetWantedMultiplier(1.0f);
        state.appliedNeverWanted = false;
        TrainerLog::Info("Never Wanted restored to normal.");
    }

    void UpdateNeverWanted(u32 playerIdx, u32 /*ped*/, TrainerState& state) {
        FeatureHealth& fh = state.health[FEAT_PLAYER_NEVER_WANTED];
        if (!state.neverWanted || fh.disabled) {
            RestoreNeverWanted(playerIdx, state);
            return;
        }
        SafeNatives::ClearWantedLevel(playerIdx);
        SafeNatives::ApplyWantedLevelChangeNow(playerIdx);
        SafeNatives::SetMaxWantedLevel(0);
        SafeNatives::SetPoliceIgnorePlayer(playerIdx, true);
        SafeNatives::SetWantedMultiplier(0.0f);
        state.appliedNeverWanted = true;
        fh.RecordSuccess();
    }

    void ClearWantedNow(u32 playerIdx, u32 ped) {
        SafeNatives::ClearWantedLevel(playerIdx);
        SafeNatives::ApplyWantedLevelChangeNow(playerIdx);
        f32 x = 0.0f, y = 0.0f, z = 0.0f;
        if (ped && SafeNatives::GetCharCoordinates(ped, &x, &y, &z)) {
            SafeNatives::ClearAreaOfCops(x, y, z, 200.0f);
        }
        TrainerLog::Info("Cleared wanted level.");
        SafeNatives::PrintNotification("Shree Trainer: Wanted level cleared.", 2000);
    }

    // ---- Stage 4: Weapons ----
    void GiveAllWeapons(u32 ped) {
        if (!ped || !SafeNatives::DoesCharExist(ped) || SafeNatives::IsCharDead(ped)) {
            SafeNatives::PrintNotification("Shree Trainer: Player not ready.", 2000);
            return;
        }
        for (const auto& w : kBaseWeapons) {
            u32 maxAmmo = 0;
            SafeNatives::GetMaxAmmo(ped, w.id, &maxAmmo);
            if (maxAmmo == 0 || maxAmmo > 9999) maxAmmo = 999;
            SafeNatives::GiveWeaponToChar(ped, w.id, maxAmmo, false);
        }
        TrainerLog::Info("Granted all %u base weapons.", static_cast<unsigned>(sizeof(kBaseWeapons) / sizeof(kBaseWeapons[0])));
        SafeNatives::PrintNotification("Shree Trainer: All weapons given!", 2000);
    }

    void RestoreInfiniteAmmo(TrainerState& state) {
        if (!state.appliedInfAmmo) return;
        SafeNatives::EnableMaxAmmoCap(true);
        state.appliedInfAmmo = false;
        TrainerLog::Info("Infinite Ammo restored to normal.");
    }

    void UpdateInfiniteAmmo(u32 ped, TrainerState& state) {
        FeatureHealth& fh = state.health[FEAT_INF_AMMO];
        if (!state.infiniteAmmo || fh.disabled) {
            RestoreInfiniteAmmo(state);
            return;
        }
        if (!ped || !SafeNatives::DoesCharExist(ped)) {
            fh.RecordError("Infinite Ammo");
            if (fh.disabled) {
                state.infiniteAmmo = false;
                RestoreInfiniteAmmo(state);
                SafeNatives::PrintNotification("Shree Trainer: Infinite Ammo auto-disabled (errors).", 3000);
            }
            return;
        }
        if (!state.appliedInfAmmo) {
            SafeNatives::EnableMaxAmmoCap(false);
            state.appliedInfAmmo = true;
        }
        u32 curWep = 0;
        if (SafeNatives::GetCurrentCharWeapon(ped, &curWep) && curWep != 0) {
            u32 maxClip = 0;
            SafeNatives::GetMaxAmmoInClip(ped, curWep, &maxClip);
            if (maxClip > 0 && maxClip <= 500) {
                SafeNatives::SetAmmoInClip(ped, curWep, maxClip);
            }
            u32 maxAmmo = 0;
            SafeNatives::GetMaxAmmo(ped, curWep, &maxAmmo);
            if (maxAmmo == 0 || maxAmmo > 9999) maxAmmo = 999;
            SafeNatives::SetCharAmmo(ped, curWep, maxAmmo);
        }
        fh.RecordSuccess();
    }

    // ---- Stage 5: World & Teleports ----
    void ShiftTimeHours(int deltaHours) {
        u32 h = 12, m = 0;
        SafeNatives::GetTimeOfDay(&h, &m);
        int nh = (static_cast<int>(h) + deltaHours) % 24;
        if (nh < 0) nh += 24;
        SafeNatives::SetTimeOfDay(static_cast<u32>(nh), m);
        TrainerLog::Info("Time set to %02d:%02u", nh, m);
        char msg[64];
        _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Shree Trainer: Time %02d:%02u", nh, m);
        SafeNatives::PrintNotification(msg, 1500);
    }

    void SetTime(u32 hour, u32 minute) {
        hour %= 24;
        minute %= 60;
        SafeNatives::SetTimeOfDay(hour, minute);
        TrainerLog::Info("Time set to %02u:%02u", hour, minute);
        char msg[64];
        _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Shree Trainer: Time %02u:%02u", hour, minute);
        SafeNatives::PrintNotification(msg, 1500);
    }

    void SetWeather(u32 weatherId, const char* name) {
        SafeNatives::ForceWeatherNow(weatherId);
        TrainerLog::Info("Weather forced to %s (%u)", name ? name : "?", weatherId);
        char msg[64];
        _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Shree Trainer: Weather %s", name ? name : "");
        SafeNatives::PrintNotification(msg, 2000);
    }

    void ClearForcedWeather() {
        SafeNatives::ReleaseWeather();
        TrainerLog::Info("Weather released to natural cycle.");
        SafeNatives::PrintNotification("Shree Trainer: Weather released.", 2000);
    }

    void SaveCurrentPosition(u32 ped, TrainerState& state) {
        if (!ped || !SafeNatives::DoesCharExist(ped)) {
            SafeNatives::PrintNotification("Shree Trainer: Player not ready.", 2000);
            return;
        }
        f32 x = 0.0f, y = 0.0f, z = 0.0f, h = 0.0f;
        if (!SafeNatives::GetCharCoordinates(ped, &x, &y, &z)) {
            SafeNatives::PrintNotification("Shree Trainer: Failed to read position.", 2000);
            return;
        }
        SafeNatives::GetCharHeading(ped, &h);
        state.savedX = x;
        state.savedY = y;
        state.savedZ = z;
        state.savedHeading = h;
        state.hasSavedPos = true;
        TrainerLog::Info("Saved position: (%.2f, %.2f, %.2f) h=%.1f", x, y, z, h);
        char msg[80];
        _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Shree Trainer: Position saved (%.0f, %.0f)", x, y);
        SafeNatives::PrintNotification(msg, 2000);
    }

    void TeleportToSavedPosition(u32 ped, TrainerState& state) {
        if (!state.hasSavedPos) {
            SafeNatives::PrintNotification("Shree Trainer: Save a position first.", 2000);
            return;
        }
        if (!ped || !SafeNatives::DoesCharExist(ped) || SafeNatives::IsCharDead(ped)) {
            SafeNatives::PrintNotification("Shree Trainer: Player not ready.", 2000);
            return;
        }
        u32 veh = 0;
        if (SafeNatives::IsCharInAnyCar(ped)) {
            SafeNatives::GetCarCharIsUsing(ped, &veh);
        }
        MoveEntitySafe(ped, veh, state.savedX, state.savedY, state.savedZ + 0.5f, false);
        TrainerLog::Info("Teleported to saved pos (%.2f, %.2f, %.2f)", state.savedX, state.savedY, state.savedZ);
        SafeNatives::PrintNotification("Shree Trainer: Teleported to saved position.", 2000);
    }

    void CancelPendingTeleport(TrainerState& state) {
        auto& pt = state.pendingTeleport;
        if (!pt.active) return;
        if (pt.ped && SafeNatives::DoesCharExist(pt.ped)) {
            SafeNatives::FreezeCharPosition(pt.ped, false);
        }
        pt.active = false;
        pt.ped = 0;
        pt.veh = 0;
    }

    void StartTeleportToWaypoint(u32 ped, TrainerState& state) {
        if (state.pendingTeleport.active) return;
        if (!ped || !SafeNatives::DoesCharExist(ped) || SafeNatives::IsCharDead(ped)) {
            SafeNatives::PrintNotification("Shree Trainer: Player not ready.", 2000);
            return;
        }
        u32 blip = SafeNatives::GetFirstBlipInfoId(kBlipWaypoint);
        if (!blip || !SafeNatives::DoesBlipExist(blip)) {
            SafeNatives::PrintNotification("Shree Trainer: Set a map waypoint first.", 2000);
            return;
        }
        f32 wx = 0.0f, wy = 0.0f, wz = 0.0f;
        if (!SafeNatives::GetBlipCoords(blip, &wx, &wy, &wz)) {
            SafeNatives::PrintNotification("Shree Trainer: Failed to read waypoint.", 2000);
            return;
        }

        u32 veh = 0;
        if (SafeNatives::IsCharInAnyCar(ped)) {
            SafeNatives::GetCarCharIsUsing(ped, &veh);
        }

        SafeNatives::FreezeCharPosition(ped, true);
        SafeNatives::RequestCollisionAtPosn(wx, wy, 20.0f);
        SafeNatives::LoadScene(wx, wy, 20.0f);
        MoveEntitySafe(ped, veh, wx, wy, 40.0f, false);

        state.pendingTeleport.active = true;
        state.pendingTeleport.x = wx;
        state.pendingTeleport.y = wy;
        state.pendingTeleport.probeZ = 800.0f;
        state.pendingTeleport.ped = ped;
        state.pendingTeleport.veh = veh;
        state.pendingTeleport.startTickMs = GetTickCount();
        state.pendingTeleport.attempts = 0;

        TrainerLog::Info("Waypoint teleport started -> (%.1f, %.1f)", wx, wy);
        SafeNatives::PrintNotification("Shree Trainer: Teleporting to waypoint...", 2000);
    }

    void TickPendingTeleport(TrainerState& state) {
        auto& pt = state.pendingTeleport;
        if (!pt.active) return;

        if (!pt.ped || !SafeNatives::DoesCharExist(pt.ped) || SafeNatives::IsCharDead(pt.ped)) {
            CancelPendingTeleport(state);
            return;
        }

        pt.attempts++;
        f32 gz = 0.0f;
        SafeNatives::RequestCollisionAtPosn(pt.x, pt.y, 20.0f);
        SafeNatives::GetGroundZFor3DCoord(pt.x, pt.y, pt.probeZ, &gz);

        if (gz > 0.1f || gz < -1.0f) {
            MoveEntitySafe(pt.ped, pt.veh, pt.x, pt.y, gz + 1.5f, pt.veh != 0);
            SafeNatives::FreezeCharPosition(pt.ped, false);
            TrainerLog::Info("Waypoint teleport complete: (%.1f, %.1f, %.1f) in %d frames", pt.x, pt.y, gz + 1.5f, pt.attempts);
            SafeNatives::PrintNotification("Shree Trainer: Teleported to waypoint!", 2000);
            pt.active = false;
            return;
        }

        if ((GetTickCount() - pt.startTickMs) >= 2500) {
            // Safe fallback so player is never left frozen.
            MoveEntitySafe(pt.ped, pt.veh, pt.x, pt.y, 25.0f, pt.veh != 0);
            SafeNatives::FreezeCharPosition(pt.ped, false);
            TrainerLog::Warn("Waypoint ground-Z timed out; placed at safe height Z=25.");
            SafeNatives::PrintNotification("Shree Trainer: Waypoint Z fallback (25m).", 2500);
            pt.active = false;
        }
    }

    void RestoreAll(u32 playerIdx, u32 ped, TrainerState& state) {
        CancelPendingTeleport(state);
        RestorePlayerGodMode(playerIdx, ped, state);
        RestoreNeverWanted(playerIdx, state);
        RestoreInfiniteAmmo(state);
    }
}
