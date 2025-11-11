#pragma once

#include <cstddef>
#include <iterator>

namespace details {
template <typename It>
void DoAdvance(It& it, ptrdiff_t n, std::input_iterator_tag) {
    while (n-- > 0) {
        ++it;
    }
}

template <typename It>
void DoAdvance(It& it, ptrdiff_t n, std::output_iterator_tag) {
    while (n-- > 0) {
        ++it;
    }
}

template <typename It>
void DoAdvance(It& it, ptrdiff_t n, std::bidirectional_iterator_tag) {
    while (n > 0) {
        ++it;
        --n;
    }
    while (n < 0) {
        --it;
        ++n;
    }
}

template <typename It>
void DoAdvance(It& it, ptrdiff_t n, std::random_access_iterator_tag) {
    it += n;
}

}  // namespace details

template <class Iterator>
constexpr void Advance(Iterator& iterator, ptrdiff_t n) {
    details::DoAdvance(iterator, n, typename std::iterator_traits<Iterator>::iterator_category());
}
