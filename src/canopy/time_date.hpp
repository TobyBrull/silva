#pragma once

#include "expected.hpp"
#include "type_safe_wrapper.hpp"

#include <fmt/format.h>

namespace silva {
  SILVA_TYPE_SAFE_WRAPPER(date_repr_t, int32_t, 0);

  // A date in the Gregorian calendar, stored as year, month, day.
  struct date_civil_t {
    date_repr_t year  = {};
    date_repr_t month = {};
    date_repr_t day   = {};

    // Whether the components represent a valid Gregorian date, i.e., not something like 2025-99-99
    // or Feb 29 in a non-leap year.
    bool is_valid() const;

    // "2025-07-03"
    void to_string(string_t&) const;
    static expected_t<date_civil_t> from_string(string_view_t);

    friend bool operator==(const date_civil_t&, const date_civil_t&) = default;
  };

  // A date in the Gregorian calendar, stored number of days since 1970-01-01.
  struct date_t {
    date_repr_t days_since_epoch;

    date_t() = delete;

    static date_t from_days_since_epoch(date_repr_t);

    static expected_t<date_t> from_civil(date_civil_t);
    date_civil_t to_civil() const;

    // via {to,from}_civil()
    void to_string(string_t&) const;
    static expected_t<date_t> from_string(string_view_t);

    friend auto operator<=>(const date_t&, const date_t&) = default;

   private:
    explicit date_t(date_repr_t);
  };

  // TODO: days, weeks, weekdays, months, years, std::year_month_day, calendars

  void pretty_write_impl(const date_civil_t&, byte_sink_t*);
  void pretty_write_impl(const date_t&, byte_sink_t*);
}

// IMPLEMENTATION

template<>
struct fmt::formatter<silva::date_civil_t> {
  constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }
  template<typename FormatContext>
  auto format(const silva::date_civil_t& x, FormatContext& ctx) const
  {
    silva::string_t buf;
    x.to_string(buf);
    return fmt::format_to(ctx.out(), "{}", buf);
  }
};

template<>
struct fmt::formatter<silva::date_t> {
  constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }
  template<typename FormatContext>
  auto format(const silva::date_t& x, FormatContext& ctx) const
  {
    silva::string_t buf;
    x.to_string(buf);
    return fmt::format_to(ctx.out(), "{}", buf);
  }
};
