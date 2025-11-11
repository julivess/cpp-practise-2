#include "mpsc_stack.h"
#include "runner.h"

#include <chrono>
#include <thread>

#include <catch2/catch_test_macros.hpp>
#include <catch2/benchmark/catch_benchmark.hpp>

using namespace std::chrono_literals;

TEST_CASE("Pop") {
    MPSCStack<int> stack;

    TimeRunner pop_runner{1200ms, 1};
    pop_runner.Do([&] { stack.Pop(); });

    TimeRunner runner{1s, 8};
    for (auto i = 0; i < 8; ++i) {
        runner.Do([&] { stack.Push(42); });
    }
    REQUIRE(runner.Wait() < 150ns);
}

TEST_CASE("PopAll") {
    MPSCStack<int> stack;

    TimeRunner runner{1s, 2};
    runner.Do([&] { stack.Push(24); });

    size_t count = 0;
    runner.Do([&] {
        std::this_thread::sleep_for(10ms);
        stack.PopAll([&](auto&&) { ++count; });
    });

    runner.Wait();
    CHECK(count > 5'000'000);
}
