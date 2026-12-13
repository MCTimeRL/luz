// The vehicles LuzMenu can spawn, and the looks and parts it can put on one: LuzHook's lists (data/lists, made by
// tools/spawnlist.py and tools/perflist.py from the save editor's vehicle catalogue). A vehicle is one number, its
// place in kVehicles counted across the groups.
#pragma once
#include <algorithm>
#include <vector>
#include <string_view>
#include <cstdint>
#include <string>

#include "lists/perflist.h"
#include "lists/spawnlist.h"

namespace luz::menu {

inline int vehicleCount() {
    static const int n = [] {
        int c = 0;
        for (int g = 0; g < kVehicles.count; g++) c += kVehicles.groups[g].count;
        return c;
    }();
    return n;
}

// The first vehicle of group G.
inline int groupStart(int g) {
    int c = 0;
    for (int i = 0; i < g && i < kVehicles.count; i++) c += kVehicles.groups[i].count;
    return c;
}

// The group of vehicle V.
inline int groupOf(int v) {
    for (int g = 0; g < kVehicles.count; g++) {
        if (v < kVehicles.groups[g].count) return g;
        v -= kVehicles.groups[g].count;
    }
    return -1;
}

inline const SpawnModel* vehicleAt(int v) {
    const int g = groupOf(v);
    return g < 0 ? nullptr : &kVehicles.groups[g].models[v - groupStart(g)];
}

// The vehicle whose 64-bit model key is KEY, -1 when it isn't in the list.
inline int vehicleOf(uint64_t key) {
    if (!key) return -1;
    for (int v = 0, n = vehicleCount(); v < n; v++)
        if (vehicleAt(v)->key == key) return v;
    return -1;
}

// "infernus2" as "Infernus 2", for the card.
inline std::wstring vehicleName(int v) {
    const SpawnModel* m = vehicleAt(v);
    if (!m) return L"";
    static constexpr struct { std::string_view key; const wchar_t* name; } labels[] = {
        {"coquette4", L"Coquette D10"},
        {"cometretro", L"Comet Retro"},
        {"italirsx", L"Itali RSX"},
        {"fr36", L"FR36"},
        {"mambagt", L"Mamba GT"},
        {"bobcatxl", L"Bobcat XL"},
        {"caracara4x4", L"Caracara 4x4"},
        {"sandkingxt", L"Sandking XT"},
        {"granger3600lx", L"Granger 3600 LX"},
        {"penumbraff", L"Penumbra FF"},
        {"dominatorclassic", L"Dominator Classic"},
        {"sentinelclassic2", L"Sentinel Classic 2"},
        {"chavosxs", L"Chavos XS"},
        {"reblagts", L"Rebla GTS"},
        {"meritlx", L"Merit LX"},
        {"vstr", L"V-STR"},
        {"pmp700", L"PMP 700"},
        {"xls", L"XLS"},
        {"bfinjection4", L"BF Injection 4"},
        {"dominatorbuggy", L"Dominator Buggy"},
        {"riataclassic", L"Riata Classic"},
        {"reclaimerclassic", L"Reclaimer Classic"},
        {"montagnexl", L"Montagne XL"},
        {"yougaxl", L"Youga XL"},
        {"rentalbus", L"Rental Bus"},
        {"firetruk2", L"Fire Truck 2"},
        {"polmav", L"Police Maverick"},
        {"carbonrs", L"Carbon RS"},
        {"apc", L"APC"},
        {"seaenchantress", L"Sea Enchantress"},
        {"inflatableflamingo", L"Inflatable Flamingo"},
        {"inflatabletowring", L"Inflatable Tow Ring"},
        {"towtruck", L"Tow Truck"},
        {"tiptruck", L"Tip Truck"},
        {"trailergooseneck", L"Gooseneck Trailer"},
        {"trailerjetfuel", L"Jet Fuel Trailer"},
        {"trailerlivestock", L"Livestock Trailer"},
        {"trailermotorbike", L"Motorbike Trailer"},
        {"trailergenerator", L"Generator Trailer"},
        {"golfcarthotrod", L"Golf Cart Hot Rod"},
        {"speeder700gt", L"Speeder 700 GT"},
    };
    for (const auto& label : labels)
        if (label.key == m->name) return label.name;
    std::wstring out;
    bool start = true, digits = false;
    for (const char* p = m->name; *p; p++) {
        const char c = *p;
        if (c == '_' || c == '-') {
            out += L' ';
            start = true;
            continue;
        }
        const bool d = c >= '0' && c <= '9';
        if (d && !digits && !out.empty() && out.back() != L' ') out += L' ';
        digits = d;
        out += static_cast<wchar_t>(start && c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c);
        start = false;
    }
    return out;
}

// Keep original indices for the game thread. Only the browser groups and sorts them.
struct VehicleCategory {
    const wchar_t* en;
    const wchar_t* de;
    std::vector<int> models;
};

inline const std::vector<VehicleCategory>& vehicleCatalog() {
    static const auto catalog = [] {
        std::vector<VehicleCategory> result;
        auto add = [&](const wchar_t* en, const wchar_t* de, std::initializer_list<int> groups) {
            VehicleCategory category{en, de, {}};
            for (int group : groups) {
                const int start = groupStart(group);
                for (int i = 0; i < kVehicles.groups[group].count; ++i)
                    category.models.push_back(start + i);
            }
            std::sort(category.models.begin(), category.models.end(),
                      [](int a, int b) { return vehicleName(a) < vehicleName(b); });
            result.push_back(std::move(category));
        };
        add(L"Sports & supercars", L"Sport & Supersport", {19, 25, 27});
        add(L"Muscle & custom", L"Muscle & Custom", {17, 21});
        add(L"Classics", L"Klassiker", {13, 26});
        add(L"Coupes & convertibles", L"Coupés & Cabrios", {15, 16});
        add(L"City & sedans", L"Kompakte & Limousinen", {14, 18, 20, 24});
        add(L"SUVs & off-road", L"SUVs & Gelände", {22, 28});
        add(L"Pickups & vans", L"Pick-ups & Vans", {23, 44});
        add(L"Bikes & quads", L"Motorräder & Quads", {36, 38});
        add(L"Bicycles & scooters", L"Fahrräder & Roller", {1});
        add(L"Emergency & military", L"Einsatz & Militär", {0, 29, 32, 35, 37, 39});
        add(L"Boats & yachts", L"Boote & Yachten", {2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
        add(L"Aircraft", L"Flugzeuge & Helis", {33});
        add(L"Trucks & buses", L"Lkw & Busse", {12, 42});
        add(L"Work vehicles", L"Nutzfahrzeuge", {30, 31, 34, 43});
        add(L"Trailers & trains", L"Anhänger & Züge", {40, 41});
        return result;
    }();
    return catalog;
}

// Looks (kLooks) and parts (kPerf): the slot S of either list as one number, looks first.
inline constexpr int kLookSlots = static_cast<int>(sizeof(kLooks) / sizeof(kLooks[0]));
inline constexpr int kPartSlots = static_cast<int>(sizeof(kPerf) / sizeof(kPerf[0]));

}  // namespace luz::menu
