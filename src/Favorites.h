#pragma once

#include <string>
#include <vector>

namespace Favorites {
    // Persistent storage beside GTAIV.exe: ShreeTrainer_Favorites.ini
    // Keys are:
    //   "veh:<model>"   e.g. "veh:infernus"
    //   "act:<action>"  e.g. "act:repair_flip"
    void Init(const char* filePath);
    bool Contains(const std::string& key);
    bool Toggle(const std::string& key, const char* displayName);
    const std::vector<std::string>& GetAll();
}
