#pragma once

#include "types.h"
#include "string_constant.h"

#include <expected>

namespace ps {
struct PEof {
    static constexpr ParseResult<Unit> operator()(Input in) noexcept {
        if (in.empty()) {
            return Output<Unit>{Unit{}, in};
        } else {
            return std::unexpected<ParseError>{ParseError{"Error input", in}};
        }
    }
};

struct PAnyChar {
    static constexpr ParseResult<char> operator()(Input in) noexcept {
        if (in.empty()) {
            return std::unexpected<ParseError>{ParseError{"Error input", in}};
        } else {
            return Output<char>{in[0], in.substr(1)};
        }
    }
};

template <char c>
struct PChar {
    static constexpr ParseResult<char> operator()(Input in) noexcept {
        if (in.empty()) {
            return std::unexpected<ParseError>{ParseError{"Error input", in}};
        } else if (in[0] == c) {
            return Output<char>{in[0], in.substr(1)};
        } else {
            return std::unexpected<ParseError>{ParseError{"Error input", in}};
        }
    }
};

template <char... chars>
struct PString {
    PString() = default;
    explicit constexpr PString(SString<chars...>) {
    }

    static constexpr ParseResult<std::string_view> operator()(Input in) noexcept {
        constexpr auto kExpected = SString<chars...>::kValue;
        constexpr size_t kExpectedSize = sizeof...(chars);

        if (in.size() < kExpectedSize) {
            return std::unexpected(ParseError{"Not enough characters", in});
        }

        for (size_t i = 0; i < kExpectedSize; ++i) {
            if (in[i] != kExpected[i]) {
                return std::unexpected(
                    ParseError{std::string("Strings do not match at position ") + std::to_string(i),
                               in.substr(i)});
            }
        }
        return Output<std::string_view>{in.substr(0, kExpectedSize), in.substr(kExpectedSize)};
    }
};

template <char... chars>
struct PSomeChar {
    static_assert(sizeof...(chars) > 0);
    static constexpr ParseResult<char> operator()(Input in) noexcept {
        if (in.empty()) {
            return std::unexpected(ParseError{"EOF", in});
        }

        char c = in[0];
        constexpr std::array<char, sizeof...(chars)> kAllowedChars = {chars...};

        for (const auto k_allowed_char : kAllowedChars) {
            if (c == k_allowed_char) {
                return Output<char>{c, in.substr(1)};
            }
        }
        return std::unexpected(ParseError{"Input error", in});
    }
};

}  // namespace ps
