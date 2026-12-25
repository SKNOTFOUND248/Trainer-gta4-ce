#include <windows.h>
#include <cstdio>

#include "ScriptHookManager.h"
#include "ScriptThread.h"
#include "Logger.h"
#include "VersionCheck.h"
#include "SafeNatives.h"
#include "TrainerState.h"
#include "VehicleFeatures.h"
#include "Features.h"
#include "Favorites.h"
#include "Menu.h"

namespace {
    char g_versionStr[32] = "unknown";
    bool g_versionOk = false;
    HMODULE g_selfModule = NULL;

    void InitPaths() {
        char dir[MAX_PATH] = { 0 };
        DWORD n = GetModuleFileNameA(NULL, dir, MAX_PATH);
        if (n > 0 && n < MAX_PATH) {
            char* slash = strrchr(dir, '\\');
            if (slash) {
                *(slash + 1) = '\0';
                char logPath[MAX_PATH];
                _snprintf_s(logPath, sizeof(logPath), _TRUNCATE, "%sLibertyTrainer.log", dir);
                TrainerLog::Init(logPath);

                char favPath[MAX_PATH];
                _snprintf_s(favPath, sizeof(favPath), _TRUNCATE, "%sShreeTrainer_Favorites.ini", dir);
                Favorites::Init(favPath);
                return;
            }
        }
        TrainerLog::Init("LibertyTrainer.log");
        Favorites::Init("ShreeTrainer_Favorites.ini");
    }
}

class ShreeTrainerThread : public ScriptThread {
private:
    TrainerState m_state;
    TrainerMenu m_menu;
    bool m_notifiedReady = false;
    bool m_onlineWarned = false;

public:
    ShreeTrainerThread() : m_menu(m_state) {
        SetName(const_cast<char*>("ShreeTrainer"));
    }

protected:
    void OnStart() override {
        TrainerLog::Info("=== Shree Trainer v1.0 (Final Build) Started ===");
        TrainerLog::Info("Game version verified: %s", g_versionStr);
        TrainerLog::Info("ScriptHook version: %s (0x%x)",
                         ScriptHookManager::GetScriptHookVersionIdentifier(),
                         ScriptHookManager::GetScriptHookVersion());
    }

    void OnKill() override {
        u32 playerIdx = SafeNatives::ConvertIntToPlayerIndex(SafeNatives::GetPlayerId());
        u32 ped = 0;
        SafeNatives::GetPlayerChar(playerIdx, &ped);
        VehicleFeatures::CancelPendingSpawn(m_state, "script thread killed");
        VehicleFeatures::RestoreVehicleGodMode(m_state);
        VehicleFeatures::ReleaseTrackedVehicles(m_state);
        Features::RestoreAll(playerIdx, ped, m_state);
        m_state.ResetAllToggles("script thread killed");
        TrainerLog::Info("Shree Trainer thread stopped cleanly.");
    }

    void RunScript() override {
        while (IsThreadAlive()) {
            bool menuOpen = m_menu.IsOpen();

            // Strictly single-player offline only.
            if (SafeNatives::IsPlayerOnline() || SafeNatives::IsNetworkSession()) {
                if (!m_onlineWarned) {
                    TrainerLog::Warn("Online/network session detected; trainer suspended.");
                    m_onlineWarned = true;
                }
                if (m_menu.IsOpen()) m_menu.Close();
                u32 pidx = SafeNatives::ConvertIntToPlayerIndex(SafeNatives::GetPlayerId());
                u32 pped = 0;
                SafeNatives::GetPlayerChar(pidx, &pped);
                VehicleFeatures::CancelPendingSpawn(m_state, "online session");
                VehicleFeatures::RestoreVehicleGodMode(m_state);
                Features::RestoreAll(pidx, pped, m_state);
                m_state.ResetAllToggles("online session detected");
                Wait(1000);
                continue;
            }
            m_onlineWarned = false;

            u32 playerId = SafeNatives::GetPlayerId();
            u32 playerIdx = SafeNatives::ConvertIntToPlayerIndex(playerId);
            u32 ped = 0;
            SafeNatives::GetPlayerChar(playerIdx, &ped);

            bool playing = SafeNatives::IsPlayerPlaying(playerIdx);
            bool dead = SafeNatives::IsPlayerDead(playerIdx) || !SafeNatives::DoesCharExist(ped) || SafeNatives::IsCharDead(ped);
            bool arrested = SafeNatives::IsPlayerBeingArrested();
            bool fadedOut = SafeNatives::IsScreenFadedOut();
            bool fading = SafeNatives::IsScreenFading() || SafeNatives::IsScreenFadingOut();
            bool paused = SafeNatives::IsPauseMenuActive();
            bool cutsceneActive = !SafeNatives::HasCutsceneFinished();
            u32 episode = SafeNatives::GetCurrentEpisode();
            u32 gameTimer = 0;
            SafeNatives::GetGameTimer(&gameTimer);

            if (m_state.CheckAndResetOnStateChange(dead, arrested, fadedOut, episode, gameTimer)) {
                VehicleFeatures::CancelPendingSpawn(m_state, "state reset");
                VehicleFeatures::RestoreVehicleGodMode(m_state);
                VehicleFeatures::ReleaseTrackedVehicles(m_state);
                Features::RestoreAll(playerIdx, ped, m_state);
            }

            bool playerOk = playing && !dead && !arrested;

            if (!m_notifiedReady && playerOk && !fadedOut && !cutsceneActive && !paused) {
                m_notifiedReady = true;
                TrainerLog::Info("Player ready in episode %u. Press F5 to open Shree Trainer.", episode);
                SafeNatives::PrintNotification("Shree Trainer loaded. Press F5.", 3500);
            }

            if (paused || fadedOut || fading || dead || arrested || cutsceneActive) {
                if (m_menu.IsOpen()) m_menu.Close();
                Features::CancelPendingTeleport(m_state);
                Wait(100);
                continue;
            }

            // Advance non-blocking operations & active per-frame toggles.
            VehicleFeatures::TickPendingSpawn(ped, m_state);
            Features::TickPendingTeleport(m_state);
            VehicleFeatures::UpdateVehicleGodMode(ped, m_state);
            VehicleFeatures::UpdatePerformanceBoost(ped, m_state, m_menu.IsOpen());
            Features::UpdatePlayerGodMode(playerIdx, ped, m_state);
            Features::UpdateNeverWanted(playerIdx, ped, m_state);
            Features::UpdateInfiniteAmmo(ped, m_state);

            m_menu.UpdateInput(playerIdx, ped);
            bool fastLoop = menuOpen || m_menu.IsOpen() || m_state.pendingSpawn.active || m_state.pendingTeleport.active || m_state.perfBoost || m_state.extremeBoost;
            bool anyToggle = m_state.vehicleGodMode || m_state.playerGodMode || m_state.neverWanted || m_state.infiniteAmmo;

            if (m_menu.IsOpen()) {
                m_menu.Draw(g_versionStr, episode, playerOk);
                Wait(0);
            } else {
                Wait(fastLoop ? 0 : (anyToggle ? 20 : 50));
            }
        }
    }
};

static ShreeTrainerThread g_trainerThread;

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID /*reserved*/) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_selfModule = hModule;
        DisableThreadLibraryCalls(hModule);

        VersionCheck::GameVersionInfo ver = VersionCheck::ReadMainExeVersion();
        VersionCheck::FormatVersion(ver, g_versionStr, sizeof(g_versionStr));
        g_versionOk = VersionCheck::IsSupportedVersion(ver);

        InitPaths();

        if (!g_versionOk) {
            TrainerLog::Error("REFUSING TO LOAD: Expected GTAIV.exe 1.2.0.43, detected %s.", g_versionStr);
            return TRUE;
        }

        if (!GetModuleHandleA("ScriptHook.dll")) {
            TrainerLog::Error("REFUSING TO LOAD: ScriptHook.dll is not loaded in process.");
            return TRUE;
        }

        TrainerLog::Info("GTAIV.exe version %s matched. Registering Shree Trainer thread.", g_versionStr);
        ScriptHookManager::RegisterThread(&g_trainerThread, hModule);
    } else if (reason == DLL_PROCESS_DETACH) {
        if (g_versionOk) {
            TrainerLog::Info("Shree Trainer unloading.");
        }
    }
    return TRUE;
}
