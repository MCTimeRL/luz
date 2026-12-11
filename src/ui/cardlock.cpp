#include "ui/cardlock.h"

#include <string>

namespace luz::ui {

CardLock::CardLock(LONG id) : id_(id) {
    const std::wstring name = L"Local\\LuzCard-" + std::to_wstring(GetCurrentProcessId());
    map_ = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(LONG), name.c_str());
    if (map_) owner_ = static_cast<volatile LONG*>(MapViewOfFile(map_, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(LONG)));
}

CardLock::~CardLock() {
    if (owner_) UnmapViewOfFile(const_cast<LONG*>(owner_));
    if (map_) CloseHandle(map_);
}

void CardLock::claim() {
    if (owner_) InterlockedExchange(owner_, id_);
}

bool CardLock::lost() const {
    return owner_ && InterlockedCompareExchange(owner_, 0, 0) != id_;
}

}  // namespace luz::ui
