#pragma once

#include <atomic>
#include <thread>

class RWSpinLock {
public:
    void LockRead() {
        uint32_t expected = lock_.load();
        while (true) {
            while (expected & 1u) {
                std::this_thread::yield();
                expected = lock_.load();
            }

            uint32_t desired = expected + 2u;
            if (lock_.compare_exchange_weak(expected, desired)) {
                break;
            }
        }
    }

    void UnlockRead() {
        lock_.fetch_sub(2u);
    }

    void LockWrite() {
        uint32_t expected = 0;
        while (true) {
            while (lock_.load() != 0) {
                std::this_thread::yield();
            }

            if (lock_.compare_exchange_weak(expected, 1u)) {
                break;
            }
            expected = 0;
        }
    }

    void UnlockWrite() {
        lock_.store(0);
    }

private:
    std::atomic<uint32_t> lock_{0};
};
