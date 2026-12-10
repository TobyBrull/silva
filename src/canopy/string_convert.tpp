#include "string_convert.hpp"

#include <catch2/catch_all.hpp>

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
    CHECK(convert_to<foo_t>("ABC") == foo_t::ABC);
    CHECK(convert_to<foo_t>("XYZ") == foo_t::XYZ);
  }

  TEST_CASE("number-conversion")
  {
    CHECK(convert_to_number<int64_t>("42") == 42);
    CHECK(convert_to_number<int64_t>("-1_000") == -1000);
    CHECK(convert_to_number<int64_t>("+0x_fF") == 255);
    CHECK(convert_to_number<int64_t>("-0b101") == -5);
    CHECK(convert_to_number<int64_t>("0o17") == 15);
    CHECK(convert_to_number<int8_t>("-128") == -128);
    CHECK(!convert_to_number<int8_t>("128").has_value());
    CHECK(convert_to_number<uint8_t>("255") == 255);
    CHECK(!convert_to_number<uint8_t>("-1").has_value());
    CHECK(!convert_to_number<int64_t>("1.5").has_value());
    CHECK(convert_to_number<double>("1.5") == 1.5);
    CHECK(convert_to_number<double>("-2.5e-1") == -0.25);
    CHECK(convert_to_number<double>("1_000.0") == 1000.0);
    CHECK(convert_to_number<double>("0x10") == 16.0);
    CHECK(convert_to_number<double>("-inf") == -std::numeric_limits<double>::infinity());
    CHECK(std::isnan(*convert_to_number<double>("nan")));
  }
}
