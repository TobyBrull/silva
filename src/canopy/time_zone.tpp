#include "time_zone.hpp"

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
  }

  TEST_CASE("time-zone")
  {
    for (const auto& [input, output]: {
             std::pair{"Z", "Z"},
             std::pair{"+00:00", "Z"},
             std::pair{"+01:00", "+01:00"},
             std::pair{"-05:00", "-05:00"},
             std::pair{"+05:30", "+05:30"},
             std::pair{"-00:30", "-00:30"},
             std::pair{"+23:59", "+23:59"},
             std::pair{"UTC", "Z"},
             std::pair{"Etc/UTC", "Z"},
             std::pair{"Etc/GMT-1", "+01:00"},
             std::pair{"NYC", "NYC"},
             std::pair{"America/New_York", "NYC"},
             std::pair{"Asia/Tokyo", "Asia/Tokyo"},
             std::pair{"Antarctica/Vostok", "Antarctica/Vostok"},
         }) {
      INFO(input);
      const auto x = SILVA_REQUIRE(time_zone_t::from_string(input));
      CHECK(to_str(x) == output);
      CHECK(SILVA_REQUIRE(time_zone_t::from_string(output)) == x);
    }
    CHECK(to_str(time_zone_t{}) == "Z");
    for (const auto& [input, output]: {
             std::pair{"Z", "Etc/UTC"},
             std::pair{"+01:00", "Etc/GMT-1"},
             std::pair{"-05:00", "Etc/GMT+5"},
             std::pair{"-12:00", "Etc/GMT+12"},
             std::pair{"+15:00", "+15:00"},
             std::pair{"+05:30", "+05:30"},
             std::pair{"NYC", "America/New_York"},
             std::pair{"Asia/Tokyo", "Asia/Tokyo"},
             std::pair{"Antarctica/Vostok", "Antarctica/Vostok"},
         }) {
      INFO(input);
      const auto x = SILVA_REQUIRE(time_zone_t::from_string(input));
      string_t iana;
      x.to_string(iana, true);
      CHECK(iana == output);
      CHECK(SILVA_REQUIRE(time_zone_t::from_string(iana)) == x);
    }
    for (const string_view_t str: {"", "nyc", "Nowhere/Land", "+1:00", "+05:60", "+24:00"}) {
      INFO(str);
      CHECK(!time_zone_t::from_string(str).has_value());
    }
  }

  TEST_CASE("time-zone-compare")
  {
    const auto zone = [](const string_view_t str) {
      return SILVA_REQUIRE(time_zone_t::from_string(str));
    };
    CHECK(time_zone_t{} == time_zone_utc);

    const time_zone_t ordered[] = {
        zone("-05:00"),
        time_zone_utc,
        zone("+05:30"),
        time_zone_nyc,
        time_zone_bjs,
        time_zone_ber,
        time_zone_lon,
    };
    for (index_t i = 0; i < std::ssize(ordered); ++i) {
      for (index_t j = 0; j < std::ssize(ordered); ++j) {
        INFO(i << " " << j);
        CHECK((ordered[i] <=> ordered[j]) == (i <=> j));
        CHECK((ordered[i] == ordered[j]) == (i == j));
      }
    }
  }

  TEST_CASE("time-zone-constants")
  {
    CHECK(pretty_string(time_zone_utc) == "Z");
    CHECK(pretty_string(time_zone_nyc) == "NYC");
    CHECK(pretty_string(time_zone_lon) == "LON");
    CHECK(pretty_string(time_zone_bjs) == "BJS");
    CHECK(pretty_string(time_zone_ber) == "BER");
    CHECK(fmt::format("{}", time_zone_ber) == "BER");
  }

  TEST_CASE("zoned-time-point")
  {
    using enum zoned_time_point_t::conversion_mode_t;
    const auto utc = [](const string_view_t str) {
      return SILVA_REQUIRE(time_point_t::from_string(str));
    };
    const auto zoned = [](const string_view_t str) {
      return SILVA_REQUIRE(zoned_time_point_t::from_string(str));
    };

    const auto tp  = utc("2025-07-03/13:30:00/123.456.789/Z");
    const auto nyc = SILVA_REQUIRE(zoned_time_point_t::from_utc(tp, time_zone_nyc));
    CHECK(to_str(nyc) == "2025-07-03/09:30:00/123.456.789/NYC");
    CHECK(fmt::format("{}", nyc) == to_str(nyc));
    CHECK(pretty_string(nyc) == to_str(nyc));
    CHECK(SILVA_REQUIRE(nyc.to_utc()) == tp);
    const auto [dt, td] = time_point_naive_decompose(nyc.repr);
    CHECK(fmt::format("{} {}", dt, td) == "2025-07-03 09:30:00/123.456.789");
    CHECK(SILVA_REQUIRE(time_point_naive_compose(dt, td)) == nyc.repr);
    const auto in_utc = SILVA_REQUIRE(zoned_time_point_t::from_utc(tp, time_zone_utc));
    CHECK(to_str(in_utc) == "2025-07-03/13:30:00/123.456.789/Z");
    const auto half_hour = SILVA_REQUIRE(time_zone_t::from_string("-09:30"));
    CHECK(to_str(SILVA_REQUIRE(zoned_time_point_t::from_utc(tp, half_hour))) ==
          "2025-07-03/04:00:00/123.456.789/-09:30");
    const time_zone_t sub_second{.zone = time_delta_t::from_nanos(time_repr_t{1})};
    const auto in_sub_second = SILVA_REQUIRE(zoned_time_point_t::from_utc(tp, sub_second));
    CHECK(in_sub_second.repr.val == tp.nanos_since_epoch.val + 1);
    CHECK(SILVA_REQUIRE(in_sub_second.to_utc()) == tp);

    for (const string_view_t str: {
             "2025-07-03/09:30:00/123.456.789/NYC",
             "2025-07-03/09:30:00/123.456.789/America/New_York",
             "2025-07-03/15:30:00/123.456.789/BER",
             "2025-07-03/21:30:00/123.456.789/BJS",
             "2025-07-03/14:30:00/123.456.789/LON",
             "2025-07-03/13:30:00/123.456.789/Z",
             "2025-07-03/14:30:00/123.456.789/+01:00",
             "2025-07-03/19:00:00/123.456.789/+05:30",
             "2025-07-03/04:00:00/123.456.789/-09:30",
             "2025-07-03/19:00:00/123.456.789/Asia/Kolkata",
             "2025-07-03T13:30:00.123456789Z",
             "2025-07-03 14:30:00.123456789+01:00",
         }) {
      INFO(str);
      const auto x = zoned(str);
      CHECK(SILVA_REQUIRE(x.to_utc()) == tp);
      const auto y = zoned(to_str(x));
      CHECK(y.repr == x.repr);
      CHECK(y.zone == x.zone);
    }

    const auto tokyo = zoned("2025-01-01/12:00/Asia/Tokyo");
    CHECK(to_str(tokyo) == "2025-01-01/12:00/Asia/Tokyo");
    CHECK(to_str(tokyo, time_of_day_format_t::ALWAYS_FULL) ==
          "2025-01-01/12:00:00/000.000.000/Asia/Tokyo");
    CHECK(fmt::format("{}", tokyo) == to_str(tokyo, time_of_day_format_t::ALWAYS_FULL));
    CHECK(to_str(zoned("2025-01-01/23:59:30/NYC"), time_of_day_format_t::FLOOR_MIN) ==
          "2025-01-01/23:59/NYC");
    CHECK(pretty_string(tokyo) == to_str(tokyo, time_of_day_format_t::ALWAYS_FULL));

    const auto ambiguous = zoned("2025-11-02/01:30/NYC");
    CHECK(SILVA_REQUIRE(ambiguous.to_utc(EARLIEST)) == utc("2025-11-02/05:30/Z"));
    CHECK(SILVA_REQUIRE(ambiguous.to_utc(LATEST)) == utc("2025-11-02/06:30/Z"));
    CHECK(!ambiguous.to_utc(ERROR).has_value());
    CHECK(SILVA_REQUIRE(zoned("2025-11-02/01:30/-04:00").to_utc(ERROR)) ==
          utc("2025-11-02/05:30/Z"));
    CHECK(SILVA_REQUIRE(zoned("2025-11-02/01:30/-05:00").to_utc(ERROR)) ==
          utc("2025-11-02/06:30/Z"));

    const auto nonexistent = zoned("2025-03-09/02:30/NYC");
    CHECK(SILVA_REQUIRE(nonexistent.to_utc(EARLIEST)) == utc("2025-03-09/07:00/Z"));
    CHECK(SILVA_REQUIRE(nonexistent.to_utc(LATEST)) == utc("2025-03-09/07:00/Z"));
    CHECK(!nonexistent.to_utc(ERROR).has_value());

    for (const string_view_t str: {
             "",
             "/",
             "2025-07-03",
             "2025-07-03/",
             "2025-07-03/LON",
             "2025-07-03/09:30",
             "2025-07-03/09:30/",
             "2025-07-03/09:30:01/250",
             "09:30/NYC",
             "2025-07-03T09:30/NYC",
             "2025-07-03/09:30:01.250/NYC",
             "2025-07-03/09:30/Nowhere/Land",
             "2025-07-03/09:30/+24:00",
             "2025-02-30/09:30/LON",
         }) {
      INFO(str);
      CHECK(!zoned_time_point_t::from_string(str).has_value());
    }

    using limits_t    = std::numeric_limits<time_repr_t::wrapped_t>;
    const auto tp_min = time_point_t::from_nanos_since_epoch(time_repr_t{limits_t::min()});
    const auto tp_max = time_point_t::from_nanos_since_epoch(time_repr_t{limits_t::max()});
    CHECK(!zoned_time_point_t::from_utc(tp_min, time_zone_nyc).has_value());
    CHECK(!zoned_time_point_t::from_utc(tp_max, time_zone_bjs).has_value());
    CHECK(!SILVA_REQUIRE(
               zoned_time_point_t::from_repr_and_zone(time_repr_t{limits_t::max()}, time_zone_nyc))
               .to_utc()
               .has_value());
  }

  TEST_CASE("zoned-date")
  {
    for (const auto& [input, output]: {
             std::pair{"2025-07-03/LON", "2025-07-03/LON"},
             std::pair{"2025-07-03/Europe/London", "2025-07-03/LON"},
             std::pair{"2025-07-03/Asia/Tokyo", "2025-07-03/Asia/Tokyo"},
             std::pair{"2025-07-03/Z", "2025-07-03/Z"},
             std::pair{"2025-07-03/-05:00", "2025-07-03/-05:00"},
             std::pair{"2025-07-03/+05:30", "2025-07-03/+05:30"},
         }) {
      INFO(input);
      const auto x = SILVA_REQUIRE(zoned_date_t::from_string(input));
      CHECK(fmt::format("{}", x.date) == "2025-07-03");
      CHECK(to_str(x) == output);
      CHECK(fmt::format("{}", x) == output);
      CHECK(pretty_string(x) == output);
      CHECK(to_str(SILVA_REQUIRE(zoned_date_t::from_string(output))) == output);
    }
    const auto x = SILVA_REQUIRE(zoned_date_t::from_string("2025-07-03/LON"));
    CHECK(to_str(x, true) == "2025-07-03/Europe/London");
    for (const string_view_t str: {
             "",
             "LON",
             "/LON",
             "2025-07-03",
             "2025-07-03/",
             "2025-07-03/Nowhere",
             "2025-02-30/LON",
             "2025-07-03/09:30/LON",
         }) {
      INFO(str);
      CHECK(!zoned_date_t::from_string(str).has_value());
    }
  }

  TEST_CASE("zoned-time-of-day")
  {
    for (const auto& [input, output]: {
             std::pair{"23:55:08/123.456.789/LON", "23:55:08/123.456.789/LON"},
             std::pair{"23:55/LON", "23:55:00/000.000.000/LON"},
             std::pair{"23:55/Europe/London", "23:55:00/000.000.000/LON"},
             std::pair{"23:55:08/250/+01:00", "23:55:08/250.000.000/+01:00"},
             std::pair{"23:55:08/250/+05:30", "23:55:08/250.000.000/+05:30"},
         }) {
      INFO(input);
      const auto x = SILVA_REQUIRE(zoned_time_of_day_t::from_string(input));
      CHECK(to_str(x, time_of_day_format_t::ALWAYS_FULL) == output);
      CHECK(fmt::format("{}", x) == output);
      CHECK(pretty_string(x) == output);
      CHECK(to_str(SILVA_REQUIRE(zoned_time_of_day_t::from_string(output))) == to_str(x));
    }
    const auto x = SILVA_REQUIRE(zoned_time_of_day_t::from_string("23:55/LON"));
    CHECK(to_str(x) == "23:55/LON");
    CHECK(to_str(x, time_of_day_format_t::FLOOR_SEC) == "23:55:00/LON");
    CHECK(to_str(x, time_of_day_format_t::SHORT_MIN, true) == "23:55/Europe/London");
    for (const string_view_t str: {
             "",
             "LON",
             "/LON",
             "23:55",
             "23:55/",
             "23:55:08/250",
             "23:55:08.250/LON",
             "2025-07-03/LON",
             "2025-07-03/23:55/LON",
         }) {
      INFO(str);
      CHECK(!zoned_time_of_day_t::from_string(str).has_value());
    }
  }

  TEST_CASE("time-parse-result-from-string")
  {
    struct test_case_t {
      string_view_t input;
      time_parse_result_t expected;
    };
    const date_civil_t dt{.year = {2025}, .month = {7}, .day = {3}};
    const time_of_day_civil_t td_min{.hr = {9}, .min = {30}};
    const time_of_day_civil_t td_ms{.hr = {9}, .min = {30}, .sec = {1}, .ms = {250}};
    const time_of_day_civil_t td_ns{.hr  = {9},
                                    .min = {30},
                                    .sec = {1},
                                    .ms  = {123},
                                    .us  = {456},
                                    .ns  = {789}};
    const auto none = std::nullopt;
    const auto east = SILVA_REQUIRE(time_zone_t::from_string("+05:30"));
    const auto west = SILVA_REQUIRE(time_zone_t::from_string("-05:00"));
    for (const auto& [input, expected]: {
             test_case_t{"2025-07-03", {dt, none, none}},
             test_case_t{"09:30", {none, td_min, none}},
             test_case_t{"09:30:01/250", {none, td_ms, none}},
             test_case_t{"09:30:01.250", {none, td_ms, none}},
             test_case_t{"09:30:01/123.456.789", {none, td_ns, none}},
             test_case_t{"Z", {none, none, time_zone_utc}},
             test_case_t{"UTC", {none, none, time_zone_utc}},
             test_case_t{"2025-07-03/UTC", {dt, none, time_zone_utc}},
             test_case_t{"09:30/UTC", {none, td_min, time_zone_utc}},
             test_case_t{"2025-07-03/09:30/UTC", {dt, td_min, time_zone_utc}},
             test_case_t{"NYC", {none, none, time_zone_nyc}},
             test_case_t{"America/New_York", {none, none, time_zone_nyc}},
             test_case_t{"-05:00", {none, none, west}},
             test_case_t{"2025-07-03/LON", {dt, none, time_zone_lon}},
             test_case_t{"2025-07-03/Europe/London", {dt, none, time_zone_lon}},
             test_case_t{"2025-07-03/-05:00", {dt, none, west}},
             test_case_t{"09:30/LON", {none, td_min, time_zone_lon}},
             test_case_t{"09:30:01/250/+05:30", {none, td_ms, east}},
             test_case_t{"2025-07-03/09:30", {dt, td_min, none}},
             test_case_t{"2025-07-03T09:30:01.250", {dt, td_ms, none}},
             test_case_t{"2025-07-03/09:30/NYC", {dt, td_min, time_zone_nyc}},
             test_case_t{"2025-07-03/09:30:01/123.456.789/America/New_York",
                         {dt, td_ns, time_zone_nyc}},
             test_case_t{"2025-07-03/09:30:01/250/-05:00", {dt, td_ms, west}},
             test_case_t{"2025-07-03T09:30Z", {dt, td_min, time_zone_utc}},
             test_case_t{"2025-07-03T09:30:01.123456789Z", {dt, td_ns, time_zone_utc}},
             test_case_t{"2025-07-03 09:30:01.250-05:00", {dt, td_ms, west}},
             test_case_t{"2025-07-03T09:30+05:30", {dt, td_min, east}},
         }) {
      INFO(input);
      const auto x = SILVA_REQUIRE(time_parse_result_t::from_string(input));
      CHECK((x.date_civil == expected.date_civil));
      CHECK((x.time_of_day_civil == expected.time_of_day_civil));
      CHECK((x.time_zone == expected.time_zone));
    }
    for (const string_view_t str: {
             "",
             "/",
             "/LON",
             "Nowhere",
             "2025",
             "2025-07",
             "2025-07-03/",
             "2025-07-03T",
             "2025-07-031",
             "2025-02-30",
             "2025-02-30/LON",
             "2025-07-03TLON",
             "2025-07-03/2025-07-03",
             "24:00",
             "09:30/",
             "09:30Z",
             "09:30:01.250/LON",
             "2025-07-03/09:30/",
             "2025-07-03/09:30Z",
             "2025-07-03/09:30:01.250",
             "2025-07-03/09:30:01.250/NYC",
             "2025-07-03/09:30/Nowhere",
             "2025-07-03/09:30/+24:00",
             "2025-07-03T09:30/NYC",
             "2025-07-03T09:30:01/250",
             "2025-07-03T09:30:01/250Z",
             "2025-07-03T09:30Zulu",
             "2025-07-03T09:30UTC",
             "2025-07-03T09:30+5:30",
             "LON/2025-07-03",
             "09:30/2025-07-03",
         }) {
      INFO(str);
      CHECK(!time_parse_result_t::from_string(str).has_value());
    }
  }

  TEST_CASE("time-parse-result")
  {
    const date_civil_t dt{.year = {2025}, .month = {7}, .day = {3}};
    const date_civil_t bad_dt{.year = {2025}, .month = {2}, .day = {30}};
    const time_of_day_civil_t td{.hr = {9}, .min = {30}};
    const time_of_day_civil_t bad_td{.hr = {9}, .min = {75}};
    const auto none = std::nullopt;
    using result_t  = time_parse_result_t;

    CHECK(SILVA_REQUIRE(result_t(dt, none, none).as_date()).to_civil() == dt);
    CHECK(!result_t(bad_dt, none, none).as_date().has_value());
    CHECK(!result_t(dt, td, none).as_date().has_value());

    CHECK(SILVA_REQUIRE(result_t(none, td, none).as_time_of_day()).to_civil() == td);
    CHECK(!result_t(none, td, time_zone_nyc).as_time_of_day().has_value());
    CHECK(SILVA_REQUIRE_ERROR(result_t(none, bad_td, none).as_time_of_day())
              .contains("invalid time-of-day"));

    const result_t full{dt, td, time_zone_nyc};
    const auto west = SILVA_REQUIRE(time_zone_t::from_string("-04:00"));
    CHECK(SILVA_REQUIRE(result_t(dt, td, west).as_time_point()) ==
          SILVA_REQUIRE(time_point_t::from_string("2025-07-03/13:30/Z")));
    CHECK(SILVA_REQUIRE_ERROR(full.as_time_point()).contains("fixed offset"));
    CHECK(!result_t(dt, td, none).as_time_point().has_value());
    CHECK(!result_t(dt, bad_td, time_zone_utc).as_time_point().has_value());

    CHECK(SILVA_REQUIRE(result_t(none, none, time_zone_ber).as_time_zone()) == time_zone_ber);
    CHECK(!result_t(dt, none, time_zone_ber).as_time_zone().has_value());

    const auto zoned_date = SILVA_REQUIRE(result_t(dt, none, time_zone_lon).as_zoned_date());
    CHECK(zoned_date.date.to_civil() == dt);
    CHECK(zoned_date.zone == time_zone_lon);
    CHECK(!result_t(bad_dt, none, time_zone_lon).as_zoned_date().has_value());

    const auto zoned_td = SILVA_REQUIRE(result_t(none, td, time_zone_nyc).as_zoned_time_of_day());
    CHECK(zoned_td.time_of_day.to_civil() == td);
    CHECK(zoned_td.zone == time_zone_nyc);
    CHECK(!result_t(none, bad_td, time_zone_nyc).as_zoned_time_of_day().has_value());

    CHECK(to_str(SILVA_REQUIRE(full.as_zoned_time_point())) == "2025-07-03/09:30/NYC");
    CHECK(to_str(SILVA_REQUIRE(full.as_zoned_time_point()),
                 time_of_day_format_t::SHORT_MIN,
                 true) == "2025-07-03/09:30/America/New_York");
    CHECK(!result_t(bad_dt, td, time_zone_nyc).as_zoned_time_point().has_value());
    CHECK(!result_t(dt, bad_td, time_zone_nyc).as_zoned_time_point().has_value());
  }
}
