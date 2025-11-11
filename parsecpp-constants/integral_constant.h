#pragma once

#include <cstddef>
#include <type_traits>
#include <concepts>
#include <string_view>

namespace ps {
template <size_t N>
struct SSizet {
    static constexpr size_t kValue = N;
    constexpr operator size_t() const {
        return kValue;
    }
};

namespace literals {

template <size_t Acc>
consteval size_t ParseDigits() {
    return Acc;
}

template <size_t Acc, char First, char... Rest>
consteval size_t ParseDigits() {
    return ParseDigits<Acc * 10 + (First - '0'), Rest...>();
}

template <char... Digits>
consteval auto ParseSize() {
    constexpr size_t kResult = ParseDigits<0, Digits...>();
    return SSizet<kResult>{};
}

template <char... C>
consteval auto operator""_const() {
    return ParseSize<C...>();
}
}  // namespace literals

template <size_t L, size_t R>
constexpr auto operator==(SSizet<L>, SSizet<R>) {
    if constexpr (L == R) {
        return std::true_type{};
    } else {
        return std::false_type{};
    }
}

template <size_t L, size_t R>
constexpr auto operator!=(SSizet<L>, SSizet<R>) {
    if constexpr (L != R) {
        return std::true_type{};
    } else {
        return std::false_type{};
    }
}

template <size_t L, size_t R>
constexpr auto operator<(SSizet<L>, SSizet<R>) {
    if constexpr (L < R) {
        return std::true_type{};
    } else {
        return std::false_type{};
    }
}

template <size_t L, size_t R>
constexpr auto operator>(SSizet<L>, SSizet<R>) {
    if constexpr (L > R) {
        return std::true_type{};
    } else {
        return std::false_type{};
    }
}

template <size_t L, size_t R>
constexpr auto operator+(SSizet<L>, SSizet<R>) {
    return SSizet<L + R>{};
}

template <size_t L, size_t R>
constexpr auto operator-(SSizet<L>, SSizet<R>) {
    return SSizet<L - R>{};
}

template <size_t L, size_t R>
constexpr auto operator*(SSizet<L>, SSizet<R>) {
    return SSizet<L * R>{};
}

template <size_t L, size_t R>
constexpr auto operator/(SSizet<L>, SSizet<R>) {
    return SSizet<L / R>{};
}

}  // namespace ps
