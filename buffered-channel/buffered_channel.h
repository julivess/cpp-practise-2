#pragma once

#include <optional>
#include <mutex>
#include <queue>
#include <condition_variable>
#include <stdexcept>
#include <atomic>

template <class T>
class BufferedChannel {
public:
    explicit BufferedChannel(uint32_t size) : capacity_{size} {
    }

    void Send(const T& value) {
        SendImpl(value);
    }

    void Send(T&& value) {
        SendImpl(std::move(value));
    }

    std::optional<T> Recv() {
        std::unique_lock lock(mutex_);

        cv_recv_.wait(lock, [this] { return !queue_.empty() || closed_; });

        if (queue_.empty()) {
            return std::nullopt;
        }

        T value = std::move(const_cast<T&>(queue_.front()));
        queue_.pop();
        cv_send_.notify_all();
        return value;
    }

    void Close() {
        std::lock_guard lock(mutex_);
        closed_ = true;
        cv_send_.notify_all();
        cv_recv_.notify_all();
    }

private:
    template <class U>
    void SendImpl(U&& value) {
        std::unique_lock lock(mutex_);

        if (closed_) {
            throw std::runtime_error("Error");
        }

        cv_send_.wait(lock, [this] { return closed_ || queue_.size() < capacity_; });
        if (closed_) {
            throw std::runtime_error("Error");
        }

        queue_.push(std::forward<U>(value));
        cv_recv_.notify_all();
    }
    std::queue<T> queue_;
    uint32_t capacity_;
    bool closed_ = false;
    std::mutex mutex_;
    std::condition_variable cv_;
    std::condition_variable cv_send_;
    std::condition_variable cv_recv_;
};
