#pragma once

#include <chrono>
#include <queue>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <utility>

template <class T>
class TimerQueue {
public:
    template <class... Args>
    void Add(std::chrono::system_clock::time_point at, Args&&... args) {
        std::lock_guard lock{mutex_};

        bool was_empty = queue_.empty();
        bool is_earliest = was_empty || at < queue_.top().time_point;

        queue_.emplace(at, T{std::forward<Args>(args)...});
        if (is_earliest) {
            cv_.notify_all();
        }
    }

    T Pop() {
        std::unique_lock lock{mutex_};

        while (true) {
            cv_.wait(lock, [this] { return !queue_.empty(); });

            auto min_time = queue_.top().time_point;
            auto now = std::chrono::system_clock::now();

            if (now >= min_time) {
                T result = std::move(const_cast<T&>(queue_.top().value));
                queue_.pop();
                return result;
            }

            cv_.wait_until(lock, min_time);
        }
    }

private:
    struct Item {
        std::chrono::system_clock::time_point time_point;
        T value;

        bool operator<(const Item& other) const {
            return time_point > other.time_point;
        }
    };

    std::priority_queue<Item> queue_;
    std::mutex mutex_;
    std::condition_variable cv_;
};
