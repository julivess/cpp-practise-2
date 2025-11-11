#pragma once

#include <atomic>
#include <memory>
#include <array>

class Incrementer {
public:
    explicit Incrementer(std::atomic<int64_t>* counter) : counter_{counter} {
    }

    void Increment() {
        counter_->fetch_add(1);
    }

private:
    std::atomic<int64_t>* counter_;
};

class ReadWriteAtomicCounter {
public:
    ReadWriteAtomicCounter() {
        for (auto& counter : counters_) {
            counter.value.store(0);
        }
    }

    std::unique_ptr<Incrementer> GetIncrementer() {
        thread_local size_t counter_index = next_counter_index.fetch_add(1);
        counter_index %= counters_.size();

        return std::make_unique<Incrementer>(&counters_[counter_index].value);
    }

    int64_t GetValue() const {
        int64_t sum = 0;
        for (const auto& counter : counters_) {
            sum += counter.value.load(std::memory_order_relaxed);
        }
        std::atomic_thread_fence(std::memory_order_acquire);
        return sum;
    }

private:
    struct alignas(64) AlignedCounter {
        std::atomic<int64_t> value{0};
    };
    std::array<AlignedCounter, 32> counters_;
    static inline std::atomic<size_t> next_counter_index{0};
};
