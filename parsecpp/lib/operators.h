#pragma once

#include "advanced_combinators.h"

namespace ps {
namespace operators {

template <typename T1, typename T2>
struct CombinePChoice;

template <CParser... P1, CParser P2>
struct CombinePChoice<PChoice<P1...>, P2> {
    using Type = PChoice<P1..., P2>;
};

template <CParser P1, CParser P2>
struct CombinePChoice<P1, P2> {
    using Type = PChoice<P1, P2>;
};

template <typename T1, typename T2>
using CombinePChoiceT = typename CombinePChoice<T1, T2>::Type;

template <CParser P1, CParser P2>
constexpr auto operator|(P1, P2) {
    return CombinePChoiceT<P1, P2>{};
}

template <typename T1, typename T2>
struct CombineSeqs;

template <CParser... P1, CParser P2>
struct CombineSeqs<PSeq<P1...>, P2> {
    using Type = PSeq<P1..., P2>;
};

template <CParser P1, CParser P2>
struct CombineSeqs<P1, P2> {
    using Type = PSeq<P1, P2>;
};

template <typename T1, typename T2>
using CombineSeqsT = typename CombineSeqs<T1, T2>::Type;

template <CParser P1, CParser P2>
constexpr auto operator+(P1, P2) {
    return CombineSeqsT<P1, P2>{};
}

}  // namespace operators
}  // namespace ps
