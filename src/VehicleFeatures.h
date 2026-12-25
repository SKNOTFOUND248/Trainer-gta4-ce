#pragma once

#include "TrainerState.h"

namespace VehicleFeatures {
    // Queues kVehicles[vehicleIndex] for non-blocking streaming & spawn inside RunScript().
    void QueueVehicleSpawn(int vehicleIndex, u32 ped, TrainerState& state);

    // Advances pending spawn once per ScriptThread frame; never blocks with ScriptingHelpers::Wait.
    void TickPendingSpawn(u32 ped, TrainerState& state);

    // Cancels any pending spawn and releases its requested model handle.
    void CancelPendingSpawn(TrainerState& state, const char* reason);

    // Deletes the most recently spawned tracked vehicle (if still existing).
    void DeleteLastSpawned(u32 ped, TrainerState& state);

    // Releases tracked vehicle handles on episode switch/reset without despawning the car you're driving.
    void ReleaseTrackedVehicles(TrainerState& state);

    // Repairs engine/body, cleans dirt, and flips the player's current vehicle upright.
    void RepairAndFlipCurrentVehicle(u32 ped);

    // Applies or restores Vehicle God Mode cleanly for the current frame.
    void UpdateVehicleGodMode(u32 ped, TrainerState& state);

    // Restores normal damageability to lastGodVehicle (called on toggle off / Reset All / thread kill).
    void RestoreVehicleGodMode(TrainerState& state);

    // Smooth, handling-safe top speed & acceleration boost ONLY for whitelisted top cars & bikes.
    // Never edits handling.dat or any game file.
    void UpdatePerformanceBoost(u32 ped, TrainerState& state, bool menuOpen);
    const char* GetPerfPresetName(int preset);
}
