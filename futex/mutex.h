#pragma once

#include <atomic>

#include <linux/futex.h>
#include <sys/syscall.h>
#include <sys/time.h>

inline void FutexWait(int* value, int expected_value) {
    syscall(SYS_futex, value, FUTEX_WAIT_PRIVATE, expected_value, nullptr, nullptr, 0);
}

inline void FutexWake(int* value, int count) {
    syscall(SYS_futex, value, FUTEX_WAKE_PRIVATE, count, nullptr, nullptr, 0);
}

class Mutex {
public:
    void Lock() {
        if (state_.fetch_add(1) == 0) {
            return;
        }

        while (state_.exchange(2) != 0) {
            FutexWait(reinterpret_cast<int*>(&state_), 2);
        }
    }

    void Unlock() {
        if (state_.exchange(0) == 2) {
            FutexWake(reinterpret_cast<int*>(&state_), 1);
        }
    }

private:
    std::atomic<int> state_;
};