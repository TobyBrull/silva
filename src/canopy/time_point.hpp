#pragma once

#include "time_date.hpp"
#include "type_safe_wrapper.hpp"

#include <fmt/format.h>

namespace silva {

  SILVA_TYPE_SAFE_WRAPPER(time_repr_t, int64_t, 0);

  inline constexpr time_repr_t ns_per_min{60'000'000'000};

  // SHORT_x: omit trailing zero components, but always print at least up to x (lossless).
  // FLOOR_x: print exactly up to x, dropping any smaller components.
  enum class time_of_day_format_t {
    ALWAYS_FULL = 1,
    SHORT_MIN,
    SHORT_SEC,
    SHORT_MILLI,
    SHORT_MICRO,
    FLOOR_MIN,
    FLOOR_SEC,
    FLOOR_MILLI,
    FLOOR_MICRO,
  };

  // A time-of-day, stored as hour, minute, second, milli-, micro-, and nanosecond, as
  // shown by a clock.
  struct time_of_day_civil_t {
    time_repr_t hr  = {0};
    time_repr_t min = {0};
    time_repr_t sec = {0};
    time_repr_t ms  = {0};
    time_repr_t us  = {0};
    time_repr_t ns  = {0};

    // Whether all components are in range, i.e., not something like "99:99:99/9999.9999.9999".
    bool is_valid() const;

    // silva: "23:55:08/123.456.789"
    //        "23:55:08/123.456"
    //        "23:55:08/123"
    // both:  "23:55:08"
    //        "23:55"
    // iso:   "23:55:08.123456789"
    //        "23:55:08.123456"
    //        "23:55:08.123"
    void to_string(string_t&, time_of_day_format_t = time_of_day_format_t::SHORT_MIN) const;
    void to_string_iso(string_t&, time_of_day_format_t = time_of_day_format_t::SHORT_MIN) const;
    static expected_t<time_of_day_civil_t> from_string(string_view_t);

    friend bool operator==(const time_of_day_civil_t&, const time_of_day_civil_t&) = default;
  };

  // A time-of-day, stored as nanoseconds since some unspecified midnight.
  struct time_of_day_t {
    time_repr_t nanos_since_midnight = {0};

    time_of_day_t() = default;

    static expected_t<time_of_day_t> from_nanos_since_midnight(time_repr_t);

    static expected_t<time_of_day_t> from_civil(time_of_day_civil_t);
    time_of_day_civil_t to_civil() const;

    // via {to,from}_civil()
    void to_string(string_t&, time_of_day_format_t = time_of_day_format_t::SHORT_MIN) const;
    void to_string_iso(string_t&, time_of_day_format_t = time_of_day_format_t::SHORT_MIN) const;
    static expected_t<time_of_day_t> from_string(string_view_t);

    friend auto operator<=>(const time_of_day_t&, const time_of_day_t&) = default;
  };

  struct time_delta_t {
    time_repr_t nanos = {0};

    time_delta_t() = default;

    static time_delta_t from_nanos(time_repr_t);

    // "1.1agy_2agm_3d_4h_5m_6s_7ms_8us_9ns"
    // "-1.1agyears_2_000days" # 1.1 average Gregorian years plus 2000 days, negative
    //
    // | Short | Singular  | Plural     | Length                                   |
    // |-------|-----------|------------|------------------------------------------|
    // | `agy` | `agyear`  | `agyears`  | 365.2425 days (average Gregorian year)   |
    // | `agm` | `agmonth` | `agmonths` | 30.436875 days (average Gregorian month) |
    // | `d`   | `day`     | `days`     | 24 hours                                 |
    // | `h`   | `hour`    | `hours`    | 60 minutes                               |
    // | `m`   | `minute`  | `minutes`  | 60 seconds                               |
    // | `s`   | `second`  | `seconds`  | 1 second                                 |
    // | `ms`  | `milli`   | `millis`   | 10^-3 seconds                            |
    // | `us`  | `micro`   | `micros`   | 10^-6 seconds                            |
    // | `ns`  | `nano`    | `nanos`    | 10^-9 seconds                            |
    //
    void to_string(string_t&, bool short_form = true) const;
    static expected_t<time_delta_t> from_string(string_view_t);

    friend auto operator<=>(const time_delta_t&, const time_delta_t&) = default;
  };

  // Basically, multiplication/division by the nanoseconds per day (86400 * 10^9).
  expected_t<time_repr_t> time_point_naive_compose(date_t, time_of_day_t);
  tuple_t<date_t, time_of_day_t> time_point_naive_decompose(time_repr_t);

  // time_point_naive_{compose,decompose} combined with the date_t and time_of_day_t string
  // conversions.
  //
  // silva: "2025-05-04/13:03:44/123.456.789"
  // iso:   "2025-05-04T13:03:44.123456789"
  void time_point_naive_to_string(string_t&, time_repr_t, time_of_day_format_t);
  void time_point_naive_to_string_iso(string_t&, time_repr_t, char sep, time_of_day_format_t);
  expected_t<time_repr_t> time_point_naive_from_string(string_view_t);

  // A nanosecond UTC timestamp. For more details, see time.md.
  struct time_point_t {
    time_repr_t nanos_since_epoch;

    time_point_t() = delete;

    static time_point_t from_nanos_since_epoch(time_repr_t);

    // silva: "2025-05-04/13:03:44/123.456.789/Z"
    //        "2025-05-04/12:03/-01:00"
    // iso:   "2025-05-04T13:03:44.123456789Z"
    //        "2025-05-04 12:03-01:00"
    void to_string(string_t&,
                   time_delta_t offset  = {},
                   time_of_day_format_t = time_of_day_format_t::SHORT_MIN) const;
    void to_string_iso(string_t&,
                       char sep             = 'T',
                       time_delta_t offset  = {},
                       time_of_day_format_t = time_of_day_format_t::SHORT_MIN) const;
    static expected_t<time_point_t> from_string(string_view_t);

    // silva: "2025-05-04/13:03:44/123.456.789"
    //        "2025-05-04/12:03"
    // iso:   "2025-05-04T13:03:44.123456789"
    //        "2025-05-04 12:03"
    static expected_t<time_point_t> from_string_naive_as_utc(string_view_t);

    friend auto operator<=>(const time_point_t&, const time_point_t&) = default;

    static time_point_t clock_gettime_now();

   private:
    explicit time_point_t(time_repr_t);
  };

  time_delta_t operator+(time_delta_t, time_delta_t);
  time_delta_t operator-(time_delta_t, time_delta_t);
  time_delta_t operator-(time_point_t, time_point_t);
  time_point_t operator+(time_point_t, time_delta_t);
  time_point_t operator-(time_point_t, time_delta_t);

  void pretty_write_impl(const time_of_day_civil_t&, byte_sink_t*);
  void pretty_write_impl(const time_of_day_t&, byte_sink_t*);
  void pretty_write_impl(const time_delta_t&, byte_sink_t*);
  void pretty_write_impl(const time_point_t&, byte_sink_t*);
}

// IMPLEMENTATION

template<>
struct fmt::formatter<silva::time_of_day_civil_t> {
  constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }
  template<typename FormatContext>
  auto format(const silva::time_of_day_civil_t& x, FormatContext& ctx) const
  {
    silva::string_t buf;
    x.to_string(buf, silva::time_of_day_format_t::ALWAYS_FULL);
    return fmt::format_to(ctx.out(), "{}", buf);
  }
};

template<>
struct fmt::formatter<silva::time_of_day_t> {
  constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }
  template<typename FormatContext>
  auto format(const silva::time_of_day_t& x, FormatContext& ctx) const
  {
    silva::string_t buf;
    x.to_string(buf, silva::time_of_day_format_t::ALWAYS_FULL);
    return fmt::format_to(ctx.out(), "{}", buf);
  }
};

template<>
struct fmt::formatter<silva::time_delta_t> {
  constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }
  template<typename FormatContext>
  auto format(const silva::time_delta_t& x, FormatContext& ctx) const
  {
    silva::string_t buf;
    x.to_string(buf);
    return fmt::format_to(ctx.out(), "{}", buf);
  }
};

template<>
struct fmt::formatter<silva::time_point_t> {
  constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }
  template<typename FormatContext>
  auto format(const silva::time_point_t& x, FormatContext& ctx) const
  {
    silva::string_t buf;
    x.to_string(buf, {}, silva::time_of_day_format_t::ALWAYS_FULL);
    return fmt::format_to(ctx.out(), "{}", buf);
  }
};
