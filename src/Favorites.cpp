#include "Favorites.h"
#include "Logger.h"

#include <windows.h>
#include <algorithm>
#include <cstdio>

namespace {
    char g_favPath[MAX_PATH] = { 0 };
    std::vector<std::string> g_items;
    const size_t kMaxFavorites = 40;

    void Save() {
        if (!g_favPath[0]) return;
        HANDLE h = CreateFileA(g_favPath, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h == INVALID_HANDLE_VALUE) {
            TrainerLog::Error("Failed to save favorites to %s", g_favPath);
            return;
        }
        const char* header = "# Shree Trainer Favorites (one key per line: veh:<model> or act:<name>)\r\n";
        DWORD written = 0;
        WriteFile(h, header, static_cast<DWORD>(strlen(header)), &written, NULL);
        for (const auto& k : g_items) {
            std::string line = k + "\r\n";
            WriteFile(h, line.data(), static_cast<DWORD>(line.size()), &written, NULL);
        }
        CloseHandle(h);
    }

    void Load() {
        g_items.clear();
        if (!g_favPath[0]) return;
        HANDLE h = CreateFileA(g_favPath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h == INVALID_HANDLE_VALUE) return;

        char buf[8192];
        DWORD readBytes = 0;
        if (!ReadFile(h, buf, sizeof(buf) - 1, &readBytes, NULL)) {
            CloseHandle(h);
            return;
        }
        CloseHandle(h);
        buf[readBytes] = '\0';

        char* ctx = nullptr;
        for (char* line = strtok_s(buf, "\r\n", &ctx); line; line = strtok_s(nullptr, "\r\n", &ctx)) {
            while (*line == ' ' || *line == '\t') ++line;
            if (!*line || *line == '#' || *line == ';') continue;
            if (strncmp(line, "veh:", 4) == 0 || strncmp(line, "act:", 4) == 0) {
                std::string k(line);
                if (std::find(g_items.begin(), g_items.end(), k) == g_items.end() && g_items.size() < kMaxFavorites) {
                    g_items.push_back(k);
                }
            }
        }
        TrainerLog::Info("Loaded %u favorites from %s", static_cast<unsigned>(g_items.size()), g_favPath);
    }
}

namespace Favorites {
    void Init(const char* filePath) {
        if (filePath && filePath[0]) {
            strncpy_s(g_favPath, sizeof(g_favPath), filePath, _TRUNCATE);
            Load();
        }
    }

    bool Contains(const std::string& key) {
        return std::find(g_items.begin(), g_items.end(), key) != g_items.end();
    }

    bool Toggle(const std::string& key, const char* displayName) {
        auto it = std::find(g_items.begin(), g_items.end(), key);
        if (it != g_items.end()) {
            g_items.erase(it);
            Save();
            TrainerLog::Info("Favorite removed: %s (%s)", key.c_str(), displayName ? displayName : "");
            return false;
        }
        if (g_items.size() >= kMaxFavorites) {
            TrainerLog::Warn("Favorites limit (%u) reached; cannot add %s",
                             static_cast<unsigned>(kMaxFavorites), key.c_str());
            return false;
        }
        g_items.push_back(key);
        Save();
        TrainerLog::Info("Favorite added: %s (%s)", key.c_str(), displayName ? displayName : "");
        return true;
    }

    const std::vector<std::string>& GetAll() {
        return g_items;
    }
}
