#pragma once

#include <atomic>
#include <cstddef>
#include <vector>
#include <memory>

template <class T>
struct alignas(64) Cell {
    std::atomic<size_t> generation;
    T value;

    Cell() : generation(0) {
    }
};

template <class T>
class MPMCBoundedQueue {
public:
    explicit MPMCBoundedQueue(size_t size)
        : head_(0),
          tail_(0),
          capacity_(NextPowerOfTwo(size)),
          mask_(capacity_ - 1),
          buffer_(capacity_) {

        for (size_t i = 0; i < capacity_; ++i) {
            buffer_[i].generation.store(i);
        }
    }

    bool Enqueue(const T& value) {
        return EnqueueImpl(value);
    }

    bool Enqueue(T&& value) {
        return EnqueueImpl(std::move(value));
    }

    bool Dequeue(T& data) {
        size_t current_head = head_.load();

        while (true) {
            Cell<T>& cell = buffer_[current_head & mask_];
            size_t cell_generation = cell.generation.load();

            if (cell_generation == current_head + 1) {
                if (head_.compare_exchange_weak(current_head, current_head + 1)) {
                    data = std::move(cell.value);
                    cell.generation.store(current_head + capacity_);
                    return true;
                }
            } else {
                if (cell_generation == current_head) {
                    return false;
                }
                current_head = head_.load();
            }
        }
    }

    MPMCBoundedQueue(const MPMCBoundedQueue&) = delete;
    MPMCBoundedQueue& operator=(const MPMCBoundedQueue&) = delete;
    MPMCBoundedQueue(MPMCBoundedQueue&&) = delete;
    MPMCBoundedQueue& operator=(MPMCBoundedQueue&&) = delete;

private:
    template <typename U>
    bool EnqueueImpl(U&& value) {
        size_t current_tail = tail_.load();

        while (true) {
            Cell<T>& cell = buffer_[current_tail & mask_];
            size_t cell_generation = cell.generation.load();

            if (cell_generation == current_tail) {
                if (tail_.compare_exchange_weak(current_tail, current_tail + 1)) {
                    cell.value = std::forward<U>(value);
                    cell.generation.store(current_tail + 1);
                    return true;
                }
            } else {
                size_t current_head = head_.load();
                if (current_tail >= current_head + capacity_) {
                    return false;
                }
                current_tail = tail_.load();
            }
        }
    }

    static size_t NextPowerOfTwo(size_t n) {
        if (n == 0) {
            return 1;
        }
        if ((n & (n - 1)) == 0) {
            return n;
        }

        size_t power = 1;
        while (power < n) {
            power <<= 1;
        }
        return power;
    }

    alignas(64) std::atomic<size_t> head_;
    alignas(64) std::atomic<size_t> tail_;
    const size_t capacity_;
    const size_t mask_;
    std::vector<Cell<T>> buffer_;
};