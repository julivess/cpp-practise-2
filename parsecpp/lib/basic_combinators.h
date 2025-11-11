#pragma once

#include "types.h"
#include "integral_constant.h"

#include <deque>
#include <optional>
#include <functional>
#include <expected>
#include <string>
#include <string_view>
#include <tuple>
#include <variant>

namespace ps {
template <CParser Parser>
struct PSkip {
    PSkip() = default;

    explicit constexpr PSkip(Parser) {
    }
    static constexpr ParseResult<Unit> operator()(Input in) noexcept {
        auto k_result = Parser{}(in);
        if (!k_result.has_value()) {
            return std::unexpected(ParseError{"Input error", in});
        }
        return Output<Unit>{Unit{}, k_result->tail};
    }
};

template <CParser Parser, size_t Min, size_t Max>
struct PMany {
    static_assert(Min <= Max);

    PMany() = default;

    constexpr PMany(Parser, SSizet<Min>, SSizet<Max>) {
    }

    static constexpr auto operator()(Input in) noexcept {
        using T = decltype(Parser{}(in)->val);
        std::deque<T> results;
        Input current = in;
        for (size_t i = 0; i < Max; ++i) {
            auto result = Parser{}(current);
            if (!result.has_value()) {
                if (i < Min) {
                    return ParseResult<std::deque<T>>{
                        std::unexpected(ParseError{"Not enough elements", current})};
                }
                break;
            }
            results.push_back(result->val);
            current = result->tail;

            if (current.empty()) {
                break;
            }
        }
        return ParseResult<std::deque<T>>{Output<std::deque<T>>{results, current}};
    }
};

template <CParser Parser>
struct PMaybe {

    PMaybe() = default;

    explicit constexpr PMaybe(Parser) {
    }

    static constexpr auto operator()(Input in) noexcept {
        auto sample_result = Parser{}(in);
        using T = decltype(sample_result->val);
        if (sample_result.has_value()) {
            return ParseResult<std::optional<T>>{Output<std::optional<T>>{
                std::optional<T>{std::move(sample_result->val)}, sample_result->tail}};
        }
        return ParseResult<std::optional<T>>{Output<std::optional<T>>{std::nullopt, in}};
    }
};

template <typename Applier, CParser ParserT>
struct PApply {
    PApply() = default;

    constexpr PApply(Applier, ParserT) {};

    static constexpr auto operator()(Input in) noexcept {
        auto result = ParserT{}(in);
        auto applied_result = Applier{}(result->val);
        using T = typename std::remove_reference<decltype(applied_result.value())>::type;
        if (!applied_result) {
            return ParseResult<T>{
                std::unexpected(ParseError{applied_result.error(), result->tail})};
        }
        return ParseResult<T>{Output<T>{std::move(applied_result.value()), result->tail}};
    }
};

}  // namespace ps
