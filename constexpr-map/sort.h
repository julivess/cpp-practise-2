#pragma once

#include "constexpr_map.h"

template <class K, class V, int S>
constexpr auto Sort(ConstexprMap<K, V, S> map) {
    if (map.Size() == 0) {
        return map;
    }

    for (size_t i = 0; i < map.Size() - 1; ++i) {
        size_t target_index = i;
        for (size_t j = i + 1; j < map.Size(); ++j) {
            if constexpr (std::is_integral_v<K>) {
                if (map.GetByIndex(target_index) < map.GetByIndex(j)) {
                    target_index = j;
                }
            } else if (map.GetByIndex(target_index) > map.GetByIndex(j)) {
                target_index = j;
            }
        }
        if (target_index != i) {
            std::swap(map.GetByIndex(i), map.GetByIndex(target_index));
        }
    }
    return map;
}