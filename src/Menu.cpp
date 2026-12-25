#include "Menu.h"
#include "SafeNatives.h"
#include "VehicleList.h"
#include "VehicleFeatures.h"
#include "Features.h"
#include "Favorites.h"
#include "Logger.h"

#include <windows.h>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>

namespace {
    enum MenuAction {
        ACT_NONE = 0,
        ACT_OPEN_FAVORITES,
        ACT_OPEN_VEH_SEARCH_MAIN,
        ACT_OPEN_VEH_SEARCH_VEH,
        ACT_OPEN_VEHICLES,
        ACT_OPEN_VEH_CATEGORIES,
        ACT_OPEN_VEH_CATEGORY_LIST,
        ACT_SPAWN_VEHICLE,
        ACT_TOGGLE_WARP_SPAWNED,
        ACT_DELETE_LAST_SPAWNED,
        ACT_REPAIR_FLIP_VEHICLE,
        ACT_TOGGLE_VEH_GODMODE,
        ACT_TOGGLE_PERF_BOOST,
        ACT_CYCLE_PERF_PRESET,
        ACT_TOGGLE_EXTREME_BOOST,
        ACT_CYCLE_EXTREME_POWER,
        ACT_OPEN_PLAYER,
        ACT_TOGGLE_PLAYER_GODMODE,
        ACT_FULL_HEALTH_ARMOUR,
        ACT_TOGGLE_NEVER_WANTED,
        ACT_CLEAR_WANTED,
        ACT_OPEN_WEAPONS,
        ACT_GIVE_ALL_WEAPONS,
        ACT_TOGGLE_INF_AMMO,
        ACT_OPEN_WORLD,
        ACT_OPEN_WEATHER,
        ACT_TIME_PLUS_1,
        ACT_TIME_MINUS_1,
        ACT_TIME_NOON,
        ACT_TIME_MIDNIGHT,
        ACT_SET_WEATHER,
        ACT_CLEAR_WEATHER,
        ACT_SAVE_POS,
        ACT_TELEPORT_SAVED,
        ACT_TELEPORT_WAYPOINT,
        ACT_OPEN_STATUS,
        ACT_RESET_ALL,
        ACT_BACK_MAIN,
        ACT_BACK_VEHICLES,
        ACT_BACK_VEH_CATEGORIES,
        ACT_BACK_WORLD,
    };

    bool IsGameForeground() {
        HWND fg = GetForegroundWindow();
        if (!fg) return false;
        DWORD fgPid = 0;
        GetWindowThreadProcessId(fg, &fgPid);
        return fgPid == GetCurrentProcessId();
    }

    const char* EpisodeLabel(u32 ep) {
        switch (ep) {
            case 0: return "IV";
            case 1: return "TLAD";
            case 2: return "TBoGT";
            default: return "Unknown";
        }
    }

    int CountVehiclesInCategory(int cat) {
        int n = 0;
        for (int i = 0; i < kVehicleCount; ++i) {
            if (static_cast<int>(kVehicles[i].category) == cat) n++;
        }
        return n;
    }

    bool ContainsCaseInsensitive(const char* haystack, const char* needle) {
        if (!needle || !needle[0]) return true;
        if (!haystack) return false;
        size_t nLen = strlen(needle);
        size_t hLen = strlen(haystack);
        if (nLen > hLen) return false;
        for (size_t i = 0; i + nLen <= hLen; ++i) {
            bool match = true;
            for (size_t j = 0; j < nLen; ++j) {
                if (tolower(static_cast<unsigned char>(haystack[i + j])) !=
                    tolower(static_cast<unsigned char>(needle[j]))) {
                    match = false;
                    break;
                }
            }
            if (match) return true;
        }
        return false;
    }

    int FindVehicleIndexByModel(const char* model) {
        for (int i = 0; i < kVehicleCount; ++i) {
            if (_stricmp(kVehicles[i].model, model) == 0) return i;
        }
        return -1;
    }

    struct FavActionMeta {
        const char* key;
        const char* label;
        int actionId;
        int payload;
    };

    static const FavActionMeta kFavActions[] = {
        { "act:warp_spawned",  "Warp Into Spawned",     ACT_TOGGLE_WARP_SPAWNED,  0 },
        { "act:delete_last",   "Delete Last Spawned",   ACT_DELETE_LAST_SPAWNED,  0 },
        { "act:repair_flip",   "Repair & Flip Vehicle", ACT_REPAIR_FLIP_VEHICLE,  0 },
        { "act:veh_god",       "Vehicle God Mode",      ACT_TOGGLE_VEH_GODMODE,   0 },
        { "act:perf_boost",    "Top Cars/Bikes Boost",  ACT_TOGGLE_PERF_BOOST,    0 },
        { "act:extreme_boost", "Extreme Boost",         ACT_TOGGLE_EXTREME_BOOST, 0 },
        { "act:player_god",    "Player God Mode",       ACT_TOGGLE_PLAYER_GODMODE,0 },
        { "act:full_hp",       "Full Health & Armour",  ACT_FULL_HEALTH_ARMOUR,   0 },
        { "act:never_wanted",  "Never Wanted",          ACT_TOGGLE_NEVER_WANTED,  0 },
        { "act:clear_wanted",  "Clear Wanted Level",    ACT_CLEAR_WANTED,         0 },
        { "act:all_weapons",   "Give All Weapons",      ACT_GIVE_ALL_WEAPONS,     0 },
        { "act:inf_ammo",      "Infinite Ammo",         ACT_TOGGLE_INF_AMMO,      0 },
        { "act:time_plus1",    "Time: +1 Hour",         ACT_TIME_PLUS_1,          0 },
        { "act:time_minus1",   "Time: -1 Hour",         ACT_TIME_MINUS_1,         0 },
        { "act:time_noon",     "Time: Noon (12:00)",    ACT_TIME_NOON,            0 },
        { "act:time_midnight", "Time: Midnight (00:00)",ACT_TIME_MIDNIGHT,        0 },
        { "act:clear_weather", "Release Weather",       ACT_CLEAR_WEATHER,        0 },
        { "act:save_pos",      "Save Position",         ACT_SAVE_POS,             0 },
        { "act:tp_saved",      "Teleport to Saved Pos", ACT_TELEPORT_SAVED,       0 },
        { "act:tp_waypoint",   "Teleport to Waypoint",  ACT_TELEPORT_WAYPOINT,    0 },
        { "act:reset_all",     "Reset All",             ACT_RESET_ALL,            0 },
    };

    const FavActionMeta* FindFavAction(const char* key) {
        for (const auto& a : kFavActions) {
            if (strcmp(a.key, key) == 0) return &a;
        }
        return nullptr;
    }
}

TrainerMenu::TrainerMenu(TrainerState& state)
    : m_state(state) {
    for (int i = 0; i < 8; ++i) m_statusBuf[i][0] = '\0';
    for (int i = 0; i < 48; ++i) {
        m_dynLabel[i][0] = '\0';
        m_dynTag[i][0] = '\0';
    }
}

void TrainerMenu::ToggleOpen() {
    m_open = !m_open;
    if (m_open) {
        m_page = PAGE_MAIN;
        m_selected = 0;
        m_scroll = 0;
        TrainerLog::Info("Menu opened");
    } else {
        TrainerLog::Info("Menu closed");
    }
}

void TrainerMenu::Close() {
    if (m_open) {
        m_open = false;
        TrainerLog::Info("Menu closed");
    }
}

bool TrainerMenu::WasKeyJustPressed(int vk) {
    if (vk < 0 || vk >= 256) return false;
    bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
    bool justPressed = down && !m_keyPrev[vk];
    m_keyPrev[vk] = down;
    return justPressed;
}

void TrainerMenu::UpdateSearchTyping() {
    bool changed = false;
    for (int vk = 'A'; vk <= 'Z'; ++vk) {
        if (WasKeyJustPressed(vk) && m_searchLen < 24) {
            m_searchQuery[m_searchLen++] = static_cast<char>(tolower(vk));
            m_searchQuery[m_searchLen] = '\0';
            changed = true;
        }
    }
    for (int vk = '0'; vk <= '9'; ++vk) {
        if (WasKeyJustPressed(vk) && m_searchLen < 24) {
            m_searchQuery[m_searchLen++] = static_cast<char>(vk);
            m_searchQuery[m_searchLen] = '\0';
            changed = true;
        }
    }
    if (WasKeyJustPressed(VK_SPACE) && m_searchLen < 24) {
        m_searchQuery[m_searchLen++] = ' ';
        m_searchQuery[m_searchLen] = '\0';
        changed = true;
    }
    if (WasKeyJustPressed(VK_OEM_MINUS) && m_searchLen < 24) {
        m_searchQuery[m_searchLen++] = '_';
        m_searchQuery[m_searchLen] = '\0';
        changed = true;
    }
    if (changed) {
        m_selected = 0;
        m_scroll = 0;
    }
}

void TrainerMenu::UpdateInput(u32 playerIdx, u32 ped) {
    if (!IsGameForeground()) {
        for (int i = 0; i < 256; ++i) m_keyPrev[i] = false;
        return;
    }

    if (WasKeyJustPressed(VK_F5)) {
        ToggleOpen();
        return;
    }

    // Search page uses dedicated typing input so A-Z / 0-9 filter live.
    if (m_open && m_page == PAGE_VEHICLE_SEARCH) {
        bool up     = WasKeyJustPressed(VK_UP);
        bool down   = WasKeyJustPressed(VK_DOWN);
        bool accept = WasKeyJustPressed(VK_RETURN);
        bool favBtn = WasKeyJustPressed(VK_INSERT) || WasKeyJustPressed(VK_ADD);
        bool esc    = WasKeyJustPressed(VK_ESCAPE);
        bool bksp   = WasKeyJustPressed(VK_BACK);

        UpdateSearchTyping();

        if (m_itemCount <= 0) m_itemCount = 1;
        if (up) {
            m_selected = (m_selected - 1 + m_itemCount) % m_itemCount;
        } else if (down) {
            m_selected = (m_selected + 1) % m_itemCount;
        } else if (accept) {
            if (m_selected >= 0 && m_selected < m_itemCount) {
                ExecuteItem(m_items[m_selected].actionId, m_items[m_selected].payload, playerIdx, ped);
            }
        } else if (favBtn) {
            if (m_selected >= 0 && m_selected < m_itemCount && m_items[m_selected].favKey) {
                bool added = Favorites::Toggle(m_items[m_selected].favKey, m_items[m_selected].label);
                char msg[96];
                _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Shree Trainer: %s %s",
                            m_items[m_selected].label, added ? "added to Favorites" : "removed from Favorites");
                SafeNatives::PrintNotification(msg, 1800);
            }
        } else if (esc) {
            m_page = m_searchReturnPage;
            m_selected = 0;
            m_scroll = 0;
        } else if (bksp) {
            if (m_searchLen > 0) {
                m_searchQuery[--m_searchLen] = '\0';
                m_selected = 0;
                m_scroll = 0;
            } else {
                m_page = m_searchReturnPage;
                m_selected = 0;
                m_scroll = 0;
            }
        }

        if (m_selected < m_scroll) m_scroll = m_selected;
        else if (m_selected >= m_scroll + kMaxVisibleRows) m_scroll = m_selected - kMaxVisibleRows + 1;
        if (m_scroll < 0) m_scroll = 0;
        return;
    }

    bool up     = WasKeyJustPressed(VK_UP)     || WasKeyJustPressed(VK_NUMPAD8);
    bool down   = WasKeyJustPressed(VK_DOWN)   || WasKeyJustPressed(VK_NUMPAD2);
    bool accept = WasKeyJustPressed(VK_RETURN) || WasKeyJustPressed(VK_RIGHT) || WasKeyJustPressed(VK_NUMPAD5) || WasKeyJustPressed(VK_NUMPAD6);
    bool back   = WasKeyJustPressed(VK_BACK)   || WasKeyJustPressed(VK_LEFT)  || WasKeyJustPressed(VK_NUMPAD0) || WasKeyJustPressed(VK_NUMPAD4);
    bool favBtn = WasKeyJustPressed(VK_INSERT) || WasKeyJustPressed(VK_ADD);

    // Keep letter/digit prev states synced so entering Search doesn't fire held keys.
    for (int vk = 'A'; vk <= 'Z'; ++vk) m_keyPrev[vk] = (GetAsyncKeyState(vk) & 0x8000) != 0;
    for (int vk = '0'; vk <= '9'; ++vk) m_keyPrev[vk] = (GetAsyncKeyState(vk) & 0x8000) != 0;
    m_keyPrev[VK_SPACE] = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
    m_keyPrev[VK_ESCAPE] = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;

    if (!m_open) return;
    if (m_itemCount <= 0) m_itemCount = 1;

    if (up) {
        m_selected = (m_selected - 1 + m_itemCount) % m_itemCount;
    } else if (down) {
        m_selected = (m_selected + 1) % m_itemCount;
    } else if (accept) {
        if (m_selected >= 0 && m_selected < m_itemCount) {
            ExecuteItem(m_items[m_selected].actionId, m_items[m_selected].payload, playerIdx, ped);
        }
    } else if (favBtn) {
        if (m_selected >= 0 && m_selected < m_itemCount && m_items[m_selected].favKey) {
            std::string keyCopy = m_items[m_selected].favKey;
            const char* lbl = m_items[m_selected].label;
            bool added = Favorites::Toggle(keyCopy, lbl);
            char msg[96];
            _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Shree Trainer: %s %s",
                        lbl, added ? "added to Favorites" : "removed from Favorites");
            SafeNatives::PrintNotification(msg, 1800);
        }
    } else if (back) {
        if (m_page == PAGE_VEHICLE_LIST) {
            m_page = PAGE_VEHICLE_CATEGORIES;
            m_selected = m_selectedCategory;
            m_scroll = 0;
        } else if (m_page == PAGE_VEHICLE_CATEGORIES) {
            m_page = PAGE_VEHICLES;
            m_selected = 0;
            m_scroll = 0;
        } else if (m_page == PAGE_WEATHER) {
            m_page = PAGE_WORLD;
            m_selected = 0;
            m_scroll = 0;
        } else if (m_page != PAGE_MAIN) {
            m_page = PAGE_MAIN;
            m_selected = 0;
            m_scroll = 0;
        } else {
            Close();
        }
    }

    if (m_selected < m_scroll) m_scroll = m_selected;
    else if (m_selected >= m_scroll + kMaxVisibleRows) m_scroll = m_selected - kMaxVisibleRows + 1;
    if (m_scroll < 0) m_scroll = 0;
}

void TrainerMenu::BuildPageItems(const char* versionStr, u32 episode, bool playerOk) {
    m_itemCount = 0;
    m_dynCount = 0;

    auto makeTag = [&](const char* base, const char* favKey) -> const char* {
        if (!favKey || !Favorites::Contains(favKey)) return base ? base : "";
        if (m_dynCount < 48) {
            char* dst = m_dynTag[m_dynCount++];
            _snprintf_s(dst, 24, _TRUNCATE, "*%s", base ? base : "");
            return dst;
        }
        return base ? base : "";
    };

    auto actionTag = [&](const char* key) -> const char* {
        if (strcmp(key, "act:warp_spawned") == 0) return m_state.warpIntoSpawned ? "ON" : "OFF";
        if (strcmp(key, "act:veh_god") == 0)      return m_state.health[FEAT_VEH_GODMODE].disabled ? "ERR" : (m_state.vehicleGodMode ? "ON" : "OFF");
        if (strcmp(key, "act:perf_boost") == 0)    return m_state.health[FEAT_PERF_BOOST].disabled ? "ERR" : (m_state.perfBoost ? "ON" : "OFF");
        if (strcmp(key, "act:extreme_boost") == 0) return m_state.health[FEAT_PERF_BOOST].disabled ? "ERR" : (m_state.extremeBoost ? "ON" : "OFF");
        if (strcmp(key, "act:player_god") == 0)    return m_state.health[FEAT_PLAYER_GODMODE].disabled ? "ERR" : (m_state.playerGodMode ? "ON" : "OFF");
        if (strcmp(key, "act:never_wanted") == 0) return m_state.health[FEAT_PLAYER_NEVER_WANTED].disabled ? "ERR" : (m_state.neverWanted ? "ON" : "OFF");
        if (strcmp(key, "act:inf_ammo") == 0)     return m_state.health[FEAT_INF_AMMO].disabled ? "ERR" : (m_state.infiniteAmmo ? "ON" : "OFF");
        if (strcmp(key, "act:tp_saved") == 0)     return m_state.hasSavedPos ? "Go" : "Empty";
        return "Run";
    };

    // Static per-vehicle fav keys: "veh:<model>" built in m_vehFavKeys? Use static vector!
    static std::string s_vehKeys[200];
    auto getVehFavKey = [&](int idx) -> const char* {
        if (idx < 0 || idx >= kVehicleCount || idx >= 200) return nullptr;
        if (s_vehKeys[idx].empty()) s_vehKeys[idx] = std::string("veh:") + kVehicles[idx].model;
        return s_vehKeys[idx].c_str();
    };

    switch (m_page) {
        case PAGE_MAIN: {
            const auto& favs = Favorites::GetAll();
            _snprintf_s(m_statusBuf[0], sizeof(m_statusBuf[0]), _TRUNCATE, "%u", static_cast<unsigned>(favs.size()));
            m_items[m_itemCount++] = { "Favorites",       m_statusBuf[0], nullptr,         ACT_OPEN_FAVORITES,       0 };
            m_items[m_itemCount++] = { "Search Vehicles", "Type",         nullptr,         ACT_OPEN_VEH_SEARCH_MAIN, 0 };
            m_items[m_itemCount++] = { "Vehicles",        "Open",         nullptr,         ACT_OPEN_VEHICLES,        0 };
            m_items[m_itemCount++] = { "Player",          "Open",         nullptr,         ACT_OPEN_PLAYER,          0 };
            m_items[m_itemCount++] = { "Weapons",         "Open",         nullptr,         ACT_OPEN_WEAPONS,         0 };
            m_items[m_itemCount++] = { "World",           "Open",         nullptr,         ACT_OPEN_WORLD,           0 };
            m_items[m_itemCount++] = { "Reset All",       makeTag("Run", "act:reset_all"), "act:reset_all", ACT_RESET_ALL, 0 };
            m_items[m_itemCount++] = { "Status / Info",   "View",         nullptr,         ACT_OPEN_STATUS,          0 };
            break;
        }

        case PAGE_FAVORITES: {
            const auto& favs = Favorites::GetAll();
            if (favs.empty()) {
                m_items[m_itemCount++] = { "No favorites yet", "", nullptr, ACT_NONE, 0 };
                m_items[m_itemCount++] = { "Press Ins / Num+ on any item", "", nullptr, ACT_NONE, 0 };
            } else {
                for (const auto& k : favs) {
                    if (m_itemCount >= kMaxItems - 1) break;
                    if (k.rfind("veh:", 0) == 0) {
                        int idx = FindVehicleIndexByModel(k.c_str() + 4);
                        if (idx >= 0) {
                            m_items[m_itemCount++] = { kVehicles[idx].label, kVehicles[idx].source, k.c_str(), ACT_SPAWN_VEHICLE, idx };
                        }
                    } else if (k.rfind("act:", 0) == 0) {
                        const FavActionMeta* meta = FindFavAction(k.c_str());
                        if (meta) {
                            m_items[m_itemCount++] = { meta->label, actionTag(meta->key), meta->key, meta->actionId, meta->payload };
                        }
                    }
                }
            }
            m_items[m_itemCount++] = { "Back", "", nullptr, ACT_BACK_MAIN, 0 };
            break;
        }

        case PAGE_VEHICLE_SEARCH: {
            for (int i = 0; i < kVehicleCount && m_itemCount < kMaxItems - 1; ++i) {
                if (ContainsCaseInsensitive(kVehicles[i].model, m_searchQuery) ||
                    ContainsCaseInsensitive(kVehicles[i].label, m_searchQuery)) {
                    const char* fk = getVehFavKey(i);
                    m_items[m_itemCount++] = { kVehicles[i].label, makeTag(kVehicles[i].source, fk), fk, ACT_SPAWN_VEHICLE, i };
                }
            }
            if (m_itemCount == 0) {
                m_items[m_itemCount++] = { "No matching vehicles", "", nullptr, ACT_NONE, 0 };
            }
            break;
        }

        case PAGE_VEHICLES:
            _snprintf_s(m_statusBuf[0], sizeof(m_statusBuf[0]), _TRUNCATE, "%u/%d",
                        static_cast<unsigned>(m_state.spawnedVehicles.size()),
                        TrainerState::kMaxSpawnedVehicles);
            m_items[m_itemCount++] = { "Search Vehicles",       "Type",   nullptr, ACT_OPEN_VEH_SEARCH_VEH, 0 };
            m_items[m_itemCount++] = { "Spawn Vehicle",         "Browse", nullptr, ACT_OPEN_VEH_CATEGORIES, 0 };
            m_items[m_itemCount++] = { "Warp Into Spawned",     makeTag(actionTag("act:warp_spawned"), "act:warp_spawned"), "act:warp_spawned", ACT_TOGGLE_WARP_SPAWNED, 0 };
            m_items[m_itemCount++] = { "Delete Last Spawned",   makeTag(m_statusBuf[0], "act:delete_last"), "act:delete_last", ACT_DELETE_LAST_SPAWNED, 0 };
            m_items[m_itemCount++] = { "Repair & Flip Vehicle", makeTag("Run", "act:repair_flip"), "act:repair_flip", ACT_REPAIR_FLIP_VEHICLE, 0 };
            m_items[m_itemCount++] = { "Vehicle God Mode",      makeTag(actionTag("act:veh_god"), "act:veh_god"), "act:veh_god", ACT_TOGGLE_VEH_GODMODE, 0 };
            _snprintf_s(m_statusBuf[1], sizeof(m_statusBuf[1]), _TRUNCATE, "%d / 5", m_state.extremePower);
            m_items[m_itemCount++] = { "Top Cars/Bikes Boost",  makeTag(actionTag("act:perf_boost"), "act:perf_boost"), "act:perf_boost", ACT_TOGGLE_PERF_BOOST, 0 };
            m_items[m_itemCount++] = { "Boost Preset",          VehicleFeatures::GetPerfPresetName(m_state.perfPreset), nullptr, ACT_CYCLE_PERF_PRESET, 0 };
            m_items[m_itemCount++] = { "Extreme Boost",         makeTag(actionTag("act:extreme_boost"), "act:extreme_boost"), "act:extreme_boost", ACT_TOGGLE_EXTREME_BOOST, 0 };
            m_items[m_itemCount++] = { "Extreme Power (1-5)",   m_statusBuf[1], nullptr, ACT_CYCLE_EXTREME_POWER, 0 };
            m_items[m_itemCount++] = { "Back", "", nullptr, ACT_BACK_MAIN, 0 };
            break;

        case PAGE_VEHICLE_CATEGORIES:
            for (int c = 0; c < VCAT_COUNT; ++c) {
                int cnt = CountVehiclesInCategory(c);
                _snprintf_s(m_statusBuf[c], sizeof(m_statusBuf[c]), _TRUNCATE, "%d", cnt);
                m_items[m_itemCount++] = { kVehicleCategoryNames[c], m_statusBuf[c], nullptr, ACT_OPEN_VEH_CATEGORY_LIST, c };
            }
            m_items[m_itemCount++] = { "Back", "", nullptr, ACT_BACK_VEHICLES, 0 };
            break;

        case PAGE_VEHICLE_LIST:
            for (int i = 0; i < kVehicleCount && m_itemCount < kMaxItems - 1; ++i) {
                if (static_cast<int>(kVehicles[i].category) == m_selectedCategory) {
                    const char* fk = getVehFavKey(i);
                    m_items[m_itemCount++] = { kVehicles[i].label, makeTag(kVehicles[i].source, fk), fk, ACT_SPAWN_VEHICLE, i };
                }
            }
            m_items[m_itemCount++] = { "Back", "", nullptr, ACT_BACK_VEH_CATEGORIES, 0 };
            break;

        case PAGE_PLAYER:
            m_items[m_itemCount++] = { "God Mode",             makeTag(actionTag("act:player_god"), "act:player_god"), "act:player_god", ACT_TOGGLE_PLAYER_GODMODE, 0 };
            m_items[m_itemCount++] = { "Full Health & Armour", makeTag("Run", "act:full_hp"), "act:full_hp", ACT_FULL_HEALTH_ARMOUR, 0 };
            m_items[m_itemCount++] = { "Never Wanted",         makeTag(actionTag("act:never_wanted"), "act:never_wanted"), "act:never_wanted", ACT_TOGGLE_NEVER_WANTED, 0 };
            m_items[m_itemCount++] = { "Clear Wanted Level",   makeTag("Run", "act:clear_wanted"), "act:clear_wanted", ACT_CLEAR_WANTED, 0 };
            m_items[m_itemCount++] = { "Back", "", nullptr, ACT_BACK_MAIN, 0 };
            break;

        case PAGE_WEAPONS:
            m_items[m_itemCount++] = { "Give All Weapons", makeTag("Run", "act:all_weapons"), "act:all_weapons", ACT_GIVE_ALL_WEAPONS, 0 };
            m_items[m_itemCount++] = { "Infinite Ammo",    makeTag(actionTag("act:inf_ammo"), "act:inf_ammo"), "act:inf_ammo", ACT_TOGGLE_INF_AMMO, 0 };
            m_items[m_itemCount++] = { "Back", "", nullptr, ACT_BACK_MAIN, 0 };
            break;

        case PAGE_WORLD: {
            u32 h = 0, m = 0;
            SafeNatives::GetTimeOfDay(&h, &m);
            _snprintf_s(m_statusBuf[0], sizeof(m_statusBuf[0]), _TRUNCATE, "%02u:%02u", h, m);
            m_items[m_itemCount++] = { "Time: +1 Hour",         makeTag(m_statusBuf[0], "act:time_plus1"), "act:time_plus1", ACT_TIME_PLUS_1, 0 };
            m_items[m_itemCount++] = { "Time: -1 Hour",         makeTag(m_statusBuf[0], "act:time_minus1"), "act:time_minus1", ACT_TIME_MINUS_1, 0 };
            m_items[m_itemCount++] = { "Time: Noon (12:00)",    makeTag("Set", "act:time_noon"), "act:time_noon", ACT_TIME_NOON, 0 };
            m_items[m_itemCount++] = { "Time: Midnight (00:00)",makeTag("Set", "act:time_midnight"), "act:time_midnight", ACT_TIME_MIDNIGHT, 0 };
            m_items[m_itemCount++] = { "Weather",               "Open", nullptr, ACT_OPEN_WEATHER, 0 };
            m_items[m_itemCount++] = { "Save Position",         makeTag("Save", "act:save_pos"), "act:save_pos", ACT_SAVE_POS, 0 };
            m_items[m_itemCount++] = { "Teleport to Saved Pos", makeTag(actionTag("act:tp_saved"), "act:tp_saved"), "act:tp_saved", ACT_TELEPORT_SAVED, 0 };
            m_items[m_itemCount++] = { "Teleport to Waypoint",  makeTag("Go", "act:tp_waypoint"), "act:tp_waypoint", ACT_TELEPORT_WAYPOINT, 0 };
            m_items[m_itemCount++] = { "Back", "", nullptr, ACT_BACK_MAIN, 0 };
            break;
        }

        case PAGE_WEATHER: {
            int wc = 0;
            const auto* ws = Features::GetWeatherList(&wc);
            for (int i = 0; i < wc; ++i) {
                m_items[m_itemCount++] = { ws[i].name, "Set", nullptr, ACT_SET_WEATHER, static_cast<int>(ws[i].id) };
            }
            m_items[m_itemCount++] = { "Release Weather", makeTag("Auto", "act:clear_weather"), "act:clear_weather", ACT_CLEAR_WEATHER, 0 };
            m_items[m_itemCount++] = { "Back", "", nullptr, ACT_BACK_WORLD, 0 };
            break;
        }

        case PAGE_STATUS:
            _snprintf_s(m_statusBuf[0], sizeof(m_statusBuf[0]), _TRUNCATE, "Game: %s", versionStr ? versionStr : "?");
            _snprintf_s(m_statusBuf[1], sizeof(m_statusBuf[1]), _TRUNCATE, "Episode: %s (%u)", EpisodeLabel(episode), episode);
            _snprintf_s(m_statusBuf[2], sizeof(m_statusBuf[2]), _TRUNCATE, "Player Ready: %s", playerOk ? "YES" : "NO");
            _snprintf_s(m_statusBuf[3], sizeof(m_statusBuf[3]), _TRUNCATE, "Vehicles Loaded: %d", kVehicleCount);
            _snprintf_s(m_statusBuf[4], sizeof(m_statusBuf[4]), _TRUNCATE, "Favorites: %u", static_cast<unsigned>(Favorites::GetAll().size()));
            _snprintf_s(m_statusBuf[5], sizeof(m_statusBuf[5]), _TRUNCATE, "Spawned Tracked: %u/%d",
                        static_cast<unsigned>(m_state.spawnedVehicles.size()),
                        TrainerState::kMaxSpawnedVehicles);
            m_items[m_itemCount++] = { m_statusBuf[0], "OK", nullptr, ACT_NONE, 0 };
            m_items[m_itemCount++] = { m_statusBuf[1], "", nullptr, ACT_NONE, 0 };
            m_items[m_itemCount++] = { m_statusBuf[2], "", nullptr, ACT_NONE, 0 };
            m_items[m_itemCount++] = { m_statusBuf[3], "", nullptr, ACT_NONE, 0 };
            m_items[m_itemCount++] = { m_statusBuf[4], "", nullptr, ACT_NONE, 0 };
            m_items[m_itemCount++] = { m_statusBuf[5], "", nullptr, ACT_NONE, 0 };
            m_items[m_itemCount++] = { "Back", "", nullptr, ACT_BACK_MAIN, 0 };
            break;
    }

    if (m_selected >= m_itemCount) m_selected = m_itemCount - 1;
    if (m_selected < 0) m_selected = 0;
    if (m_selected < m_scroll) m_scroll = m_selected;
    if (m_selected >= m_scroll + kMaxVisibleRows) m_scroll = m_selected - kMaxVisibleRows + 1;
    if (m_scroll < 0) m_scroll = 0;
}

void TrainerMenu::ExecuteItem(int actionId, int payload, u32 playerIdx, u32 ped) {
    switch (actionId) {
        case ACT_OPEN_FAVORITES:
            m_page = PAGE_FAVORITES; m_selected = 0; m_scroll = 0; break;
        case ACT_OPEN_VEH_SEARCH_MAIN:
            m_searchReturnPage = PAGE_MAIN; m_page = PAGE_VEHICLE_SEARCH; m_selected = 0; m_scroll = 0; break;
        case ACT_OPEN_VEH_SEARCH_VEH:
            m_searchReturnPage = PAGE_VEHICLES; m_page = PAGE_VEHICLE_SEARCH; m_selected = 0; m_scroll = 0; break;
        case ACT_OPEN_VEHICLES:
            m_page = PAGE_VEHICLES; m_selected = 0; m_scroll = 0; break;
        case ACT_OPEN_VEH_CATEGORIES:
            m_page = PAGE_VEHICLE_CATEGORIES; m_selected = 0; m_scroll = 0; break;
        case ACT_OPEN_VEH_CATEGORY_LIST:
            m_selectedCategory = payload; m_page = PAGE_VEHICLE_LIST; m_selected = 0; m_scroll = 0; break;
        case ACT_SPAWN_VEHICLE:
            VehicleFeatures::QueueVehicleSpawn(payload, ped, m_state); break;
        case ACT_TOGGLE_WARP_SPAWNED:
            m_state.warpIntoSpawned = !m_state.warpIntoSpawned;
            TrainerLog::Info("Warp Into Spawned -> %s", m_state.warpIntoSpawned ? "ON" : "OFF");
            SafeNatives::PrintNotification(m_state.warpIntoSpawned ? "Shree Trainer: Warp Into Spawned ON" : "Shree Trainer: Warp Into Spawned OFF", 1500);
            break;
        case ACT_DELETE_LAST_SPAWNED:
            VehicleFeatures::DeleteLastSpawned(ped, m_state); break;
        case ACT_REPAIR_FLIP_VEHICLE:
            VehicleFeatures::RepairAndFlipCurrentVehicle(ped); break;
        case ACT_TOGGLE_VEH_GODMODE:
            if (m_state.health[FEAT_VEH_GODMODE].disabled) {
                SafeNatives::PrintNotification("Shree Trainer: Disabled by errors. Use Reset All.", 2500);
            } else {
                m_state.vehicleGodMode = !m_state.vehicleGodMode;
                if (!m_state.vehicleGodMode) VehicleFeatures::RestoreVehicleGodMode(m_state);
                TrainerLog::Info("Vehicle God Mode -> %s", m_state.vehicleGodMode ? "ON" : "OFF");
                SafeNatives::PrintNotification(m_state.vehicleGodMode ? "Shree Trainer: Vehicle God Mode ON" : "Shree Trainer: Vehicle God Mode OFF", 1500);
            }
            break;
        case ACT_TOGGLE_PERF_BOOST:
            if (m_state.health[FEAT_PERF_BOOST].disabled) {
                SafeNatives::PrintNotification("Shree Trainer: Disabled by errors. Use Reset All.", 2500);
            } else {
                m_state.perfBoost = !m_state.perfBoost;
                TrainerLog::Info("Top Cars/Bikes Boost -> %s (preset=%s)",
                                 m_state.perfBoost ? "ON" : "OFF",
                                 VehicleFeatures::GetPerfPresetName(m_state.perfPreset));
                SafeNatives::PrintNotification(m_state.perfBoost ? "Shree Trainer: Top Cars/Bikes Boost ON" : "Shree Trainer: Top Cars/Bikes Boost OFF", 1800);
            }
            break;
        case ACT_CYCLE_PERF_PRESET: {
            m_state.perfPreset = (m_state.perfPreset + 1) % 3;
            char msg[96];
            if (!m_state.perfBoost) {
                _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Shree Trainer: Preset=%s (turn Boost ON above!)",
                            VehicleFeatures::GetPerfPresetName(m_state.perfPreset));
            } else {
                _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Shree Trainer: Boost Preset = %s",
                            VehicleFeatures::GetPerfPresetName(m_state.perfPreset));
            }
            TrainerLog::Info("Boost Preset -> %s (perfBoost=%s)",
                             VehicleFeatures::GetPerfPresetName(m_state.perfPreset),
                             m_state.perfBoost ? "ON" : "OFF");
            SafeNatives::PrintNotification(msg, 2200);
            break;
        }
        case ACT_TOGGLE_EXTREME_BOOST:
            if (m_state.health[FEAT_PERF_BOOST].disabled) {
                SafeNatives::PrintNotification("Shree Trainer: Disabled by errors. Use Reset All.", 2500);
            } else {
                m_state.extremeBoost = !m_state.extremeBoost;
                if (m_state.extremeBoost && m_state.extremePower < 2) m_state.extremePower = 2;
                TrainerLog::Info("Extreme Boost -> %s (power=%d)",
                                 m_state.extremeBoost ? "ON" : "OFF", m_state.extremePower);
                char msg[80];
                _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Shree Trainer: Extreme Boost %s (Power %d)",
                            m_state.extremeBoost ? "ON" : "OFF", m_state.extremePower);
                SafeNatives::PrintNotification(msg, 2000);
            }
            break;
        case ACT_CYCLE_EXTREME_POWER: {
            m_state.extremePower = (m_state.extremePower % 5) + 1;
            char msg[96];
            if (m_state.extremePower == 1) {
                _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Shree Trainer: Extreme Power = 1 (Normal)");
            } else if (!m_state.extremeBoost) {
                _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Shree Trainer: Extreme Power = %d (turn Extreme ON!)", m_state.extremePower);
            } else {
                _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Shree Trainer: Extreme Power = %d / 5", m_state.extremePower);
            }
            TrainerLog::Info("Extreme Power -> %d (extremeBoost=%s)",
                             m_state.extremePower, m_state.extremeBoost ? "ON" : "OFF");
            SafeNatives::PrintNotification(msg, 2000);
            break;
        }
        case ACT_OPEN_PLAYER:
            m_page = PAGE_PLAYER; m_selected = 0; m_scroll = 0; break;
        case ACT_TOGGLE_PLAYER_GODMODE:
            if (m_state.health[FEAT_PLAYER_GODMODE].disabled) {
                SafeNatives::PrintNotification("Shree Trainer: Disabled by errors. Use Reset All.", 2500);
            } else {
                m_state.playerGodMode = !m_state.playerGodMode;
                if (!m_state.playerGodMode) Features::RestorePlayerGodMode(playerIdx, ped, m_state);
                TrainerLog::Info("Player God Mode -> %s", m_state.playerGodMode ? "ON" : "OFF");
                SafeNatives::PrintNotification(m_state.playerGodMode ? "Shree Trainer: Player God Mode ON" : "Shree Trainer: Player God Mode OFF", 1500);
            }
            break;
        case ACT_FULL_HEALTH_ARMOUR:
            Features::GiveFullHealthAndArmour(playerIdx, ped); break;
        case ACT_TOGGLE_NEVER_WANTED:
            if (m_state.health[FEAT_PLAYER_NEVER_WANTED].disabled) {
                SafeNatives::PrintNotification("Shree Trainer: Disabled by errors. Use Reset All.", 2500);
            } else {
                m_state.neverWanted = !m_state.neverWanted;
                if (!m_state.neverWanted) Features::RestoreNeverWanted(playerIdx, m_state);
                TrainerLog::Info("Never Wanted -> %s", m_state.neverWanted ? "ON" : "OFF");
                SafeNatives::PrintNotification(m_state.neverWanted ? "Shree Trainer: Never Wanted ON" : "Shree Trainer: Never Wanted OFF", 1500);
            }
            break;
        case ACT_CLEAR_WANTED:
            Features::ClearWantedNow(playerIdx, ped); break;
        case ACT_OPEN_WEAPONS:
            m_page = PAGE_WEAPONS; m_selected = 0; m_scroll = 0; break;
        case ACT_GIVE_ALL_WEAPONS:
            Features::GiveAllWeapons(ped); break;
        case ACT_TOGGLE_INF_AMMO:
            if (m_state.health[FEAT_INF_AMMO].disabled) {
                SafeNatives::PrintNotification("Shree Trainer: Disabled by errors. Use Reset All.", 2500);
            } else {
                m_state.infiniteAmmo = !m_state.infiniteAmmo;
                if (!m_state.infiniteAmmo) Features::RestoreInfiniteAmmo(m_state);
                TrainerLog::Info("Infinite Ammo -> %s", m_state.infiniteAmmo ? "ON" : "OFF");
                SafeNatives::PrintNotification(m_state.infiniteAmmo ? "Shree Trainer: Infinite Ammo ON" : "Shree Trainer: Infinite Ammo OFF", 1500);
            }
            break;
        case ACT_OPEN_WORLD:
            m_page = PAGE_WORLD; m_selected = 0; m_scroll = 0; break;
        case ACT_OPEN_WEATHER:
            m_page = PAGE_WEATHER; m_selected = 0; m_scroll = 0; break;
        case ACT_TIME_PLUS_1:
            Features::ShiftTimeHours(1); break;
        case ACT_TIME_MINUS_1:
            Features::ShiftTimeHours(-1); break;
        case ACT_TIME_NOON:
            Features::SetTime(12, 0); break;
        case ACT_TIME_MIDNIGHT:
            Features::SetTime(0, 0); break;
        case ACT_SET_WEATHER: {
            int wc = 0;
            const auto* ws = Features::GetWeatherList(&wc);
            const char* name = "";
            for (int i = 0; i < wc; ++i) {
                if (static_cast<int>(ws[i].id) == payload) { name = ws[i].name; break; }
            }
            Features::SetWeather(static_cast<u32>(payload), name);
            break;
        }
        case ACT_CLEAR_WEATHER:
            Features::ClearForcedWeather(); break;
        case ACT_SAVE_POS:
            Features::SaveCurrentPosition(ped, m_state); break;
        case ACT_TELEPORT_SAVED:
            Features::TeleportToSavedPosition(ped, m_state); break;
        case ACT_TELEPORT_WAYPOINT:
            Features::StartTeleportToWaypoint(ped, m_state); break;
        case ACT_OPEN_STATUS:
            m_page = PAGE_STATUS; m_selected = 0; m_scroll = 0; break;
        case ACT_RESET_ALL:
            VehicleFeatures::CancelPendingSpawn(m_state, "manual reset");
            VehicleFeatures::RestoreVehicleGodMode(m_state);
            Features::RestoreAll(playerIdx, ped, m_state);
            m_state.ResetAllToggles("manual menu");
            SafeNatives::PrintNotification("Shree Trainer: All toggles reset to OFF.", 2500);
            break;
        case ACT_BACK_MAIN:
            m_page = PAGE_MAIN; m_selected = 0; m_scroll = 0; break;
        case ACT_BACK_VEHICLES:
            m_page = PAGE_VEHICLES; m_selected = 0; m_scroll = 0; break;
        case ACT_BACK_VEH_CATEGORIES:
            m_page = PAGE_VEHICLE_CATEGORIES; m_selected = m_selectedCategory; m_scroll = 0; break;
        case ACT_BACK_WORLD:
            m_page = PAGE_WORLD; m_selected = 0; m_scroll = 0; break;
        default:
            break;
    }
}

void TrainerMenu::DrawTextLine(f32 x, f32 y, f32 scaleX, f32 scaleY,
                               u8 r, u8 g, u8 b, u8 a,
                               bool center, bool dropShadow, const char* text) {
    SafeNatives::SetTextFont(0);
    SafeNatives::SetTextScale(scaleX, scaleY);
    SafeNatives::SetTextColour(r, g, b, a);
    SafeNatives::SetTextProportional(true);
    SafeNatives::SetTextDropshadow(dropShadow, 0, 0, 0, dropShadow ? 180 : 0);
    SafeNatives::SetTextEdge(false, 0, 0, 0, 0);
    SafeNatives::SetTextCentre(center);
    SafeNatives::SetTextRightJustify(false);
    SafeNatives::SetTextWrap(0.0f, 1.0f);
    SafeNatives::DisplayTextWithLiteralString(x, y, text);
}

void TrainerMenu::Draw(const char* versionStr, u32 episode, bool playerOk) {
    BuildPageItems(versionStr, episode, playerOk);
    if (!m_open) return;

    const f32 menuX = 0.03f;
    const f32 menuW = 0.30f;
    const f32 rightColX = menuX + menuW - 0.080f;
    const f32 centerX = menuX + menuW * 0.5f;
    const f32 headerY = 0.08f;
    const f32 headerH = 0.048f;
    const f32 rowH = 0.032f;
    const f32 footerH = 0.026f;

    // Header
    SafeNatives::DrawRect(centerX, headerY, menuW, headerH, 20, 90, 165, 232);
    DrawTextLine(centerX, headerY - 0.015f, 0.36f, 0.52f, 255, 255, 255, 255, true, true, "Shree Trainer");

    // Subtitle bar
    const f32 subY = headerY + headerH * 0.5f + footerH * 0.5f;
    SafeNatives::DrawRect(centerX, subY, menuW, footerH, 12, 16, 22, 240);
    const char* pageTitle = "MAIN MENU";
    if (m_page == PAGE_FAVORITES) pageTitle = "FAVORITES";
    else if (m_page == PAGE_VEHICLE_SEARCH) pageTitle = "SEARCH VEHICLES";
    else if (m_page == PAGE_VEHICLES) pageTitle = "VEHICLES";
    else if (m_page == PAGE_VEHICLE_CATEGORIES) pageTitle = "SPAWN VEHICLE";
    else if (m_page == PAGE_VEHICLE_LIST) pageTitle = kVehicleCategoryNames[m_selectedCategory];
    else if (m_page == PAGE_PLAYER) pageTitle = "PLAYER";
    else if (m_page == PAGE_WEAPONS) pageTitle = "WEAPONS";
    else if (m_page == PAGE_WORLD) pageTitle = "WORLD";
    else if (m_page == PAGE_WEATHER) pageTitle = "WEATHER";
    else if (m_page == PAGE_STATUS) pageTitle = "STATUS / INFO";
    DrawTextLine(menuX + 0.008f, subY - 0.010f, 0.20f, 0.28f, 175, 205, 240, 255, false, true, pageTitle);

    char countBuf[24];
    _snprintf_s(countBuf, sizeof(countBuf), _TRUNCATE, "%d / %d", m_selected + 1, m_itemCount);
    DrawTextLine(rightColX, subY - 0.010f, 0.20f, 0.28f, 175, 205, 240, 255, false, true, countBuf);

    f32 curTop = subY + footerH * 0.5f;

    // Search input box when inside PAGE_VEHICLE_SEARCH
    if (m_page == PAGE_VEHICLE_SEARCH) {
        f32 boxY = curTop + rowH * 0.5f;
        SafeNatives::DrawRect(centerX, boxY, menuW, rowH, 28, 42, 62, 245);
        char qBuf[64];
        _snprintf_s(qBuf, sizeof(qBuf), _TRUNCATE, "Search: %s_", m_searchQuery);
        DrawTextLine(menuX + 0.008f, boxY - 0.010f, 0.22f, 0.31f, 255, 235, 130, 255, false, true, qBuf);
        curTop += rowH;
    }

    // Visible rows
    int endIdx = m_scroll + kMaxVisibleRows;
    if (endIdx > m_itemCount) endIdx = m_itemCount;

    for (int i = m_scroll; i < endIdx; ++i) {
        f32 rowY = curTop + rowH * 0.5f;
        bool sel = (i == m_selected);

        if (sel) {
            SafeNatives::DrawRect(centerX, rowY, menuW, rowH, 238, 242, 248, 240);
            DrawTextLine(menuX + 0.008f, rowY - 0.010f, 0.22f, 0.31f, 12, 18, 28, 255, false, false, m_items[i].label);
            if (m_items[i].rightTag && m_items[i].rightTag[0]) {
                DrawTextLine(rightColX, rowY - 0.010f, 0.20f, 0.28f, 20, 65, 130, 255, false, false, m_items[i].rightTag);
            }
        } else {
            SafeNatives::DrawRect(centerX, rowY, menuW, rowH, 16, 18, 24, 200);
            DrawTextLine(menuX + 0.008f, rowY - 0.010f, 0.22f, 0.31f, 235, 240, 245, 255, false, true, m_items[i].label);
            if (m_items[i].rightTag && m_items[i].rightTag[0]) {
                bool isOn = (strstr(m_items[i].rightTag, "ON") != nullptr);
                bool isFav = (m_items[i].rightTag[0] == '*');
                u8 tr = isOn ? 110 : (isFav ? 255 : 155);
                u8 tg = isOn ? 235 : (isFav ? 215 : 175);
                u8 tb = isOn ? 140 : (isFav ? 90  : 200);
                DrawTextLine(rightColX, rowY - 0.010f, 0.20f, 0.28f, tr, tg, tb, 255, false, true, m_items[i].rightTag);
            }
        }
        curTop += rowH;
    }

    // Footer hint
    f32 footY = curTop + footerH * 0.5f;
    SafeNatives::DrawRect(centerX, footY, menuW, footerH, 12, 16, 22, 240);
    const char* hint = (m_page == PAGE_VEHICLE_SEARCH)
        ? "Type:Filter  Enter:Spawn  Ins/+:Fav  Esc:Back"
        : "F5:Close  Enter:OK  Ins/+:Fav  Bksp:Back";
    DrawTextLine(centerX, footY - 0.009f, 0.17f, 0.25f, 185, 195, 210, 255, true, true, hint);
}
