// Ped outfit & kit bridge (getPedOutfitKits, applyPedOutfitKits).
//
// Reads equipped clothing/hair/tattoo/jewelry/glasses kits from MISC::_GET_EQUIPPED_ITEM_KIT_DATA_FOR_PED
// (0x21657BA953693A3B) and applies arbitrary kit lists to any ped via the temporary outfit-collection natives
// (_REQUEST_OUTFIT_COLLECTION -> _INSERT_OUTFIT_COLLECTION_ITEM -> _FORCE_APPLY_OUTFIT_FROM_COLLECTION_TO_PED ->
// _RELEASE_OUTFIT_COLLECTION). Build-independent: uses only standard native IDs and the RAGE VI value-array layout
// (+0x08 count, +0x10 stride, +0x14 flags, +0x28 inline elements), with SEH guards on every memory read.
// Script fiber only.
#define LUZHOOK_BUILDING
#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstring>

#include "core.h"
#include "../sdk/inc/main.h"

namespace {

constexpr uint64_t kGetEquippedItemKitDataForPed = 0x21657BA953693A3Bull;
constexpr uint64_t kRequestOutfitCollection = 0xF3C87E2F9F2FF6B1ull;
constexpr uint64_t kInsertOutfitCollectionItem = 0x702229C7017811F7ull;
constexpr uint64_t kForceApplyOutfitFromCollection = 0x445E49C55E96BD9Eull;  // populates/filters collection only
constexpr uint64_t kFetchOutfitCollectionKitsAsync = 0x7CB2C44217AD78A0ull;  // sets [+0x7c]=1, [+0x7d]=1 & streams
constexpr uint64_t kAddInventoryItemToPed = 0xCB938A84ADA7AA53ull;         // 0x027782F0 -> equipPedItem on CPed
constexpr uint64_t kHasOutfitRequestLoaded = 0xFCB8DFE9665755DBull;
constexpr uint64_t kReleaseOutfitRequest = 0x73D9CF64D8561193ull;
constexpr uint64_t kReleaseOutfitCollection = 0x8D7FC24751107432ull;
constexpr uint64_t kRequestOutfitPreload = 0xF2713A2FA9ED06ECull;
constexpr uint64_t kRequestPedOutfitAsync = 0x0D705C30D6E46F42ull;
constexpr uint64_t kSetPresetOutfitForPed = 0x047A20AA90AD25A6ull;
constexpr uint64_t kDoesEntityExist = 0x7559DB21034A9034ull;

constexpr uint64_t kGetCurrentVehicleItem = 0xDE8970004F3DF5DEull;
constexpr uint64_t kGetModItemsOnVehicle = 0xA94B764BC661FD57ull;
constexpr uint64_t kAddModItemToVehicle = 0xF8D9720AB9633C40ull;
constexpr uint64_t kRemoveModItemFromVehicle = 0xBAF45734DD937C4Eull;
constexpr uint64_t kApplyVehiclePresetByHash = 0x6641A3E95C5A9BCFull;
constexpr uint64_t kGetPedNearbyPeds = 0x8173B594DC070A03ull;
constexpr uint64_t kGetPedNearbyVehicles = 0x05DEF27D30079634ull;

constexpr uint32_t kMaxArrayCount = 512;
constexpr uint32_t kMaxApplyKits = 256;
constexpr uint32_t kMaxVehicleMods = 128;

bool g_loggedReadLayoutWarn = false;
bool g_loggedVehModWarn = false;
bool g_loggedNearbyWarn = false;

// OV-26b: canonical user-mode range check only (no VirtualQuery: in VODKA/GTA VI one VirtualQuery over multi-GB
// regions costs 10-50 ms!). Every actual dereference runs inside rd()'s __try/__except SEH block.
bool readable(uint64_t p, size_t n) {
    return p >= 0x10000ull && n != 0 && p + n > p && p + n <= 0x00007FFFFFFFFFFFull;
}

bool rd(uint64_t p, void* out, size_t n) {
    if (!readable(p, n)) return false;
    __try {
        std::memcpy(out, reinterpret_cast<const void*>(p), n);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

void pushEntity(const Entity& e) {
    nativePush64(e.a);
    nativePush64(e.b);
}

struct PendingOutfitCol {
    bool active = false;
    Ped ped{};
    int32_t col = -1;
    uint64_t reqHandle = 0;
    uint64_t addHandle = 0;
    uint64_t createdMs = 0;
    uint64_t equippedAtMs = 0;
    bool equippedAfterLoad = false;
};

constexpr size_t kMaxPendingOutfits = 16;
PendingOutfitCol g_pendingOutfits[kMaxPendingOutfits];

bool entityExistsSimple(const Entity& e) {
    if (!e.valid() || !nativeExists(kDoesEntityExist)) return false;
    nativeInit(kDoesEntityExist);
    pushEntity(e);
    uint64_t* res = nativeCall();
    return nativeLastFault() == 0 && res && (res[0] & 0xFF) != 0;
}

void releasePendingSlot(PendingOutfitCol& s) {
    if (s.reqHandle != 0 && nativeExists(kReleaseOutfitRequest)) {
        nativeInit(kReleaseOutfitRequest);
        nativePush64(s.reqHandle & 0xFFFFFFFFull);
        nativePush64((s.reqHandle >> 32) & 0xFFFFFFFFull);
        nativeCall();
    }
    if (s.addHandle != 0 && nativeExists(kReleaseOutfitRequest)) {
        nativeInit(kReleaseOutfitRequest);
        nativePush64(s.addHandle & 0xFFFFFFFFull);
        nativePush64((s.addHandle >> 32) & 0xFFFFFFFFull);
        nativeCall();
    }
    if (static_cast<int16_t>(s.col) != -1 && nativeExists(kReleaseOutfitCollection)) {
        nativeInit(kReleaseOutfitCollection);
        nativePush64(static_cast<uint64_t>(static_cast<uint32_t>(s.col)));
        nativeCall();
    }
    s = PendingOutfitCol{};
}

void pumpPendingOutfitsInternal(const Ped* releaseForPed) {
    const uint64_t now = GetTickCount64();
    const bool hasLoadedCheck = nativeExists(kHasOutfitRequestLoaded);
    const bool hasAddInv = nativeExists(kAddInventoryItemToPed);
    for (PendingOutfitCol& s : g_pendingOutfits) {
        if (!s.active) continue;
        if (releaseForPed && s.ped.a == releaseForPed->a && s.ped.b == releaseForPed->b) {
            releasePendingSlot(s);
            continue;
        }
        const uint64_t age = now >= s.createdMs ? (now - s.createdMs) : 0;
        if (!entityExistsSimple(s.ped) || age >= 2500) {
            releasePendingSlot(s);
            continue;
        }
        bool loaded = false;
        if (s.reqHandle != 0 && hasLoadedCheck) {
            nativeInit(kHasOutfitRequestLoaded);
            nativePush64(s.reqHandle & 0xFFFFFFFFull);
            nativePush64((s.reqHandle >> 32) & 0xFFFFFFFFull);
            uint64_t* r = nativeCall();
            if (nativeLastFault() == 0 && r && (r[0] & 0xFF) != 0) loaded = true;
        } else if (age >= 250) {
            loaded = true;
        }
        if (loaded && !s.equippedAfterLoad && hasAddInv) {
            s.equippedAfterLoad = true;
            s.equippedAtMs = now;
            nativeInit(kAddInventoryItemToPed);
            pushEntity(s.ped);
            nativePush64(static_cast<uint64_t>(static_cast<uint32_t>(s.col)));
            nativePush64(0);
            nativePush64(0);
            uint64_t* addRes = nativeCall();
            if (nativeLastFault() == 0 && addRes && s.addHandle == 0) s.addHandle = addRes[0];
        }
        if (s.equippedAfterLoad && age >= 1200 && now >= s.equippedAtMs + 450) {
            releasePendingSlot(s);
        }
    }
}

}  // namespace

LH_API void pollPendingOutfits() { pumpPendingOutfitsInternal(nullptr); }

LH_API int getPedOutfitKits(Ped ped, LhOutfitKit* out, int cap) {
    if (!ped.valid() || !nativeExists(kGetEquippedItemKitDataForPed)) return -1;
    nativeInit(kGetEquippedItemKitDataForPed);
    pushEntity(ped);
    uint64_t* res = nativeCall();
    if (nativeLastFault() != 0 || !res) return -1;
    const uint64_t arr = res[0];
    if (!arr) return 0;

    // RAGE VI managed value-type array header (verified in 1.0.2.1 0x00AEB590 / 0x00E5EEE0):
    //   +0x08 u32 count
    //   +0x10 u32 stride (16 bytes for equipped kit data: {kit, variant, flags, extra})
    //   +0x14 u8  flags  (bit 0 == 0: inline value elements; bit 0 == 1: 8-byte ref slots)
    //   +0x28 ... inline elements
    uint8_t hdr[0x28] = {};
    if (!rd(arr, hdr, sizeof(hdr))) {
        if (!g_loggedReadLayoutWarn) {
            g_loggedReadLayoutWarn = true;
            lhLog("getPedOutfitKits: returned array 0x%llX is not readable", static_cast<unsigned long long>(arr));
        }
        return -1;
    }
    uint32_t count = 0, stride = 0;
    std::memcpy(&count, hdr + 0x08, 4);
    std::memcpy(&stride, hdr + 0x10, 4);
    const uint8_t arrFlags = hdr[0x14];

    if (count == 0) return 0;
    if (count > kMaxArrayCount || stride < 8 || stride > 64 || (arrFlags & 1u) != 0) {
        if (!g_loggedReadLayoutWarn) {
            g_loggedReadLayoutWarn = true;
            lhLog("getPedOutfitKits: unexpected managed array header (count=%u, stride=%u, flags=0x%02X)", count,
                  stride, arrFlags);
        }
        return -1;
    }

    const uint32_t toRead = (out && cap > 0) ? std::min<uint32_t>(count, static_cast<uint32_t>(cap)) : 0u;
    const size_t copyBytes = std::min<size_t>(stride, sizeof(LhOutfitKit));
    for (uint32_t i = 0; i < toRead; ++i) {
        uint8_t elem[64] = {};
        if (!rd(arr + 0x28ull + static_cast<uint64_t>(i) * stride, elem, stride)) return static_cast<int>(i);
        LhOutfitKit k{};
        std::memcpy(&k, elem, copyBytes);
        out[i] = k;
    }
    return static_cast<int>(count);
}

LH_API BOOL applyPedOutfitKits(Ped ped, uint32_t baseOutfitHash, const LhOutfitKit* kits, int count, int flags) {
    if (!ped.valid() || count < 0 || (count > 0 && !kits)) return FALSE;
    if (baseOutfitHash == 0 && count == 0) return FALSE;
    if (!nativeExists(kRequestOutfitCollection) || !nativeExists(kInsertOutfitCollectionItem) ||
        !nativeExists(kForceApplyOutfitFromCollection) || !nativeExists(kReleaseOutfitCollection)) {
        return FALSE;
    }

    // Retire any superseded collection for this ped and reap finished collections first.
    pumpPendingOutfitsInternal(&ped);

    if (baseOutfitHash != 0 && nativeExists(kRequestOutfitPreload)) {
        nativeInit(kRequestOutfitPreload);
        nativePush64(static_cast<uint64_t>(baseOutfitHash));
        nativeCall();
    }

    nativeInit(kRequestOutfitCollection);
    uint64_t* colRes = nativeCall();
    if (nativeLastFault() != 0 || !colRes) return FALSE;
    const int32_t col = static_cast<int32_t>(colRes[0]);
    if (static_cast<int16_t>(col) == -1) return FALSE;

    int inserted = 0;
    const int n = std::min<int>(count, static_cast<int>(kMaxApplyKits));
    auto insertPair = [&](uint32_t kit, uint32_t variant) -> bool {
        const uint64_t packed = static_cast<uint64_t>(kit) | (static_cast<uint64_t>(variant) << 32);
        nativeInit(kInsertOutfitCollectionItem);
        nativePush64(static_cast<uint64_t>(static_cast<uint32_t>(col)));
        nativePush64(packed);
        uint64_t* insRes = nativeCall();
        if (nativeLastFault() != 0) return false;
        if (insRes && (insRes[0] & 0xFF) != 0) {
            ++inserted;
            return true;
        }
        return false;
    };
    for (int i = 0; i < n; ++i) {
        if (kits[i].kit == 0) continue;
        // _INSERT_OUTFIT_COLLECTION_ITEM takes packed 64-bit {u32 kitHash, u32 variantHash} (verified in 0x03EB9560).
        if (!insertPair(kits[i].kit, kits[i].variant) && kits[i].variant != 0) {
            (void)insertPair(kits[i].kit, 0);
        }
        if (nativeLastFault() != 0) break;
        // _COPY_APPEARANCE_OF_PED_TO_OUTFIT_COLLECTION (0x02776420) resolves container extras (e.g. hair/nails/flags)
        // when item type == 0x3DF4026D: insert distinct extra hashes if not already listed explicitly.
        if (kits[i].extra != 0 && kits[i].extra != kits[i].kit) {
            bool alreadyListed = false;
            for (int j = 0; j < n; ++j) {
                if (kits[j].kit == kits[i].extra) {
                    alreadyListed = true;
                    break;
                }
            }
            if (!alreadyListed) (void)insertPair(kits[i].extra, 0);
            if (nativeLastFault() != 0) break;
        }
    }

    // 1. Resolve/filter the collection against ped via 0x02772770 (does NOT write/equip to CPed on its own!).
    BOOL filtered = FALSE;
    if (nativeLastFault() == 0) {
        // _FORCE_APPLY_OUTFIT_FROM_COLLECTION_TO_PED(int col, Any outfitPacked64, Entity ped, int flags)
        nativeInit(kForceApplyOutfitFromCollection);
        nativePush64(static_cast<uint64_t>(static_cast<uint32_t>(col)));
        nativePush64(static_cast<uint64_t>(baseOutfitHash));
        pushEntity(ped);
        nativePush64(static_cast<uint64_t>(static_cast<uint32_t>(flags)));
        uint64_t* appRes = nativeCall();
        if (nativeLastFault() == 0 && appRes && (appRes[0] & 0xFF) != 0) filtered = TRUE;
    }

    // 2. Stream collection drawables & set [col+0x7c]=1, [col+0x7d]=1 via _FETCH_OUTFIT_COLLECTION_KITS_ASYNC,
    //    then equip onto CPed via _ADD_INVENTORY_ITEM_TO_PED (0x027782F0 -> equipPedItem).
    BOOL applied = FALSE;
    uint64_t reqHandle = 0;
    uint64_t addHandle = 0;
    if ((filtered || inserted > 0) && nativeExists(kFetchOutfitCollectionKitsAsync) &&
        nativeExists(kAddInventoryItemToPed)) {
        nativeInit(kFetchOutfitCollectionKitsAsync);
        nativePush64(static_cast<uint64_t>(static_cast<uint32_t>(col)));
        nativePush64(0);
        nativePush64(0);
        uint64_t* fetchRes = nativeCall();
        if (nativeLastFault() == 0 && fetchRes) {
            reqHandle = fetchRes[0];
            nativeInit(kAddInventoryItemToPed);
            pushEntity(ped);
            nativePush64(static_cast<uint64_t>(static_cast<uint32_t>(col)));
            nativePush64(0);
            nativePush64(0);
            uint64_t* addRes = nativeCall();
            if (nativeLastFault() == 0 && addRes) {
                addHandle = addRes[0];
                applied = TRUE;
            }
        }
    }

    // 3. Fallback for named/preset outfits when collection equip could not run.
    if (!applied && baseOutfitHash != 0) {
        if (nativeExists(kRequestPedOutfitAsync)) {
            nativeInit(kRequestPedOutfitAsync);
            pushEntity(ped);
            nativePush64(static_cast<uint64_t>(baseOutfitHash));
            nativePush64(0);
            nativePush64(0);
            nativeCall();
        }
        if (nativeExists(kSetPresetOutfitForPed)) {
            nativeInit(kSetPresetOutfitForPed);
            pushEntity(ped);
            nativePush64(static_cast<uint64_t>(baseOutfitHash));
            uint64_t* presetRes = nativeCall();
            if (nativeLastFault() == 0 && presetRes && (presetRes[0] & 0xFF) != 0) applied = TRUE;
        }
    }

    // Hold collection alive briefly so streaming callbacks finish before [col+0x7c] is cleared.
    if (applied) {
        PendingOutfitCol* dst = nullptr;
        PendingOutfitCol* oldest = &g_pendingOutfits[0];
        for (PendingOutfitCol& s : g_pendingOutfits) {
            if (!s.active) {
                dst = &s;
                break;
            }
            if (s.createdMs < oldest->createdMs) oldest = &s;
        }
        if (!dst) {
            releasePendingSlot(*oldest);
            dst = oldest;
        }
        dst->active = true;
        dst->ped = ped;
        dst->col = col;
        dst->reqHandle = reqHandle;
        dst->addHandle = addHandle;
        dst->createdMs = GetTickCount64();
        dst->equippedAfterLoad = false;
        return TRUE;
    }

    if (reqHandle != 0 && nativeExists(kReleaseOutfitRequest)) {
        nativeInit(kReleaseOutfitRequest);
        nativePush64(reqHandle & 0xFFFFFFFFull);
        nativePush64((reqHandle >> 32) & 0xFFFFFFFFull);
        nativeCall();
    }
    if (addHandle != 0 && nativeExists(kReleaseOutfitRequest)) {
        nativeInit(kReleaseOutfitRequest);
        nativePush64(addHandle & 0xFFFFFFFFull);
        nativePush64((addHandle >> 32) & 0xFFFFFFFFull);
        nativeCall();
    }
    nativeInit(kReleaseOutfitCollection);
    nativePush64(static_cast<uint64_t>(static_cast<uint32_t>(col)));
    nativeCall();
    return applied;
}

LH_API int getVehicleModItems(Vehicle veh, uint32_t* outItems, int cap, uint32_t* outBaseItem) {
    if (outBaseItem) *outBaseItem = 0;
    if (!veh.valid()) return -1;
    if (!nativeExists(kGetModItemsOnVehicle)) return -1;

    alignas(16) uint64_t arr = 0;
    nativeInit(kGetModItemsOnVehicle);
    pushEntity(veh);
    nativePush64(reinterpret_cast<uint64_t>(&arr));
    nativeCall();
    if (nativeLastFault() != 0) return -1;

    // _GET_CURRENT_VEHICLE_ITEM dereferences ECS component 0x1E without NULL check if missing (0x04AB3554).
    // Calling _GET_MOD_ITEMS_ON_VEHICLE first (which safely checks 0x5301D10) or skipping on empty handles protects against faults.
    if (outBaseItem && arr != 0 && nativeExists(kGetCurrentVehicleItem)) {
        nativeInit(kGetCurrentVehicleItem);
        pushEntity(veh);
        uint64_t* baseRes = nativeCall();
        if (nativeLastFault() == 0 && baseRes) *outBaseItem = static_cast<uint32_t>(baseRes[0]);
    }
    if (!arr) return 0;

    uint8_t hdr[0x28] = {};
    if (!rd(arr, hdr, sizeof(hdr))) {
        if (!g_loggedVehModWarn) {
            g_loggedVehModWarn = true;
            lhLog("getVehicleModItems: returned array 0x%llX is not readable", static_cast<unsigned long long>(arr));
        }
        return -1;
    }
    uint32_t count = 0, stride = 0;
    std::memcpy(&count, hdr + 0x08, 4);
    std::memcpy(&stride, hdr + 0x10, 4);
    const uint8_t arrFlags = hdr[0x14];

    if (count == 0) return 0;
    if (count > kMaxArrayCount || stride < 4 || stride > 32 || (arrFlags & 1u) != 0) {
        if (!g_loggedVehModWarn) {
            g_loggedVehModWarn = true;
            lhLog("getVehicleModItems: unexpected managed array header (count=%u, stride=%u, flags=0x%02X)", count,
                  stride, arrFlags);
        }
        return -1;
    }

    const uint32_t toRead = (outItems && cap > 0) ? std::min<uint32_t>(count, static_cast<uint32_t>(cap)) : 0u;
    for (uint32_t i = 0; i < toRead; ++i) {
        uint32_t itemHash = 0;
        if (!rd(arr + 0x28ull + static_cast<uint64_t>(i) * stride, &itemHash, sizeof(itemHash)))
            return static_cast<int>(i);
        outItems[i] = itemHash;
    }
    return static_cast<int>(count);
}

LH_API BOOL applyVehicleModItems(Vehicle veh, uint32_t presetHash, const uint32_t* items, int count) {
    if (!veh.valid() || count < 0 || (count > 0 && !items)) return FALSE;
    const int n = std::min<int>(count, static_cast<int>(kMaxVehicleMods));

    BOOL didWork = FALSE;
    if (presetHash != 0 && nativeExists(kApplyVehiclePresetByHash)) {
        nativeInit(kApplyVehiclePresetByHash);
        pushEntity(veh);
        nativePush64(static_cast<uint64_t>(presetHash));
        nativeCall();
        if (nativeLastFault() != 0) return FALSE;
        didWork = TRUE;
    }

    uint32_t cur[kMaxVehicleMods] = {};
    const int curCount = getVehicleModItems(veh, cur, static_cast<int>(kMaxVehicleMods), nullptr);
    const int curN = (curCount > 0) ? std::min<int>(curCount, static_cast<int>(kMaxVehicleMods)) : 0;

    auto contains = [](const uint32_t* list, int len, uint32_t val) {
        for (int i = 0; i < len; ++i)
            if (list[i] == val) return true;
        return false;
    };

    // Remove equipped items no longer in the target set (skip 0).
    if (curN > 0 && nativeExists(kRemoveModItemFromVehicle)) {
        for (int i = 0; i < curN; ++i) {
            if (cur[i] == 0) continue;
            if (contains(items, n, cur[i])) continue;
            nativeInit(kRemoveModItemFromVehicle);
            pushEntity(veh);
            nativePush64(static_cast<uint64_t>(cur[i]));
            nativeCall();
            if (nativeLastFault() != 0) return FALSE;
            didWork = TRUE;
        }
    }

    // Add missing target items (skip 0).
    if (n > 0 && nativeExists(kAddModItemToVehicle)) {
        for (int i = 0; i < n; ++i) {
            if (items[i] == 0) continue;
            if (curN > 0 && contains(cur, curN, items[i])) continue;
            nativeInit(kAddModItemToVehicle);
            pushEntity(veh);
            nativePush64(static_cast<uint64_t>(items[i]));
            nativeCall();
            if (nativeLastFault() != 0) return FALSE;
            didWork = TRUE;
        }
    }

    return didWork || (presetHash == 0 && n == 0 && curN == 0);
}

LH_API int getNearbyEntities(Ped center, BOOL vehicles, Entity* out, int cap) {
    if (!center.valid()) return -1;
    const uint64_t nativeId = vehicles ? kGetPedNearbyVehicles : kGetPedNearbyPeds;
    if (!nativeExists(nativeId)) return -1;

    alignas(16) uint64_t arr = 0;
    nativeInit(nativeId);
    pushEntity(center);
    nativePush64(reinterpret_cast<uint64_t>(&arr));
    if (!vehicles) nativePush64(static_cast<uint64_t>(static_cast<uint32_t>(-1)));  // ignorePedType = -1 (none)
    nativeCall();
    if (nativeLastFault() != 0) return -1;
    if (!arr) return 0;

    uint8_t hdr[0x28] = {};
    if (!rd(arr, hdr, sizeof(hdr))) {
        if (!g_loggedNearbyWarn) {
            g_loggedNearbyWarn = true;
            lhLog("getNearbyEntities: returned array 0x%llX is not readable", static_cast<unsigned long long>(arr));
        }
        return -1;
    }
    uint32_t count = 0, stride = 0;
    std::memcpy(&count, hdr + 0x08, 4);
    std::memcpy(&stride, hdr + 0x10, 4);
    const uint8_t arrFlags = hdr[0x14];

    if (count == 0) return 0;
    if (count > kMaxArrayCount || stride != sizeof(Entity) || (arrFlags & 1u) != 0) {
        if (!g_loggedNearbyWarn) {
            g_loggedNearbyWarn = true;
            lhLog("getNearbyEntities: unexpected managed array header (count=%u, stride=%u, flags=0x%02X)", count,
                  stride, arrFlags);
        }
        return -1;
    }

    const uint32_t toRead = (out && cap > 0) ? std::min<uint32_t>(count, static_cast<uint32_t>(cap)) : 0u;
    uint32_t written = 0;
    for (uint32_t i = 0; i < toRead; ++i) {
        Entity e{};
        if (!rd(arr + 0x28ull + static_cast<uint64_t>(i) * sizeof(Entity), &e, sizeof(e))) break;
        if (e.valid()) out[written++] = e;
    }
    return static_cast<int>(written);
}

namespace {

constexpr uint32_t kBuild1021 = 1794606036u;
// Verified GTA VI 1.0.2.1 RVAs (docs/research/weltzustand.md):
//   0x023D7400 (IS_IPL_ACTIVE_HASH): [image+0x9DF7928]=numGroups, [image+0x9DF7930]=groups (stride 0x210, 16 ctrl + 16*0x20 slots)
//   0x03E93AB0 (IS_INTERIOR_ENTITY_SET_ACTIVE): [image+0x9E576C8]=CInteriorProxy pool (+0xFC count, +0x100 arr, stride 0x18)
constexpr uint64_t kRvaIplNumGroups = 0x9DF7928ull;
constexpr uint64_t kRvaIplGroupsPtr = 0x9DF7930ull;
constexpr uint64_t kRvaInteriorPoolPtr = 0x9E576C8ull;

bool g_loggedIplWarn = false;
bool g_loggedInteriorSetWarn = false;

}  // namespace

LH_API int getActiveIpls(LhIplEntry* out, int cap) {
    if (getGameVersion() != kBuild1021) return -1;
    const uint64_t base = reinterpret_cast<uint64_t>(getGameBase());
    if (!base) return -1;

    uint32_t numGroups = 0;
    uint64_t groupsPtr = 0;
    if (!rd(base + kRvaIplNumGroups, &numGroups, sizeof(numGroups)) ||
        !rd(base + kRvaIplGroupsPtr, &groupsPtr, sizeof(groupsPtr))) {
        if (!g_loggedIplWarn) {
            g_loggedIplWarn = true;
            lhLog("getActiveIpls: failed to read IPL table header");
        }
        return -1;
    }
    if (numGroups == 0) return 0;
    if (numGroups > 4096u || (numGroups & (numGroups - 1u)) != 0u || !groupsPtr) {
        if (!g_loggedIplWarn) {
            g_loggedIplWarn = true;
            lhLog("getActiveIpls: unexpected IPL table layout (numGroups=%u, ptr=0x%llX)", numGroups,
                  static_cast<unsigned long long>(groupsPtr));
        }
        return -1;
    }

    int total = 0;
    for (uint32_t g = 0; g < numGroups; ++g) {
        uint8_t grp[0x210] = {};
        if (!rd(groupsPtr + static_cast<uint64_t>(g) * 0x210ull, grp, sizeof(grp))) return total > 0 ? total : -1;
        for (uint32_t i = 0; i < 16u; ++i) {
            if ((grp[i] & 0x80u) != 0u) continue;  // empty or deleted Swiss-Table slot
            const uint8_t* slot = grp + 0x10u + i * 0x20u;
            uint64_t hash = 0;
            std::memcpy(&hash, slot, sizeof(hash));
            if (hash == 0) continue;
            const uint8_t state = slot[0x18];
            if (out && cap > 0 && total < cap) {
                out[total].hash = hash;
                out[total].active = (state != 3u) ? 1u : 0u;
            }
            ++total;
        }
    }
    return total;
}

LH_API int getInteriorEntitySets(int interiorId, uint32_t* outSets, int cap) {
    if (interiorId <= 0 || getGameVersion() != kBuild1021) return -1;
    const uint64_t base = reinterpret_cast<uint64_t>(getGameBase());
    if (!base) return -1;

    uint64_t poolPtr = 0;
    if (!rd(base + kRvaInteriorPoolPtr, &poolPtr, sizeof(poolPtr)) || !poolPtr) return -1;

    uint64_t poolData = 0;
    uint32_t poolStride = 0;
    uint64_t flagsPtr = 0;
    uint32_t poolMask = 0;
    if (!rd(poolPtr + 0x00, &poolData, sizeof(poolData)) || !rd(poolPtr + 0x08, &poolStride, sizeof(poolStride)) ||
        !rd(poolPtr + 0x28, &flagsPtr, sizeof(flagsPtr)) || !rd(poolPtr + 0x30, &poolMask, sizeof(poolMask))) {
        if (!g_loggedInteriorSetWarn) {
            g_loggedInteriorSetWarn = true;
            lhLog("getInteriorEntitySets: failed to read CInteriorProxy pool header");
        }
        return -1;
    }
    if (!poolData || !flagsPtr || poolStride < 0x110u || poolStride > 0x4000u) return -1;

    const uint32_t uid = static_cast<uint32_t>(interiorId);
    const uint32_t slot = uid >> 8;
    if (slot > 65535u) return -1;

    uint32_t flag = 0;
    if (!rd(flagsPtr + static_cast<uint64_t>(slot) * 4ull, &flag, sizeof(flag))) return -1;
    if (((~flag) & poolMask) != 0u) return -1;
    if (((flag ^ (uid << 24)) & 0x7F000000u) != 0u) return -1;

    const uint64_t proxy = poolData + static_cast<uint64_t>(slot) * poolStride;
    uint32_t count = 0;
    uint64_t arrPtr = 0;
    if (!rd(proxy + 0xFC, &count, sizeof(count)) || !rd(proxy + 0x100, &arrPtr, sizeof(arrPtr))) return -1;
    if (count == 0) return 0;
    if (count > 256u || !arrPtr) return -1;

    const uint32_t toRead = (outSets && cap > 0) ? std::min<uint32_t>(count, static_cast<uint32_t>(cap)) : 0u;
    for (uint32_t i = 0; i < toRead; ++i) {
        uint32_t setHash = 0;
        if (!rd(arrPtr + static_cast<uint64_t>(i) * 0x18ull, &setHash, sizeof(setHash))) return static_cast<int>(i);
        outSets[i] = setHash;
    }
    return static_cast<int>(count);
}
