#pragma once

#include <mutex>
#include <condition_variable>
#include <queue>

class Semaphore {
public:
    explicit Semaphore(int count) : count_{count} {
    }

    void Acquire(auto callback) {
        std::unique_lock lock{mutex_};

        if (count_ > 0 && waiting_queue_.empty()) {
            callback(count_);
            return;
        }

        auto my_turn = next_ticket_++;
        waiting_queue_.push(my_turn);

        cv_.wait(lock, [this, my_turn] { return count_ > 0 && waiting_queue_.front() == my_turn; });

        waiting_queue_.pop();
        callback(count_);

        if (count_ > 0 && !waiting_queue_.empty()) {
            cv_.notify_all();
        }
    }

    void Acquire() {
        Acquire([](int& value) { --value; });
    }

    void Release() {
        std::lock_guard lock{mutex_};
        ++count_;
        if (!waiting_queue_.empty()) {
            cv_.notify_all();
        }
    }

private:
    int count_;
    std::mutex mutex_;
    std::condition_variable cv_;

    std::queue<int> waiting_queue_;
    int next_ticket_ = 0;
};
