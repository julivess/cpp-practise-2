#pragma once

#include <cmath>
#include <numeric>
#include <iterator>
#include <thread>
#include <vector>

template <std::random_access_iterator Iterator, class T>
T Reduce(Iterator first, Iterator last, const T& init, auto func) {
    uint64_t sequence_size = std::distance(first, last);
    if (sequence_size == 0) {
        return init;
    }

    unsigned num_threads = std::max(1u, std::thread::hardware_concurrency());
    num_threads = std::min(num_threads, static_cast<unsigned>(sequence_size));

    if (sequence_size < 10000 || num_threads == 1) {
        return std::reduce(first, last, init, func);
    }

    uint64_t chunk_size = sequence_size / num_threads;
    uint64_t remainder = sequence_size % num_threads;

    std::vector<std::thread> threads;
    std::vector<T> results(num_threads);

    uint64_t start_idx = 0;
    for (size_t t = 0; t < num_threads; ++t) {

        uint64_t end_idx = start_idx + chunk_size + (t < remainder ? 1 : 0);
        threads.emplace_back([&, t, start_idx, end_idx]() {
            auto start = first + start_idx;
            auto end = first + std::min(end_idx, sequence_size);

            results[t] = std::reduce(start + 1, end, *start, func);
        });
        start_idx = end_idx;
    }

    for (auto& thread : threads) {
        thread.join();
    }

    return std::reduce(results.begin(), results.end(), init, func);
}
