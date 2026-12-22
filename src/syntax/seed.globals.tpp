#include "canopy/time_zone.hpp"
#include "syntax.hpp"

#include <catch2/catch_all.hpp>

namespace silva::seed::test {
  TEST_CASE("scalar-literal", "[seed]")
  {
    syntax_farm_t sf;
    const auto se = standard_seed_interpreter(sf.ptr());

    const name_id_t ni_none              = {};
    const name_id_t ni_time              = sf.name_id_of(name_id_seed, "time");
    const name_id_t ni_zoned             = sf.name_id_of(ni_time, "zoned");
    const name_id_t ni_number            = sf.name_id_of(name_id_seed, "number");
    const name_id_t ni_scalar_literal    = sf.name_id_of(name_id_seed, "scalarLiteral");
    const name_id_t ni_date              = sf.name_id_of(name_id_seed, "date");
    const name_id_t ni_time_of_day       = sf.name_id_of(ni_time, "timeOfDay");
    const name_id_t ni_delta             = sf.name_id_of(ni_time, "delta");
    const name_id_t ni_point             = sf.name_id_of(ni_time, "point");
    const name_id_t ni_zoned_time_point  = sf.name_id_of(ni_zoned, "timePoint");
    const name_id_t ni_zoned_date        = sf.name_id_of(ni_zoned, "date");
    const name_id_t ni_zoned_time_of_day = sf.name_id_of(ni_zoned, "timeOfDay");

    const name_id_t ni_signed = sf.name_id_of(name_id_seed, "scalarLiteralSigned", "signed");

    SILVA_REQUIRE(se->add_seed_text("test.seed", R"'(
language TestSigned:
  @ = $no_node zone | scalarLiteralSigned
  zone = time.zone
  skip.@ = freeForm
)'"));
    const name_id_t ni_test = sf.name_id_of(name_id_seed, "TestSigned");
    const name_id_t ni_zone = sf.name_id_of(ni_test, "zone");

    const auto scalar_rule_name = [&](const string_view_t str) -> name_id_t {
      const auto pt = se->apply_text("test", string_t{str} + "\n", ni_test);
      if (!pt.has_value()) {
        return ni_none;
      }
      const parse_tree_span_t pts = (*pt)->span();
      if (pts.rule_name() != ni_scalar_literal) {
        return pts.rule_name();
      }
      const auto [pts_value] = SILVA_REQUIRE(pts.get_children<1>());
      return pts_value.rule_name();
    };

    array_t<tuple_t<string_view_t, name_id_t>> cases{
        {"2026-03-07", ni_date},
        {"2026-03-077", ni_none},
        {"2026-3-07", ni_none},
        {"23:56", ni_time_of_day},
        {"23:56:04", ni_time_of_day},
        {"23:56:04/123", ni_time_of_day},
        {"23:56:04/123.456", ni_time_of_day},
        {"23:56:04/123.456.789", ni_time_of_day},
        {"23:56:04.123", ni_time_of_day},
        {"23:56:04.123456", ni_time_of_day},
        {"23:56:04.123456789", ni_time_of_day},
        {"23:5", ni_none},
        {"23:56:04/12", ni_none},
        {"23:56:04.12", ni_none},
        {"23:56/123", ni_none},
        {"23:56:04/123.456789", ni_none},
        {"23:56:04.123.456", ni_none},
        {"23:56:04/123.456.789.123", ni_none},
        {"2026-03-07/23:56", ni_none},
        {"2026-03-07/23:56:04/123.456", ni_none},
        {"2026-03-07/23:56:04/123.456/Z", ni_point},
        {"2026-03-07/23:56:04/123.456/UTC", ni_zoned_time_point},
        {"2026-03-07/23:56:04/123.456/Etc/UTC", ni_zoned_time_point},
        {"2026-03-07/23:56/Z", ni_point},
        {"2026-03-07/23:56/+01:00", ni_point},
        {"2026-03-07/23:56/+01:30", ni_point},
        {"2025-05-04/13:03:44/123.456.789/Z", ni_point},
        {"2025-05-04/13:03:44/123/Z", ni_point},
        {"2025-05-04/12:03/-01:00", ni_point},
        {"2025-05-04T13:03:44.123456789Z", ni_point},
        {"2025-05-04 12:03:44.123456789-01:00", ni_point},
        {"2026-03-07/23:56:04.123", ni_none},
        {"2026-03-07/23:56Z", ni_none},
        {"2026-03-07T23:56", ni_none},
        {"2026-03-07 23:56:04.123456", ni_none},
        {"2026-03-07T23:56Z", ni_point},
        {"2026-03-07T23:56UTC", ni_none},
        {"2026-03-07T23:56:04.123456-07:00", ni_point},
        {"2026-03-07 23:56:04+01:00", ni_point},
        {"2026-03-07T23:56:04/123", ni_none},
        {"2026-03-07T23:56/Z", ni_none},
        {"2026-03-07T23:56+01:000", ni_none},
        {"2026-03-07/23:56/LON", ni_zoned_time_point},
        {"2026-03-07/23:56:04/123/LON", ni_zoned_time_point},
        {"2026-03-07/23:56:04/123.456.789/America/New_York", ni_zoned_time_point},
        {"2026-03-07/23:56/America/Argentina/Buenos_Aires", ni_zoned_time_point},
        {"2026-03-07/23:56:04.123/LON", ni_none},
        {"2026-03-07T23:56/LON", ni_none},
        {"2026-03-07/23:56/", ni_none},
        {"2026-03-07/LON", ni_zoned_date},
        {"2026-03-07/Europe/London", ni_zoned_date},
        {"2026-03-07/-05:00", ni_zoned_date},
        {"2026-03-07/+05:30", ni_zoned_date},
        {"2026-03-07/Z", ni_zoned_date},
        {"2026-03-07/UTC", ni_zoned_date},
        {"2026-03-07/", ni_none},
        {"23:56/LON", ni_zoned_time_of_day},
        {"23:56:04/123.456/Europe/London", ni_zoned_time_of_day},
        {"23:56/+01:00", ni_zoned_time_of_day},
        {"23:56/+05:30", ni_zoned_time_of_day},
        {"23:56:04.123/LON", ni_none},
        {"23:56/Z", ni_zoned_time_of_day},
        {"23:56/UTC", ni_zoned_time_of_day},
        {"23:56/", ni_none},
        {"3d_4h_5m_6s_7ms_8us_9ns", ni_delta},
        {"-3days_4hours_5minutes", ni_signed},
        {"+1.1agy_2agm", ni_signed},
        {"0s", ni_delta},
        {"3d_", ni_none},
        {"3", ni_number},
        {"3.s", ni_none},
        {"3.0s", ni_delta},
        {".5s", ni_none},
        {"3_000d", ni_delta},
        {"3_000d_1_0h", ni_delta},
        {"3_", ni_number},
        {"3_d", ni_delta},
        {"3d_x", ni_none},
        {"3d__4h", ni_none},
        {"3d_-4h", ni_none},
        {"1_000.5s", ni_delta},
        {"1._5s", ni_none},
        {"1.5_s", ni_delta},
        {"1e5s", ni_delta},
        {"1.5e-3s", ni_delta},
        {"0b11s", ni_delta},
        {"0o17m", ni_delta},
        {"infs", ni_none},
        {"3d4h", ni_none},
        {"3x", ni_none},
        {"3dayss", ni_none},
        {"2agyears_1agyear_2agy_2agmonths_1agmonth_2agm", ni_delta},
        {"2days_1day_2d_2hours_1hour_2h_2minutes_1minute_2m", ni_delta},
        {"2seconds_1second_2s_2millis_1milli_2ms", ni_delta},
        {"2micros_1micro_2us_2nanos_1nano_2ns", ni_delta},
        {"0xff", ni_number},
        {"0xd", ni_number},
        {"0b11", ni_number},
        {"1e5", ni_number},
        {"1e+5", ni_number},
        {"1.5", ni_number},
        {"-3", ni_signed},
        {"0xffs", ni_number},
        {"inf", ni_number},
        {"42", ni_number},
        {"-1_000", ni_signed},
        {"+0x_fF", ni_signed},
        {"0b1_01", ni_number},
        {"0o17", ni_number},
        {"1_.5", ni_number},
        {"1_0.2_5e-1_0", ni_number},
        {"-inf", ni_signed},
        {"nan", ni_number},
        {"", ni_none},
        {"-", ni_none},
        {"_1", ni_none},
        {"-_1", ni_none},
        {"0_x1", ni_none},
        {"+-1", ni_none},
        {"--1.5", ni_none},
        {".5", ni_none},
        {"5.", ni_none},
        {"1._5", ni_none},
        {"1e", ni_none},
        {"1e_5", ni_none},
        {"1E5", ni_none},
        {"1.5.2", ni_none},
        {"0B1", ni_none},
        {"infinity", ni_none},
        {"nan(1)", ni_none},
        {"1x", ni_none},
        {"UTC", ni_zone},
        {"Etc/UTC", ni_zone},
        {"Z", ni_zone},
        {"+01:00", ni_zone},
        {"-05:00", ni_zone},
        {"+05:30", ni_zone},
        {"NYC", ni_zone},
        {"NY", ni_none},
        {"NYCX", ni_none},
        {"nyc", ni_none},
        {"America/", ni_none},
        {"+1:00", ni_none},
        {"+01:00:00", ni_none},
    };
    for (const auto& [str, expected]: cases) {
      const name_id_t actual = scalar_rule_name(str);
      INFO(str);
      INFO(sf.name_id_str(actual, token_id_default_name_sep));
      CHECK(actual == expected);

      const bool is_date  = date_t::from_string(str).has_value();
      const bool is_td    = time_of_day_t::from_string(str).has_value();
      const bool is_point = time_point_t::from_string(str).has_value();
      const bool is_ztp   = zoned_time_point_t::from_string(str).has_value();
      const bool is_zd    = zoned_date_t::from_string(str).has_value();
      const bool is_ztd   = zoned_time_of_day_t::from_string(str).has_value();
      const bool is_delta = time_delta_t::from_string(str).has_value();
      const bool is_zone  = time_zone_t::from_string(str).has_value();
      const bool is_sign  = str.starts_with('+') || str.starts_with('-');
      if (is_date || is_td || is_point || is_ztp || is_zd || is_ztd || is_delta || is_zone) {
        const name_id_t from_string_expected = is_point ? ni_point
            : is_ztp                                    ? ni_zoned_time_point
            : is_ztd                                    ? ni_zoned_time_of_day
            : is_zd                                     ? ni_zoned_date
            : is_td                                     ? ni_time_of_day
            : is_date                                   ? ni_date
            : is_zone                                   ? ni_zone
            : is_sign                                   ? ni_signed
                                                        : ni_delta;
        // time_point_t also accepts IANA names with a fixed offset, e.g., "UTC".
        CHECK((actual == from_string_expected || (is_point && actual == ni_zoned_time_point)));
      }
      else {
        CHECK((actual == ni_none || actual == ni_number || actual == ni_signed));
      }
    }
  }
}
