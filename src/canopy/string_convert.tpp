#include "string_convert.hpp"

#include <catch2/catch_all.hpp>
#include <chrono>

namespace silva::test {
  TEST_CASE("string-conversion")
  {
    CHECK(string_escaped("Hello world") == R"(Hello world)");
    CHECK(string_escaped("abc\ndef\rghi\"jkl\\mno") == R"(abc\ndef\rghi\"jkl\\mno)");
    CHECK(string_escaped("abc\ndef\rghi\"jkl\\mno\\n") == R"(abc\ndef\rghi\"jkl\\mno\\n)");
    CHECK(SILVA_REQUIRE(string_unescaped(R"(abc\ndef\rghi\"jkl\\mno\\n)")) ==
          "abc\ndef\rghi\"jkl\\mno\\n");
    CHECK(SILVA_REQUIRE(string_unescaped(R"(\')")) == "'");
    CHECK(!string_unescaped(R"(abc\x)").has_value());
    CHECK(!string_unescaped(R"(abc\)").has_value());
  }

  TEST_CASE("enum-conversion")
  {
    enum class foo_t {
      ABC,
      XYZ,
    };
    const hash_map_t<string_t, foo_t>& hm = enum_hashmap_from_string<foo_t>();
    CHECK(string_to<foo_t>("ABC") == foo_t::ABC);
    CHECK(string_to<foo_t>("XYZ") == foo_t::XYZ);
  }

  TEST_CASE("number-conversion")
  {
    CHECK(string_to_number<int64_t>("42") == 42);
    CHECK(string_to_number<int64_t>("-1_000") == -1000);
    CHECK(string_to_number<int64_t>("+0x_fF") == 255);
    CHECK(string_to_number<int64_t>("-0b101") == -5);
    CHECK(string_to_number<int64_t>("0o17") == 15);
    CHECK(string_to_number<int8_t>("-128") == -128);
    CHECK(!string_to_number<int8_t>("128").has_value());
    CHECK(string_to_number<uint8_t>("255") == 255);
    CHECK(!string_to_number<uint8_t>("-1").has_value());
    CHECK(!string_to_number<int64_t>("1.5").has_value());
    CHECK(string_to_number<double>("1.5") == 1.5);
    CHECK(string_to_number<double>("-2.5e-1") == -0.25);
    CHECK(string_to_number<double>("1_000.0") == 1000.0);
    CHECK(string_to_number<double>("0x10") == 16.0);
    CHECK(string_to_number<double>("-inf") == -std::numeric_limits<double>::infinity());
    CHECK(std::isnan(*string_to_number<double>("nan")));
    CHECK(!string_to_number<double>("0x2.2").has_value());
  }

  TEST_CASE("scalar-literal-conversion")
  {
    using namespace std::chrono;

    CHECK(string_to_none("none") == none);
    CHECK(!string_to_none("None").has_value());

    CHECK(string_to_boolean("true") == true);
    CHECK(string_to_boolean("false") == false);
    CHECK(!string_to_boolean("True").has_value());

    CHECK(string_to_string(R"('abc')") == "abc");
    CHECK(string_to_string(R"("a\nb")") == "a\nb");
    CHECK(string_to_string("¶ abc\n    ¶xy¶z") == " abc\nxy¶z");
    CHECK(string_to_string("¶abc\n⎢     ¶def") == "abc\ndef");
    CHECK(string_to_string("¶abc\n  ⎢  ⎢  ¶⎢def") == "abc\n⎢def");
    CHECK(!string_to_string("¶abc\n⎢ def").has_value());
    CHECK(!string_to_string("abc").has_value());
    CHECK(!string_to_string("¶abc\nxyz").has_value());

    const auto date = [](const int y, const unsigned m, const unsigned d) {
      return date_t::from_days_since_epoch(
          sys_days{year_month_day{year{y}, month{m}, day{d}}}.time_since_epoch().count());
    };
    CHECK(string_to_date("2026-03-07") == date(2026, 3, 7));
    CHECK(string_to_date("2024-02-29") == date(2024, 2, 29));
    CHECK(string_to_date("1969-12-31")->days_since_epoch == -1);
    CHECK(fmt::format("{}", SILVA_REQUIRE(string_to_date("2026-03-07"))) == "2026-03-07");
    CHECK(!string_to_date("2026-02-29").has_value());
    CHECK(!string_to_date("2026-3-07").has_value());
    CHECK(!string_to_date("2026-03-077").has_value());

    const auto tod = [](const int h, const int m, const int s, const int64_t ns) {
      return SILVA_REQUIRE(time_of_day_t::from_nanos_since_midnight(
          duration_cast<nanoseconds>(hours{h} + minutes{m} + seconds{s}).count() + ns));
    };
    CHECK(string_to_time_of_day("23:56") == tod(23, 56, 0, 0));
    CHECK(string_to_time_of_day("23:56:04") == tod(23, 56, 4, 0));
    CHECK(string_to_time_of_day("23:56:04/123") == tod(23, 56, 4, 123'000'000));
    CHECK(string_to_time_of_day("23:56:04/123.456") == tod(23, 56, 4, 123'456'000));
    CHECK(string_to_time_of_day("23:56:04/123.456.789") == tod(23, 56, 4, 123'456'789));
    CHECK(string_to_time_of_day("23:56:00.123") == tod(23, 56, 0, 123'000'000));
    CHECK(string_to_time_of_day("23:56:00.123456") == tod(23, 56, 0, 123'456'000));
    CHECK(string_to_time_of_day("23:56:00.123456789") == tod(23, 56, 0, 123'456'789));
    CHECK(!string_to_time_of_day("24:00").has_value());
    CHECK(!string_to_time_of_day("22:60").has_value());
    CHECK(!string_to_time_of_day("23:56:04.12").has_value());
    CHECK(!string_to_time_of_day("23:56:04/12").has_value());
    CHECK(!string_to_time_of_day("23:56:04/123.456.789.123").has_value());
    CHECK(!string_to_time_of_day("23:56:04/123.456789").has_value());

    const auto time_point = [](const string_view_t str) {
      return SILVA_REQUIRE(time_point_t::from_string(str));
    };
    CHECK(string_to_time_point("2026-03-07/23:56:04/123.456/Z") ==
          time_point("2026-03-07/23:56:04/123.456.000/Z"));
    CHECK(string_to_time_point("2026-03-07/23:56:04/Z") ==
          time_point("2026-03-07/23:56:04/000.000.000/Z"));
    CHECK(string_to_time_point("2026-03-07/23:56:04/+01:30") ==
          time_point("2026-03-07/22:26:04/000.000.000/Z"));
    CHECK(string_to_time_point("1979-05-27T07:32:00Z") ==
          time_point("1979-05-27/07:32:00/000.000.000/Z"));
    CHECK(string_to_time_point("1979-05-27T00:32:00.999999-07:00") ==
          time_point("1979-05-27/07:32:00/999.999.000/Z"));
    CHECK(!string_to_time_point("2026-03-07/23:56").has_value());
    CHECK(string_to_time_point("2026-03-07/23:56/UTC") == time_point("2026-03-07/23:56/Z"));
    CHECK(!string_to_time_point("1979-05-27T07:32:00").has_value());
    CHECK(!string_to_time_point("1979-05-27T07:32:00/Z").has_value());
    CHECK(!string_to_time_point("2026-03-07/23:56:04/America/New_York").has_value());

    CHECK(SILVA_REQUIRE(string_to_time_zone("NYC")) == time_zone_nyc);
    CHECK(string_to_zoned_time_point("2026-03-07/23:56/NYC").has_value());
    CHECK(string_to_zoned_date("2026-03-07/NYC").has_value());
    CHECK(string_to_zoned_time_of_day("23:56/NYC").has_value());

    CHECK(string_to<none_t>("none") == none);
    CHECK(string_to<string_t>("'abc'") == "abc");
    CHECK(string_to<date_t>("2026-03-07") == date(2026, 3, 7));
    CHECK(string_to<time_of_day_t>("23:56") == tod(23, 56, 0, 0));
    CHECK(string_to<time_delta_t>("-1.5h") == time_delta_t::from_nanos(-5'400'000'000'000));
    CHECK(!string_to<time_delta_t>("1.5x").has_value());
    CHECK(string_to<time_point_t>("1979-05-27T07:32:00Z") ==
          time_point("1979-05-27/07:32:00/000.000.000/Z"));
    CHECK(SILVA_REQUIRE(string_to<time_zone_t>("NYC")) == time_zone_nyc);
    CHECK(fmt::format("{}", SILVA_REQUIRE(string_to<zoned_time_point_t>("2026-03-07/23:56/NYC"))) ==
          "2026-03-07/23:56:00/000.000.000/NYC");
    CHECK(fmt::format("{}", SILVA_REQUIRE(string_to<zoned_date_t>("2026-03-07/NYC"))) ==
          "2026-03-07/NYC");
    CHECK(!string_to<zoned_date_t>("2026-03-07").has_value());
    CHECK(fmt::format("{}", SILVA_REQUIRE(string_to<zoned_time_of_day_t>("23:56/NYC"))) ==
          "23:56:00/000.000.000/NYC");
  }
}
