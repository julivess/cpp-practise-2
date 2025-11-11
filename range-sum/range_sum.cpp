#include "range_sum.h"

uint64_t RangeSum(uint64_t from, uint64_t to, uint64_t step) {
    if (from >= to) {
        return 0;
    }
    uint64_t n_elem = ((to - from - 1) / step) + 1;
    return n_elem * (2 * from + (n_elem - 1) * step) / 2;
}
