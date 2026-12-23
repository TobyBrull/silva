#include "time_point.hpp"

#include <catch2/catch_all.hpp>

namespace silva::test {
  namespace {
    template<typename T, typename... Args>
    string_t to_str(const T& x, Args&&... args)
    {
      string_t retval;
      x.to_string(retval, std::forward<Args>(args)...);
      return retval;
    }
    string_t to_str_iso(const time_point_t& x,
                        const char sep                    = 'T',
                        const time_delta_t offset         = {},
                        const time_of_day_format_t format = time_of_day_format_t::SHORT_MIN)
    {
      string_t retval;
      x.to_string_iso(retval, sep, offset, format);
      return retval;
    }
  }

  TEST_CASE("time-of-day-format")
  {
    using enum time_of_day_format_t;
    const auto td = [](const string_view_t str) {
      return SILVA_REQUIRE(time_of_day_t::from_string(str));
    };
    const auto iso = [](const time_of_day_t x, const time_of_day_format_t format) {
      string_t retval;
      x.to_string_iso(retval, format);
      return retval;
    };

    const auto zero = td("09:30");
    CHECK(to_str(zero) == "09:30");
    CHECK(to_str(zero, ALWAYS_FULL) == "09:30:00/000.000.000");
    CHECK(to_str(zero, SHORT_MIN) == "09:30");
    CHECK(to_str(zero, SHORT_SEC) == "09:30:00");
    CHECK(to_str(zero, SHORT_MILLI) == "09:30:00/000");
    CHECK(to_str(zero, SHORT_MICRO) == "09:30:00/000.000");
    CHECK(iso(zero, SHORT_MICRO) == "09:30:00.000000");

    const auto full = td("09:30:44/123.456.789");
    for (const auto format: {
             ALWAYS_FULL,
             SHORT_MIN,
             SHORT_SEC,
             SHORT_MILLI,
             SHORT_MICRO,
         }) {
      CHECK(to_str(full, format) == "09:30:44/123.456.789");
    }
    CHECK(to_str(full, FLOOR_MIN) == "09:30");
    CHECK(to_str(full, FLOOR_SEC) == "09:30:44");
    CHECK(to_str(full, FLOOR_MILLI) == "09:30:44/123");
    CHECK(to_str(full, FLOOR_MICRO) == "09:30:44/123.456");
    CHECK(iso(full, FLOOR_MICRO) == "09:30:44.123456");
    CHECK(to_str(full.to_civil(), FLOOR_MIN) == "09:30");
    CHECK(to_str(zero, FLOOR_MILLI) == "09:30:00/000");
    CHECK(to_str(td("23:59:59/999.999.999"), FLOOR_MICRO) == "23:59:59/999.999");

    const auto tp = SILVA_REQUIRE(time_point_t::from_string("2025-12-31/23:59:59/999.999.999/Z"));
    CHECK(to_str(tp, time_delta_t{}, FLOOR_MIN) == "2025-12-31/23:59/Z");
    CHECK(to_str_iso(tp, 'T', {}, FLOOR_SEC) == "2025-12-31T23:59:59Z");
    const auto before_epoch = time_point_t::from_nanos_since_epoch(time_repr_t{-1});
    CHECK(to_str(before_epoch, time_delta_t{}, FLOOR_MILLI) == "1969-12-31/23:59:59/999/Z");
  }

  TEST_CASE("time-of-day-civil")
  {
    const time_of_day_civil_t civil{.hr  = {9},
                                    .min = {30},
                                    .sec = {44},
                                    .ms  = {123},
                                    .us  = {456},
                                    .ns  = {789}};
    CHECK(civil.is_valid());
    CHECK(time_of_day_civil_t{}.is_valid());
    CHECK(time_of_day_civil_t{{23}, {59}, {59}, {999}, {999}, {999}}.is_valid());
    CHECK(!time_of_day_civil_t{.hr = {24}}.is_valid());
    CHECK(!time_of_day_civil_t{.hr = {-1}}.is_valid());
    CHECK(!time_of_day_civil_t{.min = {60}}.is_valid());
    CHECK(!time_of_day_civil_t{.min = {-1}}.is_valid());
    CHECK(!time_of_day_civil_t{.sec = {60}}.is_valid());
    CHECK(!time_of_day_civil_t{.sec = {-1}}.is_valid());
    CHECK(!time_of_day_civil_t{.ms = {1'000}}.is_valid());
    CHECK(!time_of_day_civil_t{.ms = {-1}}.is_valid());
    CHECK(!time_of_day_civil_t{.us = {1'000}}.is_valid());
    CHECK(!time_of_day_civil_t{.us = {-1}}.is_valid());
    CHECK(!time_of_day_civil_t{.ns = {1'000}}.is_valid());
    CHECK(!time_of_day_civil_t{.ns = {-1}}.is_valid());
    CHECK(to_str(civil, time_of_day_format_t::SHORT_MIN) == "09:30:44/123.456.789");
    CHECK(SILVA_REQUIRE(time_of_day_civil_t::from_string("09:30:44.123456789")) == civil);
    CHECK(!time_of_day_civil_t::from_string("24:00").has_value());
    CHECK(SILVA_REQUIRE_ERROR(time_of_day_civil_t::from_string("09:60")).contains("09:60"));
    CHECK(fmt::format("{}", civil) == "09:30:44/123.456.789");
    CHECK(pretty_string(civil) == "09:30:44/123.456.789");
  }

  TEST_CASE("time-of-day")
  {
    const auto td = SILVA_REQUIRE(time_of_day_t::from_string("09:30:44/123.456.789"));
    const time_of_day_civil_t civil{.hr  = {9},
                                    .min = {30},
                                    .sec = {44},
                                    .ms  = {123},
                                    .us  = {456},
                                    .ns  = {789}};
    CHECK(SILVA_REQUIRE(time_of_day_t::from_civil(civil)) == td);
    CHECK(SILVA_REQUIRE(time_of_day_t::from_civil({{23}, {59}, {59}, {999}, {999}, {999}}))
              .nanos_since_midnight.val == 86'399'999'999'999);
    CHECK(to_str(SILVA_REQUIRE(time_of_day_t::from_civil({.hr = {9}, .min = {75}}))) == "10:15");
    CHECK(to_str(SILVA_REQUIRE(time_of_day_t::from_civil({.hr = {9}, .min = {-1}}))) == "08:59");
    CHECK(to_str(SILVA_REQUIRE(time_of_day_t::from_civil({.sec = {60}}))) == "00:01");
    CHECK(to_str(SILVA_REQUIRE(time_of_day_t::from_civil({.ms = {1'000}}))) == "00:00:01");
    CHECK(to_str(SILVA_REQUIRE(time_of_day_t::from_civil({.us = {1'000}}))) == "00:00:00/001");
    CHECK(to_str(SILVA_REQUIRE(time_of_day_t::from_civil({.ns = {1'000}}))) == "00:00:00/000.001");
    CHECK(!time_of_day_t::from_civil({.hr = {24}}).has_value());
    CHECK(!time_of_day_t::from_civil({.hr = {-1}}).has_value());
    CHECK(!time_of_day_t::from_nanos_since_midnight(time_repr_t{-1}).has_value());
    CHECK(td.to_civil() == civil);

    CHECK(to_str(td, time_of_day_format_t::ALWAYS_FULL) == "09:30:44/123.456.789");
    CHECK(SILVA_REQUIRE(time_of_day_t::from_string("09:30:44.123456789")) == td);
    string_t iso;
    td.to_string_iso(iso, time_of_day_format_t::SHORT_MIN);
    CHECK(iso == "09:30:44.123456789");

    const auto td2 = SILVA_REQUIRE(time_of_day_t::from_string("09:30"));
    CHECK(to_str(td2, time_of_day_format_t::SHORT_MIN) == "09:30");
    CHECK(to_str(td2, time_of_day_format_t::ALWAYS_FULL) == "09:30:00/000.000.000");
    const auto td3 = SILVA_REQUIRE(time_of_day_t::from_string("09:30:00.120"));
    CHECK(to_str(td3, time_of_day_format_t::SHORT_MIN) == "09:30:00/120");
    CHECK(!time_of_day_t::from_string("09:30:44/123.4").has_value());
    CHECK(!time_of_day_t::from_string("24:00").has_value());
    CHECK(!time_of_day_t::from_string("09:60").has_value());
    CHECK(!time_of_day_t::from_string("09:30:60").has_value());
    for (const string_view_t str: {
             "",
             "0",
             "09",
             "09:",
             "09:3",
             "9:30",
             "09:30:",
             "09:30:4",
             "09:30:44/",
             "09:30:44.",
             "09:30:44/123.",
             "09:30:44/123.45",
             "09:30:44/123.456.",
             "09:30:44.1234",
             "09:30:44.123.456",
             "09:30:44/123456",
             "09:30:44.1234567890",
             "09:30/123",
             "09:30:44:55",
             "09:30Z",
             "-9:30",
         }) {
      INFO(str);
      CHECK(!time_of_day_t::from_string(str).has_value());
    }
  }

  TEST_CASE("duration")
  {
    CHECK(to_str(time_delta_t{}) == "0s");
    CHECK(to_str(time_delta_t{}, false) == "0seconds");
    const auto d = time_delta_t::from_nanos(
        time_repr_t{(((3 * 24 + 4) * 60 + 5) * 60 + 6) * 1'000'000'000LL + 7'008'009});
    CHECK(to_str(d) == "3d_4h_5m_6s_7ms_8us_9ns");
    CHECK(to_str(time_delta_t::from_nanos(time_repr_t{-d.nanos.val}), false) ==
          "-3days_4hours_5minutes_6seconds_7millis_8micros_9nanos");
    CHECK(SILVA_REQUIRE(time_delta_t::from_string("3d_4h_5m_6s_7ms_8us_9ns")) == d);
    CHECK(SILVA_REQUIRE(time_delta_t::from_string(
              "-3days_4hours_5minutes_6seconds_7millis_8micros_9nanos")) ==
          time_delta_t::from_nanos(time_repr_t{-d.nanos.val}));
    CHECK(SILVA_REQUIRE(time_delta_t::from_string("1agy")) ==
          SILVA_REQUIRE(time_delta_t::from_string("365.2425d")));
    CHECK(SILVA_REQUIRE(time_delta_t::from_string("1agm")) ==
          SILVA_REQUIRE(time_delta_t::from_string("30.436875d")));
    CHECK(SILVA_REQUIRE(time_delta_t::from_string("1.5s")) ==
          time_delta_t::from_nanos(time_repr_t{1'500'000'000}));
    CHECK(SILVA_REQUIRE(time_delta_t::from_string("1.1agy_2agm_3d")).nanos.val > 0);
    const auto nanos = [](const string_view_t str) {
      return SILVA_REQUIRE(time_delta_t::from_string(str)).nanos.val;
    };
    const auto normalized = [](const string_view_t str) {
      return to_str(SILVA_REQUIRE(time_delta_t::from_string(str)));
    };
    CHECK(normalized("1agy") == "1agy");
    CHECK(normalized("12agm") == "1agy");
    CHECK(normalized("-1agy_2agm_3d") == "-1agy_2agm_3d");
    CHECK(normalized("30d") == "30d");
    CHECK(normalized("31d") == "1agm_13h_30m_54s");
    CHECK(normalized("400d") == "1agy_1agm_4d_7h_41m_42s");
    CHECK(to_str(SILVA_REQUIRE(time_delta_t::from_string("1agy_2agm")), false) ==
          "1agyear_2agmonths");
    const auto d_ones =
        SILVA_REQUIRE(time_delta_t::from_string("1agy_1agm_1d_1h_1m_1s_1ms_1us_1ns"));
    CHECK(to_str(d_ones, false) ==
          "1agyear_1agmonth_1day_1hour_1minute_1second_1milli_1micro_1nano");
    CHECK(nanos(to_str(d_ones, false)) == d_ones.nanos.val);
    for (const time_repr_t x: {
             time_repr_t{std::numeric_limits<time_repr_t::wrapped_t>::min()},
             time_repr_t{std::numeric_limits<time_repr_t::wrapped_t>::max()},
         }) {
      CHECK(nanos(to_str(time_delta_t::from_nanos(x))) == x.val);
      CHECK(nanos(to_str(time_delta_t::from_nanos(x), false)) == x.val);
    }
    CHECK(nanos("3_000d") == 3'000 * 86'400'000'000'000);
    CHECK(nanos("3_000d_1_0h") == 3'000 * 86'400'000'000'000 + 36'000'000'000'000);
    CHECK(nanos("1.5e3s") == 1'500'000'000'000);
    CHECK(nanos("0b11s") == 3'000'000'000);
    CHECK(nanos("0.1s") == 100'000'000);
    CHECK(nanos("1.000000001s") == 1'000'000'001);
    CHECK(nanos("1.0000000001s") == 1'000'000'000);
    CHECK(nanos("0.4ns") == 0);
    CHECK(nanos("0.5ns") == 1);
    CHECK(nanos("-0.5ns") == -1);
    CHECK(nanos("9223372036854775807ns") == std::numeric_limits<time_repr_t::wrapped_t>::max());
    CHECK(nanos("-9223372036854775808ns") == std::numeric_limits<time_repr_t::wrapped_t>::min());
    CHECK(!time_delta_t::from_string("9223372036854775808ns").has_value());
    CHECK(!time_delta_t::from_string("1e30d").has_value());
    CHECK(!time_delta_t::from_string("3d_x").has_value());
    CHECK(!time_delta_t::from_string("3d_-4h").has_value());
    CHECK(!time_delta_t::from_string("infs").has_value());
    CHECK(!time_delta_t::from_string("").has_value());
    CHECK(!time_delta_t::from_string("3").has_value());
    CHECK(!time_delta_t::from_string("3x").has_value());
    CHECK(!time_delta_t::from_string("3d__4h").has_value());
    CHECK(!time_delta_t::from_string("300agy").has_value());
  }

  TEST_CASE("time-point-naive")
  {
    const auto dt       = SILVA_REQUIRE(date_t::from_string("2025-05-04"));
    const auto td       = SILVA_REQUIRE(time_of_day_t::from_string("09:30:44/123.456.789"));
    const auto composed = SILVA_REQUIRE(time_point_naive_compose(dt, td));
    CHECK(to_str(time_point_t::from_nanos_since_epoch(composed)) ==
          "2025-05-04/09:30:44/123.456.789/Z");
    const auto [dt2, td2] = time_point_naive_decompose(composed);
    CHECK(dt2 == dt);
    CHECK(td2 == td);

    const string_view_t silva_str = "2025-05-04/13:03:44/123.456.789";
    const string_view_t iso_str   = "2025-05-04T13:03:44.123456789";
    const time_repr_t nanos       = SILVA_REQUIRE(time_point_naive_from_string(silva_str));
    CHECK(nanos.val == 1746363824123456789);
    CHECK(SILVA_REQUIRE(time_point_naive_from_string(iso_str)) == nanos);
    string_t out;
    time_point_naive_to_string(out, nanos, time_of_day_format_t::SHORT_MIN);
    CHECK(out == silva_str);
    out.clear();
    time_point_naive_to_string_iso(out, nanos, 'T', time_of_day_format_t::SHORT_MIN);
    CHECK(out == iso_str);

    const time_repr_t whole_minute =
        SILVA_REQUIRE(time_point_naive_from_string("2025-05-04/13:03"));
    out.clear();
    time_point_naive_to_string(out, whole_minute, time_of_day_format_t::SHORT_MIN);
    CHECK(out == "2025-05-04/13:03");
    out.clear();
    time_point_naive_to_string(out, whole_minute, time_of_day_format_t::ALWAYS_FULL);
    CHECK(out == "2025-05-04/13:03:00/000.000.000");
    out.clear();
    time_point_naive_to_string_iso(out, whole_minute, 'T', time_of_day_format_t::SHORT_MIN);
    CHECK(out == "2025-05-04T13:03");
    out.clear();
    time_point_naive_to_string_iso(out, whole_minute, 'T', time_of_day_format_t::ALWAYS_FULL);
    CHECK(out == "2025-05-04T13:03:00.000000000");

    CHECK(!time_point_naive_from_string("2025-05-04T13:03:44Z").has_value());
    CHECK(!time_point_naive_from_string("2025-05-04").has_value());
    CHECK(!time_point_naive_from_string("13:03").has_value());
    CHECK(!time_point_naive_from_string("2025-05-04/24:00").has_value());
    CHECK(!time_point_naive_from_string("2025-05-04/13:60").has_value());
  }

  TEST_CASE("time-point")
  {
    const auto tp = time_point_t::from_nanos_since_epoch(time_repr_t{1746363824123456789});
    CHECK(to_str(tp) == "2025-05-04/13:03:44/123.456.789/Z");
    const auto offset = SILVA_REQUIRE(time_delta_t::from_string("-1h"));
    CHECK(to_str(tp, offset) == "2025-05-04/12:03:44/123.456.789/-01:00");
    const auto offset_east = SILVA_REQUIRE(time_delta_t::from_string("1h_30m"));
    CHECK(to_str(tp, offset_east) == "2025-05-04/14:33:44/123.456.789/+01:30");
    CHECK(to_str_iso(tp) == "2025-05-04T13:03:44.123456789Z");
    CHECK(to_str_iso(tp, ' ', offset) == "2025-05-04 12:03:44.123456789-01:00");
    CHECK(fmt::format("{}", tp) == "2025-05-04/13:03:44/123.456.789/Z");

    for (const string_view_t str: {
             "2025-05-04/13:03:44/123.456.789/Z",
             "2025-05-04/12:03:44/123.456.789/-01:00",
             "2025-05-04/14:33:44/123.456.789/+01:30",
             "2025-05-04T13:03:44.123456789Z",
             "2025-05-04 12:03:44.123456789-01:00",
         }) {
      CHECK(SILVA_REQUIRE(time_point_t::from_string(str)) == tp);
    }
    CHECK(to_str(SILVA_REQUIRE(time_point_t::from_string("2025-05-04/13:03/Z"))) ==
          "2025-05-04/13:03/Z");
    CHECK(to_str(SILVA_REQUIRE(time_point_t::from_string("2025-05-04T13:03:44.500Z"))) ==
          "2025-05-04/13:03:44/500/Z");
    CHECK(!time_point_t::from_string("2025-05-04T13:03:44.5Z").has_value());
    const auto tp_short = SILVA_REQUIRE(time_point_t::from_string("2025-05-04/13:03/Z"));
    CHECK(to_str(tp_short) == "2025-05-04/13:03/Z");
    CHECK(to_str(tp_short, time_delta_t{}, time_of_day_format_t::ALWAYS_FULL) ==
          "2025-05-04/13:03:00/000.000.000/Z");
    CHECK(to_str(tp_short, offset) == "2025-05-04/12:03/-01:00");
    CHECK(to_str_iso(tp_short) == "2025-05-04T13:03Z");
    CHECK(to_str_iso(tp_short, 'T', {}, time_of_day_format_t::ALWAYS_FULL) ==
          "2025-05-04T13:03:00.000000000Z");
    CHECK(fmt::format("{}", tp_short) == "2025-05-04/13:03:00/000.000.000/Z");
    CHECK(pretty_string(tp_short) == "2025-05-04/13:03:00/000.000.000/Z");
    CHECK(!time_point_t::from_string("2025-05-04/13:03:44/123.456.789/").has_value());
    CHECK(!time_point_t::from_string("2025-05-04T13:03:44.123456789").has_value());
    CHECK(SILVA_REQUIRE_ERROR(time_point_t::from_string("2025-05-04/13:03/NYC"))
              .contains("2025-05-04/13:03/NYC"));
    CHECK(!time_point_t::from_string("2025-05-04/13:03").has_value());
    CHECK(SILVA_REQUIRE(time_point_t::from_string("2025-05-04/13:03/UTC")) == tp_short);
    CHECK(SILVA_REQUIRE(time_point_t::from_string("2025-05-04/13:03/Etc/UTC")) == tp_short);
    CHECK(SILVA_REQUIRE(time_point_t::from_string("2025-05-04/14:03/Etc/GMT-1")) == tp_short);
    CHECK(!time_point_t::from_string("2025-05-04T13:03UTC").has_value());
    CHECK(SILVA_REQUIRE(
              time_point_t::from_string_naive_as_utc("2025-05-04/13:03:44/123.456.789")) == tp);
    CHECK(SILVA_REQUIRE(time_point_t::from_string_naive_as_utc("2025-05-04T13:03")) == tp_short);
    CHECK(!time_point_t::from_string_naive_as_utc("2025-05-04/13:03/Z").has_value());
    CHECK(!time_point_t::from_string_naive_as_utc("2025-05-04/13:03/-01:00").has_value());
    CHECK(!time_point_t::from_string_naive_as_utc("2025-05-04").has_value());
    CHECK(!time_point_t::from_string("2025-05-04").has_value());
    CHECK(!time_point_t::from_string("2025-05-04/Z").has_value());
    CHECK(!time_point_t::from_string("13:03").has_value());
    CHECK(!time_point_t::from_string("Z").has_value());
    CHECK(!time_point_t::from_string("2025-02-30/13:03:44/Z").has_value());
    CHECK(!time_point_t::from_string("2025-05-04/24:00/Z").has_value());
    CHECK(!time_point_t::from_string("2025-05-04T13:60:00Z").has_value());
    CHECK(time_point_t::from_string("2025-05-04T13:03:44+23:59").has_value());
    CHECK(!time_point_t::from_string("2025-05-04T13:03:44+24:00").has_value());
    CHECK(!time_point_t::from_string("2025-05-04/13:03:44/-99:00").has_value());

    const auto tp0 = time_point_t::from_nanos_since_epoch(time_repr_t{-1});
    CHECK(to_str(tp0) == "1969-12-31/23:59:59/999.999.999/Z");
    const auto tp_min = time_point_t::from_nanos_since_epoch(
        time_repr_t{std::numeric_limits<time_repr_t::wrapped_t>::min()});
    CHECK(to_str(tp_min) == "1677-09-21/00:12:43/145.224.192/Z");
    CHECK(!time_point_t::from_string("2262-04-11/23:47:00/-01:00").has_value());
  }

  TEST_CASE("time-point-arithmetic")
  {
    const auto tp1 = SILVA_REQUIRE(time_point_t::from_string("2025-05-04/13:32:29/123.456.789/Z"));
    const auto tp2 = SILVA_REQUIRE(time_point_t::from_string("2026-06-05/14:33:30/124.457.790/Z"));
    const auto d12 = SILVA_REQUIRE(time_delta_t::from_string("397d_1h_1m_1s_1ms_1us_1ns"));
    CHECK(tp2 - tp1 == d12);
    CHECK(tp1 + d12 == tp2);
    CHECK(tp2 - d12 == tp1);
    CHECK(d12 - d12 + d12 == d12);
  }
}
