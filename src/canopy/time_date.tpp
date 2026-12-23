#include "time_date.hpp"

#include <catch2/catch_all.hpp>

namespace silva::test {
  TEST_CASE("date")
  {
    const auto dt = SILVA_REQUIRE(date_t::from_string("2025-05-04"));
    CHECK(pretty_string(dt) == "2025-05-04");
    CHECK(dt.days_since_epoch.val == 20212);
    CHECK(date_t::from_days_since_epoch(date_repr_t{0}) ==
          SILVA_REQUIRE(date_t::from_string("1970-01-01")));
    CHECK(pretty_string(date_t::from_days_since_epoch(date_repr_t{-1})) == "1969-12-31");
    CHECK(SILVA_REQUIRE(date_t::from_string("2024-02-29")).days_since_epoch.val == 19782);
    CHECK(!date_t::from_string("2025-02-29").has_value());
    CHECK(!date_t::from_string("2025-5-4").has_value());
    CHECK(!date_t::from_string("2025-05-04x").has_value());

    const date_civil_t civil{.year = {2025}, .month = {5}, .day = {4}};
    CHECK(dt.to_civil() == civil);
    CHECK(civil.is_valid());
    CHECK(!date_civil_t{}.is_valid());
    CHECK(date_civil_t{{2000}, {2}, {29}}.is_valid());
    CHECK(date_civil_t{{2024}, {2}, {29}}.is_valid());
    CHECK(!date_civil_t{{1900}, {2}, {29}}.is_valid());
    CHECK(!date_civil_t{{2025}, {4}, {31}}.is_valid());
    CHECK(!date_civil_t{{2025}, {13}, {1}}.is_valid());
    CHECK(!date_civil_t{{2025}, {1}, {-1}}.is_valid());
    CHECK(date_civil_t{{-32767}, {1}, {1}}.is_valid());
    CHECK(date_civil_t{{32768}, {1}, {1}}.is_valid());
    CHECK(fmt::format("{}", civil) == "2025-05-04");
    CHECK(pretty_string(civil) == "2025-05-04");
    CHECK(SILVA_REQUIRE(date_civil_t::from_string("2025-05-04")) == civil);
    CHECK(!date_civil_t::from_string("2025-5-4").has_value());
    CHECK(SILVA_REQUIRE(date_t::from_civil(civil)) == dt);
    CHECK(pretty_string(SILVA_REQUIRE(date_t::from_civil({{-32767}, {1}, {1}}))) == "-32767-01-01");
    CHECK(pretty_string(SILVA_REQUIRE(date_t::from_civil({{32767}, {12}, {31}}))) == "32767-12-31");
    CHECK(pretty_string(SILVA_REQUIRE(date_t::from_civil({{-32768}, {12}, {31}}))) ==
          "-32768-12-31");
    CHECK(pretty_string(SILVA_REQUIRE(date_t::from_civil({{32768}, {1}, {1}}))) == "32768-01-01");
    CHECK(!date_t::from_civil({{std::numeric_limits<date_repr_t::wrapped_t>::min()}, {1}, {1}})
               .has_value());
    CHECK(!date_t::from_civil({{std::numeric_limits<date_repr_t::wrapped_t>::max()}, {12}, {31}})
               .has_value());
    CHECK(pretty_string(SILVA_REQUIRE(date_t::from_civil({{2025}, {1}, {-1}}))) == "2024-12-30");
    CHECK(pretty_string(SILVA_REQUIRE(date_t::from_civil({{2025}, {2}, {30}}))) == "2025-03-02");
    CHECK(SILVA_REQUIRE_ERROR(date_t::from_string("2025-02-30")).contains("2025-02-30"));
    CHECK(!date_civil_t::from_string("2025-02-30").has_value());

    CHECK(SILVA_REQUIRE(date_t::from_string("0000-01-01")).days_since_epoch.val == -719528);
    CHECK(SILVA_REQUIRE(date_t::from_string("9999-12-31")).days_since_epoch.val == 2932896);
    CHECK(SILVA_REQUIRE(date_t::from_string("2000-02-29")).days_since_epoch.val == 11016);
    CHECK(pretty_string(date_t::from_days_since_epoch(date_repr_t{11017})) == "2000-03-01");
    for (const string_view_t str: {
             "1900-02-29",
             "2025-00-01",
             "2025-13-01",
             "2025-99-99",
             "2025-01-00",
             "2025-01-32",
             "2025-04-31",
         }) {
      INFO(str);
      CHECK(!date_t::from_string(str).has_value());
    }
  }
}
