#pragma once

#include "time_point.hpp"
#include "variant.hpp"

#include <chrono>

namespace silva {

  struct time_zone_t {
    // Either a fixed offset from UTC, or a time-zone from the IANA database.
    variant_t<time_delta_t, const std::chrono::time_zone*> zone;

    // "UTC"
    // "+01:00"
    // "+05:30"
    // "NYC"
    // "America/New_York"
    //
    // If a short-hand IATA code is mapped for a time-zone, this is printed, unless "prefer_iana" is
    // set. The same principle applies to time_delta_t offsets like "+01:00" (prefer_iana = false)
    // that have an IANA equivalent like "Etc/GMT-1" (prefer_iana = true).
    void to_string(string_t&, bool prefer_iana = false) const;
    static expected_t<time_zone_t> from_string(string_view_t);

    // time_delta_t offsets are ordered before IANA time-zones.
    friend std::strong_ordering operator<=>(const time_zone_t&, const time_zone_t&);
    friend bool operator==(const time_zone_t&, const time_zone_t&);
  };

  extern time_zone_t time_zone_utc;

  // https://en.wikivoyage.org/wiki/Metropolitan_area_airport_codes
  extern time_zone_t time_zone_nyc;
  extern time_zone_t time_zone_lon;
  extern time_zone_t time_zone_bjs;
  extern time_zone_t time_zone_ber;

  // Represents a time-point as written by a person in a local timezone, for example, as used to
  // schedule future meetings. Due to DST, a zoned-time-point can represent two or zero UTC
  // time-points. The UTC time-point corresponding to a zoned-time-point can change if the IANA
  // timezone database is updated.
  struct zoned_time_point_t {
    // nanos: like time_point_t::nanos, but counting local time in the given zone.
    time_repr_t repr;
    time_zone_t zone;

    zoned_time_point_t() = delete;

    enum conversion_mode_t {
      EARLIEST = 1,
      LATEST,
      ERROR,
    };
    expected_t<time_point_t> to_utc(conversion_mode_t = EARLIEST) const;

    // Note: Two UTC time-points can map to the same zoned-time-point.
    static expected_t<zoned_time_point_t> from_utc(time_point_t, time_zone_t);

    static expected_t<zoned_time_point_t> from_repr_and_zone(time_repr_t, time_zone_t);

    // "2025-07-03/23:55:08/123.456.789/LON"
    // "2025-07-03/23:55/LON"
    void to_string(string_t&, time_of_day_format_t = time_of_day_format_t::SHORT_MIN) const;
    static expected_t<zoned_time_point_t> from_string(string_view_t);

   private:
    explicit zoned_time_point_t(time_repr_t, time_zone_t);
  };

  struct zoned_date_t {
    date_t date;
    time_zone_t zone;

    // "2025-07-03/LON"
    // "2025-07-03/Europe/London"
    void to_string(string_t&) const;
    static expected_t<zoned_date_t> from_string(string_view_t);
  };

  struct zoned_time_of_day_t {
    time_of_day_t time_of_day;
    time_zone_t zone;

    // "23:55:08/123.456.789/LON"
    // "23:55/LON"
    // "23:55/Europe/London"
    void to_string(string_t&, time_of_day_format_t = time_of_day_format_t::SHORT_MIN) const;
    static expected_t<zoned_time_of_day_t> from_string(string_view_t);
  };

  struct time_parse_result_t {
    optional_t<date_civil_t> date_civil;
    optional_t<time_of_day_civil_t> time_of_day_civil;
    optional_t<time_zone_t> time_zone;

    expected_t<date_t> as_date() const;
    expected_t<time_of_day_t> as_time_of_day() const;
    expected_t<time_point_t> as_time_point() const;
    expected_t<time_zone_t> as_time_zone() const;
    expected_t<zoned_date_t> as_zoned_date() const;
    expected_t<zoned_time_of_day_t> as_zoned_time_of_day() const;
    expected_t<zoned_time_point_t> as_zoned_time_point() const;
  };

  void pretty_write_impl(const time_zone_t&, byte_sink_t*);
  void pretty_write_impl(const zoned_time_point_t&, byte_sink_t*);
  void pretty_write_impl(const zoned_date_t&, byte_sink_t*);
  void pretty_write_impl(const zoned_time_of_day_t&, byte_sink_t*);
}

// IMPLEMENTATION

template<>
struct fmt::formatter<silva::time_zone_t> {
  constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }
  template<typename FormatContext>
  auto format(const silva::time_zone_t& x, FormatContext& ctx) const
  {
    silva::string_t buf;
    x.to_string(buf);
    return fmt::format_to(ctx.out(), "{}", buf);
  }
};

template<>
struct fmt::formatter<silva::zoned_time_point_t> {
  constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }
  template<typename FormatContext>
  auto format(const silva::zoned_time_point_t& x, FormatContext& ctx) const
  {
    silva::string_t buf;
    x.to_string(buf, silva::time_of_day_format_t::ALWAYS_FULL);
    return fmt::format_to(ctx.out(), "{}", buf);
  }
};

template<>
struct fmt::formatter<silva::zoned_date_t> {
  constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }
  template<typename FormatContext>
  auto format(const silva::zoned_date_t& x, FormatContext& ctx) const
  {
    silva::string_t buf;
    x.to_string(buf);
    return fmt::format_to(ctx.out(), "{}", buf);
  }
};

template<>
struct fmt::formatter<silva::zoned_time_of_day_t> {
  constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }
  template<typename FormatContext>
  auto format(const silva::zoned_time_of_day_t& x, FormatContext& ctx) const
  {
    silva::string_t buf;
    x.to_string(buf, silva::time_of_day_format_t::ALWAYS_FULL);
    return fmt::format_to(ctx.out(), "{}", buf);
  }
};
