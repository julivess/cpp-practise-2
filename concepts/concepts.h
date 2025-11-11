#pragma once

#include <concepts>
#include <optional>
#include <variant>
#include <ranges>
#include <type_traits>
#include <string>
#include <utility>

template <typename P, typename T>
concept Predicate = requires(P& p, T& t) {
    { p(t) } -> std::same_as<bool>;
};

template <class T>
concept Indexable = requires(T s) {
    { s.begin() } -> std::random_access_iterator;
    { s.end() } -> std::random_access_iterator;
} || requires(T s, size_t ind) {
    { s[ind] } -> std::convertible_to<std::remove_cvref_t<decltype(s[ind])>>;
    requires !std::is_void_v<std::remove_cvref_t<decltype(s[ind])>>;
};

template <typename T>
concept ToString = std::convertible_to<T, std::string_view> || std::convertible_to<T, std::string>;

template <typename>
struct IsVariant : std::false_type {};
template <typename... Ts>
struct IsVariant<std::variant<Ts...>> : std::true_type {};

template <typename T>
constexpr bool IsSerializableToJson() {
    if constexpr (std::integral<T> || std::floating_point<T> || std::same_as<T, bool>) {
        return true;
    }
    if constexpr (ToString<T>) {
        return true;
    }
    if constexpr (requires(T t) {
                      typename T::value_type;
                      { t.has_value() } -> std::same_as<bool>;
                      { t.value() };
                  }) {
        return IsSerializableToJson<typename T::value_type>();
    }
    if constexpr (IsVariant<T>::value) {
        return []<typename... Ts>(std::variant<Ts...>*) {
            return (IsSerializableToJson<Ts>() && ...);
        }(static_cast<T*>(nullptr));
    }
    if constexpr (std::ranges::range<T>) {
        using value_type = std::ranges::range_value_t<T>;
        if constexpr (requires {
                          typename value_type::first_type;
                          typename value_type::second_type;
                      }) {
            return ToString<typename value_type::first_type> &&
                   IsSerializableToJson<typename value_type::second_type>();
        } else {
            return IsSerializableToJson<value_type>();
        }
    }
    return false;
}

template <typename T>
concept SerializableToJson = IsSerializableToJson<T>();
