#include "is_prime.h"

#include <cmath>
#include <atomic>
#include <thread>
#include <vector>

bool IsPrime(uint64_t x) {
    if (x == 2) {
        return true;
    }
    if (x < 2 || x % 2 == 0) {
        return false;
    }
    auto root = static_cast<uint64_t>(std::sqrt(x));
    auto bound = std::min(root + 6, x);
    std::atomic<bool> divisor_found{false};
    unsigned num_threads = std::max(1u, std::thread::hardware_concurrency());
    if (bound - 2 < 1000) {
        num_threads = 1;
    }

    uint64_t chunk_size = (bound + num_threads - 3) / num_threads;
    std::vector<std::thread> threads;
    threads.reserve(num_threads);

    for (unsigned t = 0; t < num_threads; ++t) {
        threads.emplace_back([&, t]() {
            uint64_t start = 2 + t * chunk_size;
            uint64_t end = std::min(start + chunk_size, bound);

            uint64_t i = (start % 2 == 0) ? start + 1 : start;
            if (i < 3) {
                i = 3;
            }

            for (; i < end && !divisor_found.load(); i += 2) {
                if (x % i == 0) {
                    divisor_found.store(true);
                    return;
                }
            }
        });
    }

    for (auto& thread : threads) {
        thread.join();
    }
    return !divisor_found.load();
}
