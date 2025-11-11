#include "rw_counter.h"

#include <chrono>
#include <future>
#include <vector>
#include <thread>

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Simple") {
    ReadWriteAtomicCounter counter;
    REQUIRE(counter.GetValue() == 0);

    auto i1 = counter.GetIncrementer();
    i1->Increment();
    REQUIRE(counter.GetValue() == 1);

    auto i2 = counter.GetIncrementer();
    i2->Increment();
    REQUIRE(counter.GetValue() == 2);

    i1->Increment();
    REQUIRE(counter.GetValue() == 3);

    counter.GetIncrementer()->Increment();
    REQUIRE(counter.GetValue() == 4);
}

TEST_CASE("Data race") {
    ReadWriteAtomicCounter counter;
    std::jthread t1{[&] { counter.GetIncrementer(); }};
    std::jthread t2{[&] { counter.GetValue(); }};
}

TEST_CASE("Increments") {
    static constexpr auto kNumIncrements = 100'000;
    static constexpr auto kNumThreads = 10;

    ReadWriteAtomicCounter counter;

    std::vector<std::jthread> threads;
    for (auto i = 0; i < kNumThreads; ++i) {
        threads.emplace_back([&] {
            auto incrementer = counter.GetIncrementer();
            for (auto i = 0; i < kNumIncrements; ++i) {
                incrementer->Increment();
            }
        });
    }
    threads.clear();

    REQUIRE(counter.GetValue() == kNumIncrements * kNumThreads);
}

TEST_CASE("Don't grow counters per thread") {
    using namespace std::chrono_literals;
    static constexpr auto kNumIncrements = 100'000;

    ReadWriteAtomicCounter counter;

    std::jthread inc{[&] {
        for (auto _ = 0; _ < kNumIncrements; ++_) {
            counter.GetIncrementer()->Increment();
        }
    }};
    inc.join();

    std::stop_source stop;

    auto num_reads = std::async(std::launch::async, [&] {
        auto result = 0ul;
        [[maybe_unused]] auto sum = 0ull;
        while (!stop.stop_requested()) {
            sum += counter.GetValue();
            ++result;
        }
        return result;
    });

    std::this_thread::sleep_for(1s);
    stop.request_stop();

    REQUIRE(num_reads.get() > 500'000);
}
