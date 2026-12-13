#pragma once
#include "lists/weaponlist.h"
#include <vector>

namespace luz::menu {
struct CatalogEntry {
    const char* name;
    uint32_t key;
    int group;
};
inline const std::vector<CatalogEntry>& catalogEntries() {
    static const auto list = [] {
        std::vector<CatalogEntry> entries;
        int group = 0;
        for (const auto& items : kWeapons) {
            for (int i = 0; i < items.count && entries.size() < 256; ++i)
                entries.push_back({items.weapons[i].name, items.weapons[i].key, group});
            ++group;
        }
        return entries;
    }();
    return list;
}
}
