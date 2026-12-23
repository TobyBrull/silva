#pragma once

#include "time_point.hpp"
#include "variant.hpp"

#include <chrono>

namespace silva {

  struct time_zone_t {
    // Either a fixed offset from UTC, or a time-zone from the IANA database (never nullptr).
    variant_t<time_delta_t, const std::chrono::time_zone*> zone;

    // The default constructor creates the UTC timezone.

    // | !prefer_iana        | prefer_iana         |
    // |---------------------|---------------------|
    // | `Z`                 | `Etc/UTC`           |
    // | `+01:00`            | `Etc/GMT-1`         | # inverted sign
    // | `-05:00`            | `Etc/GMT+5`         |
    // | `+05:30`            | `+05:30`            | # no IANA equivalent
    // | `NYC`               | `America/New_York`  |
    // | `Antarctica/Vostok` | `Antarctica/Vostok` | # no IATA code
    //
    void to_string(string_t&, bool prefer_iana = false) const;
    static expected_t<time_zone_t> from_string(string_view_t);

    // time_delta_t offsets are ordered before IANA time-zones.
    friend std::strong_ordering operator<=>(const time_zone_t&, const time_zone_t&);
    friend bool operator==(const time_zone_t&, const time_zone_t&);
  };

  inline constexpr time_zone_t time_zone_utc{.zone = time_delta_t{}};

  // https://en.wikivoyage.org/wiki/Metropolitan_area_airport_codes
  // TODO: complete list
  extern const time_zone_t time_zone_nyc;
  extern const time_zone_t time_zone_lon;
  extern const time_zone_t time_zone_bjs;
  extern const time_zone_t time_zone_ber;

  // Represents a time-point as written by a person in a local timezone, for example, as used to
  // schedule future meetings. Due to DST, a zoned-time-point can represent two or zero UTC
  // time-points. The UTC time-point corresponding to a zoned-time-point can change if the IANA
  // timezone database is updated.
  struct zoned_time_point_t {
    // nanos: like time_point_t::nanos_since_epoch, but counting local time in the given zone.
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

    // silva: "2025-07-03/23:55:08/123.456.789/LON"
    //        "2025-07-03/23:55/LON"
    // iso:   "2025-07-03T23:55:08.123456789Z" (only from_string)
    void to_string(string_t&,
                   time_of_day_format_t = time_of_day_format_t::SHORT_MIN,
                   bool prefer_iana     = false) const;
    static expected_t<zoned_time_point_t> from_string(string_view_t);

   private:
    explicit zoned_time_point_t(time_repr_t, time_zone_t);
  };

  struct zoned_date_t {
    date_t date;
    time_zone_t zone;

    // "2025-07-03/LON"
    // "2025-07-03/Europe/London"
    void to_string(string_t&, bool prefer_iana = false) const;
    static expected_t<zoned_date_t> from_string(string_view_t);
  };

  struct zoned_time_of_day_t {
    time_of_day_t time_of_day;
    time_zone_t zone;

    // "23:55:08/123.456.789/LON"
    // "23:55/LON"
    // "23:55/Europe/London"
    void to_string(string_t&,
                   time_of_day_format_t = time_of_day_format_t::SHORT_MIN,
                   bool prefer_iana     = false) const;
    static expected_t<zoned_time_of_day_t> from_string(string_view_t);
  };

  struct time_parse_result_t {
    optional_t<date_civil_t> date_civil;
    optional_t<time_of_day_civil_t> time_of_day_civil;
    optional_t<time_zone_t> time_zone;

    // Any non-empty combination of date, time-of-day, and time-zone (in this order).
    //
    // silva: "2025-07-03"                              as_date()
    //        "23:55:08/123.456.789"                    as_time_of_day()
    //        "2025-07-03/23:55:08/123.456.789/Z"       as_time_point() (and as_zoned_time_point())
    //        "LON"                                     as_time_zone()
    //        "2025-07-03/LON"                          as_zoned_date()
    //        "23:55/LON"                               as_zoned_time_of_day()
    //        "2025-07-03/23:55/LON"                    as_zoned_time_point()
    // iso:   "23:55:08.123"                            as_time_of_day()
    //        "2025-07-03T23:55:08.123456789Z"          as_time_point() (and as_zoned_time_point())
    //        "2025-07-03 23:55:08+01:00"               as_time_point() (and as_zoned_time_point())
    //
    static expected_t<time_parse_result_t> from_string(string_view_t);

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
