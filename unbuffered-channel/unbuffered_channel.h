#pragma once

#include <optional>
#include <mutex>
#include <condition_variable>
#include <stdexcept>
#include <queue>

template <class T>
struct SenderState {
    T value;
    std::condition_variable cv;
    bool completed = false;

    SenderState(const T& val) : value(val) {
    }
    SenderState(T&& val) : value(std::move(val)) {
    }
};

template <class T>
class UnbufferedChannel {
public:
    void Send(const T& value) {
        SendImpl(value);
    }

    void Send(T&& value) {
        SendImpl(std::move(value));
    }

    std::optional<T> Recv() {
        std::unique_lock lock(mutex_);

        cv_recv_.wait(lock, [this] { return closed_ || !send_queue_.empty(); });

        if (closed_) {
            return std::nullopt;
        }

        auto& sender = send_queue_.front();
        T value = std::move(sender->value);
        sender->completed = true;
        sender->cv.notify_one();
        send_queue_.pop();

        return value;
    }

    void Close() {
        std::lock_guard lock(mutex_);
        closed_ = true;
        cv_recv_.notify_all();
        while (!send_queue_.empty()) {
            auto& sender = send_queue_.front();
            sender->cv.notify_one();
            send_queue_.pop();
        }
    }

private:
    template <class U>
    void SendImpl(U&& value) {
        std::unique_lock lock(mutex_);

        auto send = SenderState<T>(std::forward<U>(value));
        auto sender_ptr = &send;
        send_queue_.push(sender_ptr);

        cv_recv_.notify_one();

        sender_ptr->cv.wait(lock, [this, sender_ptr] { return closed_ || sender_ptr->completed; });

        if (closed_ && !sender_ptr->completed) {
            throw std::runtime_error("Error");
        }
    }

    std::queue<SenderState<T>*> send_queue_;
    bool closed_ = false;
    std::mutex mutex_;
    std::condition_variable cv_recv_;
};
