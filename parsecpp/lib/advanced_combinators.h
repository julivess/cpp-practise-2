#pragma once

#include "types.h"
#include "integral_constant.h"

#include <variant>
#include <tuple>

namespace ps {
template <CParser... ParsersT>
struct PChoice {
private:
    template <typename... Ts>
    struct UniqueVariant;

    template <typename T, typename... Ts>
    struct UniqueVariant<T, Ts...> {
        using TypeT =
            std::conditional_t<(std::is_same_v<T, Ts> || ...), typename UniqueVariant<Ts...>::TypeT,
                               std::variant<T, typename UniqueVariant<Ts...>::TypeT> >;
    };

    template <typename T>
    struct UniqueVariant<T> {
        using TypeT = std::variant<T>;
    };

    template <typename... Ts>
    using UniqueVariantT = typename UniqueVariant<Ts...>::TypeT;

    template <CParser P>
    struct ParserTraits {
        using TypeT = std::remove_reference_t<
            decltype(std::declval<typename decltype(P{}(std::declval<Input>()))::value_type>()
                         .val)>;
    };

    template <CParser P>
    using ParserResultT = typename ParserTraits<P>::TypeT;

    using ResultVariantType = UniqueVariantT<ParserResultT<ParsersT>...>;

    template <CParser First, CParser... Rest>
    static constexpr ParseResult<ResultVariantType> Result(Input in) noexcept {
        auto result = First{}(in);

        if (result.has_value()) {
            return Output<ResultVariantType>{ResultVariantType{std::move(result.value().val)},
                                             std::move(result.value().tail)};
        }

        if constexpr (sizeof...(Rest) > 0) {
            return Result<Rest...>(in);
        } else {
            return std::unexpected(result.error());
        }
    }

public:
    static_assert(sizeof...(ParsersT) > 0);

    PChoice() = default;
    static_assert(sizeof...(ParsersT) > 0);

    explicit constexpr PChoice(ParsersT...) {
    }

    static constexpr ParseResult<ResultVariantType> operator()(Input in) noexcept {
        auto result = Result<ParsersT...>(in);
        if (!result.has_value()) {
            return std::unexpected(ParseError{result.error().error_message, in});
        }
        return result;
    }
};

template <CParser... ParsersT>
struct PSeq {
private:
    template <CParser First, CParser... Parsers>
    static constexpr auto Type() noexcept {
        using T = decltype(First{}("")->val);
        if constexpr (!std::is_same_v<T, Unit>) {
            if constexpr (sizeof...(Parsers) != 0) {
                return std::tuple_cat(std::tuple<T>{}, Type<Parsers...>());
            } else {
                return std::tuple<T>{};
            }
        } else {
            if constexpr (sizeof...(Parsers) != 0) {
                return Type<Parsers...>();
            } else {
                return std::tuple<>{};
            }
        }
    }

    using TypeTuple = decltype(Type<ParsersT...>());

    template <size_t Ind, CParser First, CParser... Parsers>
    static constexpr ParseResult<TypeTuple> Result(Input in, TypeTuple&& type_tuple) noexcept {
        using FirstType = decltype(First{}("")->val);
        auto result = First{}(in);
        auto new_tuple = std::move(type_tuple);
        if (!result.has_value()) {
            return std::unexpected(result.error());
        }
        if constexpr (sizeof...(Parsers) != 0) {
            if constexpr (!std::is_same_v<FirstType, Unit>) {
                std::get<Ind>(new_tuple) = std::move(result.value().val);
                return Result<Ind + 1, Parsers...>(result.value().tail, std::move(new_tuple));
            } else {
                return Result<Ind, Parsers...>(result.value().tail, std::move(new_tuple));
            }
        } else {
            if constexpr (!std::is_same_v<FirstType, Unit>) {
                std::get<Ind>(new_tuple) = std::move(result.value().val);
            }
            return Output<TypeTuple>{std::move(new_tuple), result.value().tail};
        }
    }

public:
    static_assert(sizeof...(ParsersT) > 0);
    PSeq() = default;

    explicit constexpr PSeq(ParsersT...) {
    }
    static constexpr ParseResult<TypeTuple> operator()(Input in) noexcept {
        return Result<0, ParsersT...>(in, TypeTuple{});
    }
};
}  // namespace ps
