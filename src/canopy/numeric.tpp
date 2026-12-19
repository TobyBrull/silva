#include "numeric.hpp"

#include <catch2/catch_all.hpp>

#include <limits>

namespace silva::test {
  TEST_CASE("euclidean-division")
  {
    CHECK(euclid_div(7, 2) == 3);
    CHECK(euclid_div(-7, 2) == -4);
    CHECK(euclid_div(7, -2) == -3);
    CHECK(euclid_div(-7, -2) == 4);

    for (int64_t a = -20; a <= 20; ++a) {
      for (const int64_t b: {-7, -2, -1, 1, 2, 7}) {
        INFO(a << " / " << b);
        const auto [q, r] = euclid_division(a, b);
        CHECK(0 <= r);
        CHECK(r < (b < 0 ? -b : b));
        CHECK(q * b + r == a);
        CHECK(euclid_div(a, b) == q);
        CHECK(euclid_rem(a, b) == r);
      }
    }

    constexpr int64_t min = std::numeric_limits<int64_t>::min();
    CHECK(euclid_div(min, int64_t{10}) == min / 10 - 1);
    CHECK(euclid_rem(min, int64_t{10}) == 2);

    STATIC_CHECK(euclid_division(int8_t{-128}, int8_t{127}) == tuple_t<int8_t, int8_t>{-2, 126});
  }
}
