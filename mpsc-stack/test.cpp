#include "mpsc_stack.h"

#include <algorithm>
#include <thread>
#include <ranges>
#include <map>
#include <tuple>
#include <string>
#include <memory>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>

using Catch::Matchers::RangeEquals;

TEST_CASE("PushPop") {
    MPSCStack<int> stack;
    stack.Push(1);
    stack.Push(2);

    auto x = stack.Pop();
    REQUIRE(x == 2);

    x = stack.Pop();
    REQUIRE(x == 1);

    x = stack.Pop();
    REQUIRE_FALSE(x.has_value());
}

TEST_CASE("SingleThread") {
    constexpr auto kRange = std::views::iota(0, 1024);

    MPSCStack<int> stack;
    for (auto i : kRange) {
        stack.Push(i);
    }

    std::vector<int> extracted;
    stack.PopAll([&](int value) { extracted.push_back(value); });
    REQUIRE_THAT(extracted, RangeEquals(kRange | std::views::reverse));
}

TEST_CASE("Destructor") {
    MPSCStack<int> stack;
    stack.Push(1);
    stack.Push(2);
    stack.Push(3);
}

TEST_CASE("MoveOnly") {
    MPSCStack<std::unique_ptr<std::string>> stack;
    stack.Push(std::make_unique<std::string>("aba"));
    stack.Push(std::make_unique<std::string>("caba"));

    auto x = stack.Pop();
    REQUIRE(x.has_value());
    REQUIRE(**x == "caba");

    stack.Push(std::make_unique<std::string>("foo"));
    auto n = 0;
    auto check = [&](std::unique_ptr<std::string> s) {
        REQUIRE(n < 2);
        if (n == 0) {
            REQUIRE(*s == "foo");
        } else {
            REQUIRE(*s == "aba");
        }
        ++n;
    };

    stack.PopAll(check);
    CHECK(n == 2);
}

TEST_CASE("Threaded") {
    constexpr auto kN = 100'000;
    constexpr auto kRange = std::views::iota(0, kN);
    constexpr auto kNumProducers = 8;

    MPSCStack<int> stack;
    std::map<int, size_t> extracted;

    std::jthread consumer{[&](std::stop_token token) {
        auto save = [&](int value) { ++extracted[value]; };
        while (!token.stop_requested()) {
            stack.PopAll(save);
        }
        stack.PopAll(save);
    }};

    std::vector<std::jthread> threads;
    for (auto i = 0; i < kNumProducers; ++i) {
        threads.emplace_back([&] {
            for (auto j : kRange) {
                stack.Push(j);
            }
        });
    }

    threads.clear();
    consumer.request_stop();
    consumer.join();
    REQUIRE_THAT(extracted | std::views::keys, RangeEquals(kRange));
    REQUIRE(std::ranges::count(extracted | std::views::values, kNumProducers) == kN);
}
