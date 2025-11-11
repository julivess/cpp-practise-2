#pragma once

#include <mutex>
#include <condition_variable>

class RWLock {
public:
    void Read(auto func) {
        std::unique_lock lock{mutex_};

        cv_.wait(lock, [this] { return active_writers_ == 0; });

        ++active_readers_;
        lock.unlock();

        try {
            func();
        } catch (...) {
            EndRead();
            throw;
        }
        EndRead();
    }

    void Write(auto func) {
        std::unique_lock lock{mutex_};

        cv_.wait(lock, [this] { return active_readers_ == 0 && active_writers_ == 0; });

        ++active_writers_;
        lock.unlock();

        try {
            func();
        } catch (...) {
            EndWrite();
            throw;
        }
        EndWrite();
    }

private:
    void EndRead() {
        std::lock_guard lock{mutex_};
        if (--active_readers_ == 0) {
            cv_.notify_all();
        }
    }

    void EndWrite() {
        std::lock_guard lock{mutex_};
        --active_writers_;
        cv_.notify_all();
    }

    std::mutex mutex_;
    std::condition_variable cv_;
    int active_readers_ = 0;
    int active_writers_ = 0;
};