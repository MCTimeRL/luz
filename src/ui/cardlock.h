// One Luz card at a time: Luz and LuzMenu each claim the card when they open, and the one that sees another claim
// closes. The claim lives in a small named mapping of this process, so any number of plugins share it without
// knowing each other.
#pragma once
#include <windows.h>

namespace luz::ui {

class CardLock {
public:
    // ID: who this is (1 Luz, 2 LuzMenu).
    explicit CardLock(LONG id);
    ~CardLock();
    CardLock(const CardLock&) = delete;
    CardLock& operator=(const CardLock&) = delete;

    // This card opened: the others close.
    void claim();
    // Whether another card claimed it after this one did.
    bool lost() const;

private:
    LONG id_;
    HANDLE map_ = nullptr;
    volatile LONG* owner_ = nullptr;
};

}  // namespace luz::ui
