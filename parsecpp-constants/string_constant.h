#pragma once

#include <string_view>

namespace ps {
template <char... C>
struct SString {
    static constexpr std::string_view Value() noexcept {
        static constexpr char kChars[] = {C...};
        return std::string_view{kChars, sizeof...(C)};
    }

    static constexpr std::string_view kValue = Value();

    constexpr std::string_view operator()() const noexcept {
        return kValue;
    };

    constexpr size_t Size() const noexcept {
        return sizeof...(C);
    };
};

template <char... L, char... R>
constexpr auto operator==(SString<L...>, SString<R...>) {
    if constexpr (sizeof...(L) != sizeof...(R)) {
        return std::false_type{};
    }
    return std::bool_constant<((L == R) && ...)>{};
}

template <char... L, char... R>
constexpr auto operator!=(SString<L...>, SString<R...>) {
    return std::bool_constant<!((L == R) && ...)>{};
}

template <char... L, char... R>
constexpr auto operator+(SString<L...>, SString<R...>) {
    return SString<L..., R...>{};
}

namespace literals {
__extension__ template <typename T, T... Chars>
consteval auto operator""_cs() {
    return SString<Chars...>{};
}
}  // namespace literals
}  // namespace ps
