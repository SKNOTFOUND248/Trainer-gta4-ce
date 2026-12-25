#pragma once

#include <windows.h>
#include <vector>
#include "Types.h"
#include "Logger.h"

enum FeatureId {
    FEAT_VEH_GODMODE = 0,
    FEAT_PLAYER_GODMODE,
    FEAT_PLAYER_NEVER_WANTED,
    FEAT_INF_AMMO,
    FEAT_PERF_BOOST,
    FEAT_COUNT
};

struct FeatureHealth {
    int consecutiveErrors = 0;
    bool disabled = false;

    void RecordSuccess() {
        consecutiveErrors = 0;
    }

    void RecordError(const char* name) {
        consecutiveErrors++;
        if (consecutiveErrors >= 3 && !disabled) {
            disabled = true;
            TrainerLog::Error("Feature '%s' auto-disabled after 3 consecutive errors.", name);
        }
    }

    void Reset() {
        consecutiveErrors = 0;
        disabled = false;
    }
};

struct TrainerState {
    // All toggles strictly start OFF.
    bool warpIntoSpawned = false;
    bool vehicleGodMode = false;
    bool perfBoost = false;
    int perfPreset = 0; // 0=Sport (1.0x), 1=Race (1.25x), 2=Hyper (1.50x)
    bool extremeBoost = false;
    int extremePower = 1; // 1=Normal (no change), 2..5=progressive extreme power
    DWORD lastPerfTickMs = 0;
    u32 lastPerfVeh = 0;
    bool lastPerfLoggedEligible = false;
    bool lastPerfLoggedFired = false;
    bool playerGodMode = false;
    bool neverWanted = false;
    bool infiniteAmmo = false;

    // Track applied states so we restore cleanly only when transitioning OFF.
    u32 lastGodVehicle = 0;
    bool appliedPlayerGod = false;
    u32 lastGodPed = 0;
    bool appliedNeverWanted = false;
    bool appliedInfAmmo = false;

    // Tracked spawned vehicles (FIFO, capped at 5).
    std::vector<u32> spawnedVehicles;
    DWORD lastSpawnTickMs = 0;
    static constexpr int kMaxSpawnedVehicles = 5;
    static constexpr DWORD kSpawnCooldownMs = 1000;
    static constexpr DWORD kModelLoadTimeoutMs = 6000;

    // Non-blocking pending vehicle spawn state (uses ScriptThread::Wait(0) in RunScript).
    struct PendingSpawn {
        bool active = false;
        int vehicleIndex = -1;
        u32 modelHash = 0;
        DWORD startTickMs = 0;
        u32 startGameTimer = 0;
        u32 frames = 0;
        u32 streamReqsBefore = 0;
        u32 streamReqsAfter = 0;
        bool forcedLoadAll = false;
    } pendingSpawn;

    // Saved position for Teleport Back (in-memory).
    bool hasSavedPos = false;
    f32 savedX = 0.0f;
    f32 savedY = 0.0f;
    f32 savedZ = 0.0f;
    f32 savedHeading = 0.0f;

    // Non-blocking waypoint ground-Z probe.
    struct PendingTeleport {
        bool active = false;
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 probeZ = 800.0f;
        u32 ped = 0;
        u32 veh = 0;
        DWORD startTickMs = 0;
        int attempts = 0;
    } pendingTeleport;

    FeatureHealth health[FEAT_COUNT];

    // Game-state tracking for automatic reset on save load / death / arrest / episode switch.
    bool initializedTracking = false;
    bool wasDead = false;
    bool wasArrested = false;
    bool wasFadedOut = false;
    u32 lastEpisode = 0;
    u32 lastGameTimer = 0;

    void ResetAllToggles(const char* reason) {
        warpIntoSpawned = false;
        vehicleGodMode = false;
        perfBoost = false;
        perfPreset = 0;
        extremeBoost = false;
        extremePower = 1;
        lastPerfTickMs = 0;
        lastPerfVeh = 0;
        lastPerfLoggedEligible = false;
        lastPerfLoggedFired = false;
        playerGodMode = false;
        neverWanted = false;
        infiniteAmmo = false;
        for (int i = 0; i < FEAT_COUNT; ++i) {
            health[i].Reset();
        }
        TrainerLog::Info("ResetAllToggles executed (reason: %s)", reason ? reason : "unspecified");
    }

    bool CheckAndResetOnStateChange(bool isDead, bool isArrested, bool isFadedOut, u32 episode, u32 gameTimer) {
        if (!initializedTracking) {
            initializedTracking = true;
            wasDead = isDead;
            wasArrested = isArrested;
            wasFadedOut = isFadedOut;
            lastEpisode = episode;
            lastGameTimer = gameTimer;
            return false;
        }

        const char* reason = nullptr;
        if (episode != lastEpisode) {
            reason = "episode change";
        } else if (gameTimer > 0 && lastGameTimer > 0 && gameTimer + 2000 < lastGameTimer) {
            reason = "save load / timer reset";
        } else if (isDead && !wasDead) {
            reason = "player death";
        } else if (isArrested && !wasArrested) {
            reason = "player arrest";
        } else if (wasFadedOut && !isFadedOut) {
            reason = "screen fade-in transition";
        }

        wasDead = isDead;
        wasArrested = isArrested;
        wasFadedOut = isFadedOut;
        lastEpisode = episode;
        lastGameTimer = gameTimer;

        if (reason) {
            ResetAllToggles(reason);
            return true;
        }
        return false;
    }
};
