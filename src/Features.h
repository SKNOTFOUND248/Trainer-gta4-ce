#pragma once

#include "TrainerState.h"

namespace Features {
    // Player (Stage 3)
    void UpdatePlayerGodMode(u32 playerIdx, u32 ped, TrainerState& state);
    void RestorePlayerGodMode(u32 playerIdx, u32 ped, TrainerState& state);
    void GiveFullHealthAndArmour(u32 playerIdx, u32 ped);
    void UpdateNeverWanted(u32 playerIdx, u32 ped, TrainerState& state);
    void RestoreNeverWanted(u32 playerIdx, TrainerState& state);
    void ClearWantedNow(u32 playerIdx, u32 ped);

    // Weapons (Stage 4)
    void GiveAllWeapons(u32 ped);
    void UpdateInfiniteAmmo(u32 ped, TrainerState& state);
    void RestoreInfiniteAmmo(TrainerState& state);

    // World (Stage 5)
    void ShiftTimeHours(int deltaHours);
    void SetTime(u32 hour, u32 minute);
    void SetWeather(u32 weatherId, const char* name);
    void ClearForcedWeather();
    void SaveCurrentPosition(u32 ped, TrainerState& state);
    void TeleportToSavedPosition(u32 ped, TrainerState& state);
    void StartTeleportToWaypoint(u32 ped, TrainerState& state);
    void TickPendingTeleport(TrainerState& state);
    void CancelPendingTeleport(TrainerState& state);

    // Restores every toggleable Player/Weapon effect cleanly.
    void RestoreAll(u32 playerIdx, u32 ped, TrainerState& state);

    struct WeatherDef {
        u32 id;
        const char* name;
    };
    const WeatherDef* GetWeatherList(int* outCount);
}
