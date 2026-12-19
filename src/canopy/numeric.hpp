#pragma once

#include "types.hpp"

#include <concepts>

namespace silva {
  // Returns the quotient "q" and the remainder "r" of the Euclidean division of "a" by "b".
  //
  // Euclidean division is defined by its remainder: "q" and "r" are the unique integers with
  //    a == q * b + r    and    0 <= r < abs(b).
  template<std::signed_integral I>
  constexpr tuple_t<I, I> euclid_division(const I a, const I b)
  {
    const I q = a / b;
    const I r = a % b;
    if (r >= 0) {
      return {q, r};
    }
    return b > 0 ? tuple_t<I, I>{I(q - 1), I(r + b)} : tuple_t<I, I>{I(q + 1), I(r - b)};
  }

  template<std::signed_integral I>
  constexpr I euclid_div(const I a, const I b)
  {
    return std::get<0>(euclid_division(a, b));
  }

  template<std::signed_integral I>
  constexpr I euclid_rem(const I a, const I b)
  {
    return std::get<1>(euclid_division(a, b));
  }
}
