#include "time_point.hpp"

#include "assert.hpp"
#include "numeric.hpp"
#include "string_convert.hpp"

#include <cctype>
#include <cmath>
#include <time.h>

namespace silva {
  namespace {
    constexpr time_repr_t ns_per_us  = 1'000;
    constexpr time_repr_t ns_per_ms  = 1'000'000;
    constexpr time_repr_t ns_per_s   = 1'000'000'000;
    constexpr time_repr_t ns_per_min = 60 * ns_per_s;
    constexpr time_repr_t ns_per_h   = 60 * ns_per_min;
    constexpr time_repr_t ns_per_d   = 24 * ns_per_h;
    constexpr time_repr_t ns_per_agy = 31'556'952 * ns_per_s;
    constexpr time_repr_t ns_per_agm = 2'629'746 * ns_per_s;

    struct parser_t {
      string_view_t input;

      bool at_end() const { return input.empty(); }

      bool peek_digits(const index_t offset, const index_t n) const
      {
        if (index_t(input.size()) < offset + n) {
          return false;
        }
        for (index_t i = 0; i < n; ++i) {
          if (!std::isdigit(static_cast<unsigned char>(input[offset + i]))) {
            return false;
          }
        }
        return true;
      }

      bool try_char(const char c)
      {
        if (!input.empty() && input.front() == c) {
          input.remove_prefix(1);
          return true;
        }
        return false;
      }

      bool try_str(const string_view_t s)
      {
        if (input.starts_with(s)) {
          input.remove_prefix(s.size());
          return true;
        }
        return false;
      }

      expected_t<void> expect_char(const char c)
      {
        SILVA_EXPECT(try_char(c), MINOR, "expected '{}' at '{}'", c, input);
        return {};
      }

      expected_t<time_repr_t> digits(const index_t n)
      {
        SILVA_EXPECT(peek_digits(0, n), MINOR, "expected {} digits at '{}'", n, input);
        time_repr_t retval = 0;
        for (index_t i = 0; i < n; ++i) {
          retval = retval * 10 + (input[i] - '0');
        }
        input.remove_prefix(n);
        return retval;
      }

      expected_t<date_t> date()
      {
        const string_view_t date_str = input.substr(0, 10);
        const date_t retval          = SILVA_EXPECT_FWD(date_t::from_string(date_str));
        input.remove_prefix(date_str.size());
        SILVA_EXPECT(!peek_digits(0, 1), MINOR, "unexpected digit after date");
        return retval;
      }

      // Parses both "13:03:44/123.456.789" (silva) and "13:03:44.123456789" (iso).
      expected_t<time_of_day_civil_t> time_of_day_civil(const bool silva)
      {
        time_of_day_civil_t retval;
        retval.hour = static_cast<int8_t>(SILVA_EXPECT_FWD(digits(2)));
        SILVA_EXPECT_FWD(expect_char(':'));
        retval.minute = static_cast<int8_t>(SILVA_EXPECT_FWD(digits(2)));
        if (input.starts_with(':') && peek_digits(1, 2)) {
          input.remove_prefix(1);
          retval.second   = static_cast<int8_t>(SILVA_EXPECT_FWD(digits(2)));
          const char sep1 = silva ? '/' : '.';
          if (input.starts_with(sep1) && peek_digits(1, 3)) {
            input.remove_prefix(1);
            time_repr_t nanos  = SILVA_EXPECT_FWD(digits(3)) * ns_per_ms;
            const index_t skip = silva ? 1 : 0;
            if ((!silva || input.starts_with('.')) && peek_digits(skip, 3)) {
              input.remove_prefix(skip);
              nanos += SILVA_EXPECT_FWD(digits(3)) * ns_per_us;
              if ((!silva || input.starts_with('.')) && peek_digits(skip, 3)) {
                input.remove_prefix(skip);
                nanos += SILVA_EXPECT_FWD(digits(3));
              }
            }
            retval.nanos = static_cast<int32_t>(nanos);
          }
        }
        SILVA_EXPECT(!peek_digits(0, 1), MINOR, "unexpected digit after time-of-day");
        return retval;
      }

      expected_t<time_of_day_t> time_of_day(const bool silva)
      {
        return time_of_day_t::from_civil(SILVA_EXPECT_FWD(time_of_day_civil(silva)));
      }

      // Returns offset in minutes.
      expected_t<time_repr_t> zone()
      {
        if (try_str("UTC") || try_char('Z')) {
          return 0;
        }
        const bool negative = input.starts_with('-');
        SILVA_EXPECT(try_char('+') || try_char('-'), MINOR, "expected time-zone at '{}'", input);
        const time_repr_t h = SILVA_EXPECT_FWD(digits(2));
        SILVA_EXPECT_FWD(expect_char(':'));
        const time_repr_t m = SILVA_EXPECT_FWD(digits(2));
        SILVA_EXPECT(h < 24 && m < 60, MINOR, "invalid time-zone offset");
        const time_repr_t retval = h * 60 + m;
        return negative ? -retval : retval;
      }

      expected_t<void> end() const
      {
        SILVA_EXPECT(input.empty(), MINOR, "unexpected trailing characters '{}'", input);
        return {};
      }
    };

    void append_zone(string_t& out, const time_repr_t offset_minutes, const bool iso)
    {
      if (offset_minutes == 0) {
        out += iso ? "Z" : "";
      }
      else {
        out += iso ? "" : "/";
        const time_repr_t abs_offset = offset_minutes < 0 ? -offset_minutes : offset_minutes;
        out += fmt::format("{}{:02}:{:02}",
                           offset_minutes < 0 ? '-' : '+',
                           abs_offset / 60,
                           abs_offset % 60);
      }
    }

    struct duration_unit_t {
      time_repr_t nanos;
      string_view_t short_name;
      string_view_t long_name;
      string_view_t singular_name;
    };
    constexpr duration_unit_t duration_units[] = {
        {ns_per_agy, "agy", "agyears", "agyear"},
        {ns_per_agm, "agm", "agmonths", "agmonth"},
        {ns_per_d, "d", "days", "day"},
        {ns_per_h, "h", "hours", "hour"},
        {ns_per_min, "m", "minutes", "minute"},
        {ns_per_s, "s", "seconds", "second"},
        {ns_per_ms, "ms", "millis", "milli"},
        {ns_per_us, "us", "micros", "micro"},
        {1, "ns", "nanos", "nano"},
    };
    constexpr index_t duration_unit_index_days = 2;
  }

  // time_point_naive

  expected_t<time_repr_t> time_point_naive_compose(const date_t dt, const time_of_day_t td)
  {
    time_repr_t repr = 0;
    SILVA_EXPECT(!__builtin_mul_overflow(time_repr_t{dt.days_since_epoch}, ns_per_d, &repr) &&
                     !__builtin_add_overflow(repr, td.nanos_since_midnight, &repr),
                 MINOR,
                 "time-point out of range");
    return repr;
  }

  tuple_t<date_t, time_of_day_t> time_point_naive_decompose(const time_repr_t nanos)
  {
    const auto [days, rest] = euclid_division(nanos, ns_per_d);
    const date_t dt         = date_t::from_days_since_epoch(static_cast<date_repr_t>(days));
    const time_of_day_t td  = time_of_day_t::from_nanos_since_midnight(rest);
    return tuple_t<date_t, time_of_day_t>{dt, td};
  }

  void time_point_naive_to_string(string_t& out,
                                  const time_repr_t nanos,
                                  const time_of_day_format_t format)
  {
    const auto [dt, td] = time_point_naive_decompose(nanos);
    dt.to_string(out);
    out += '/';
    td.to_string(out, format);
  }

  void time_point_naive_to_string_iso(string_t& out,
                                      const time_repr_t nanos,
                                      const char sep,
                                      const time_of_day_format_t format)
  {
    const auto [dt, td] = time_point_naive_decompose(nanos);
    dt.to_string(out);
    out += sep;
    td.to_string_iso(out, format);
  }

  expected_t<time_repr_t> time_point_naive_from_string(const string_view_t str)
  {
    parser_t p{.input = str};
    const date_t dt  = SILVA_EXPECT_FWD(p.date());
    const bool silva = p.try_char('/');
    SILVA_EXPECT(silva || p.try_char('T') || p.try_char(' '),
                 MINOR,
                 "expected '/', 'T', or ' ' after date in '{}'",
                 str);
    const time_of_day_t td = SILVA_EXPECT_FWD(p.time_of_day(silva));
    SILVA_EXPECT_FWD(p.end());
    return time_point_naive_compose(dt, td);
  }

  // time_point_t

  time_point_t::time_point_t(const time_repr_t nanos) : nanos_since_epoch(nanos) {}

  time_point_t time_point_t::syscall_now()
  {
    timespec ts;
    SILVA_ASSERT(clock_gettime(CLOCK_REALTIME, &ts) == 0, "could not read system clock");
    return time_point_t::from_nanos_since_epoch(time_repr_t{ts.tv_sec} * ns_per_s + ts.tv_nsec);
  }

  time_point_t time_point_t::from_nanos_since_epoch(const time_repr_t nanos)
  {
    return time_point_t{nanos};
  }

  void time_point_t::to_string(string_t& out,
                               const time_delta_t offset,
                               const time_of_day_format_t format) const
  {
    const time_repr_t offset_minutes = offset.nanos / ns_per_min;
    time_point_naive_to_string(out, nanos_since_epoch + offset_minutes * ns_per_min, format);
    append_zone(out, offset_minutes, false);
  }

  void time_point_t::to_string_iso(string_t& out,
                                   const char sep,
                                   const time_delta_t offset,
                                   const time_of_day_format_t format) const
  {
    const time_repr_t offset_minutes = offset.nanos / ns_per_min;
    time_point_naive_to_string_iso(out,
                                   nanos_since_epoch + offset_minutes * ns_per_min,
                                   sep,
                                   format);
    append_zone(out, offset_minutes, true);
  }

  expected_t<time_point_t> time_point_t::from_string(const string_view_t str)
  {
    parser_t p{.input = str};
    const date_t dt  = SILVA_EXPECT_FWD(p.date());
    const bool silva = p.try_char('/');
    SILVA_EXPECT(silva || p.try_char('T') || p.try_char(' '),
                 MINOR,
                 "expected '/', 'T', or ' ' after date in '{}'",
                 str);
    const time_of_day_t td     = SILVA_EXPECT_FWD(p.time_of_day(silva));
    time_repr_t offset_minutes = 0;
    if (!silva || !p.at_end()) {
      if (silva) {
        SILVA_EXPECT_FWD(p.expect_char('/'));
      }
      offset_minutes = SILVA_EXPECT_FWD(p.zone());
    }
    SILVA_EXPECT_FWD(p.end());
    const time_repr_t local = SILVA_EXPECT_FWD(time_point_naive_compose(dt, td));
    time_repr_t nanos       = 0;
    SILVA_EXPECT(!__builtin_sub_overflow(local, offset_minutes * ns_per_min, &nanos),
                 MINOR,
                 "time-point out of range");
    return time_point_t::from_nanos_since_epoch(nanos);
  }

  // time_delta_t

  time_delta_t time_delta_t::from_nanos(const time_repr_t nanos)
  {
    time_delta_t retval;
    retval.nanos = nanos;
    return retval;
  }

  void time_delta_t::to_string(string_t& out, const bool short_form) const
  {
    if (nanos == 0) {
      out += short_form ? "0s" : "0seconds";
      return;
    }
    // Avoid overflow when negating the minimum value.
    unsigned long long rest = nanos < 0 ? 0ULL - static_cast<unsigned long long>(nanos)
                                        : static_cast<unsigned long long>(nanos);
    if (nanos < 0) {
      out += '-';
    }
    bool first = true;
    for (index_t i = duration_unit_index_days; i < index_t(std::size(duration_units)); ++i) {
      const auto& unit             = duration_units[i];
      const unsigned long long cnt = rest / static_cast<unsigned long long>(unit.nanos);
      rest -= cnt * static_cast<unsigned long long>(unit.nanos);
      if (cnt != 0) {
        if (!first) {
          out += '_';
        }
        first = false;
        out += fmt::format("{}{}", cnt, short_form ? unit.short_name : unit.long_name);
      }
    }
  }

  expected_t<time_delta_t> time_delta_t::from_string(const string_view_t str)
  {
    parser_t p{.input = str};
    const bool negative = p.try_char('-');
    if (!negative) {
      p.try_char('+');
    }
    SILVA_EXPECT(!p.at_end(), MINOR, "empty duration '{}'", str);
    __int128 total = 0;
    while (true) {
      const index_t number_len = impl::number_unsigned_prefix_length(p.input);
      SILVA_EXPECT(number_len > 0, MINOR, "expected number in duration '{}'", str);
      const auto number =
          SILVA_EXPECT_FWD(string_to_number<long double>(p.input.substr(0, number_len)));
      p.input.remove_prefix(number_len);
      index_t len = 0;
      while (len < index_t(p.input.size()) &&
             std::isalpha(static_cast<unsigned char>(p.input[len]))) {
        len += 1;
      }
      const string_view_t unit_str = p.input.substr(0, len);
      p.input.remove_prefix(len);
      const duration_unit_t* unit = nullptr;
      for (const auto& u: duration_units) {
        if (unit_str == u.short_name || unit_str == u.long_name || unit_str == u.singular_name) {
          unit = &u;
        }
      }
      SILVA_EXPECT(unit != nullptr, MINOR, "unknown duration unit '{}' in '{}'", unit_str, str);
      const long double part_nanos = number * unit->nanos;
      SILVA_EXPECT(part_nanos <= 0x1p63L, MINOR, "duration out of range '{}'", str);
      const long double part_rounded = std::round(part_nanos);
      const long double tolerance    = 2 * std::numeric_limits<long double>::epsilon() * part_nanos;
      SILVA_EXPECT(std::abs(part_nanos - part_rounded) <= tolerance,
                   MINOR,
                   "duration '{}' is not a whole number of nanoseconds",
                   str);
      total += static_cast<__int128>(part_rounded);
      SILVA_EXPECT(total <= __int128{std::numeric_limits<time_repr_t>::max()} + 1,
                   MINOR,
                   "duration out of range '{}'",
                   str);
      if (p.at_end()) {
        break;
      }
      SILVA_EXPECT_FWD(p.expect_char('_'));
    }
    if (negative) {
      total = -total;
    }
    SILVA_EXPECT(total <= std::numeric_limits<time_repr_t>::max(),
                 MINOR,
                 "duration out of range '{}'",
                 str);
    return time_delta_t::from_nanos(static_cast<time_repr_t>(total));
  }

  time_delta_t operator+(const time_delta_t lhs, const time_delta_t rhs)
  {
    return time_delta_t::from_nanos(lhs.nanos + rhs.nanos);
  }

  time_delta_t operator-(const time_delta_t lhs, const time_delta_t rhs)
  {
    return time_delta_t::from_nanos(lhs.nanos - rhs.nanos);
  }

  time_delta_t operator-(const time_point_t lhs, const time_point_t rhs)
  {
    return time_delta_t::from_nanos(lhs.nanos_since_epoch - rhs.nanos_since_epoch);
  }

  time_point_t operator+(const time_point_t lhs, const time_delta_t rhs)
  {
    return time_point_t::from_nanos_since_epoch(lhs.nanos_since_epoch + rhs.nanos);
  }

  time_point_t operator-(const time_point_t lhs, const time_delta_t rhs)
  {
    return time_point_t::from_nanos_since_epoch(lhs.nanos_since_epoch - rhs.nanos);
  }

  // time_of_day_civil_t

  namespace {
    index_t time_of_day_level(const time_of_day_civil_t& x, const time_of_day_format_t format)
    {
      const index_t shortest = x.nanos % 1'000 != 0 ? 4
          : x.nanos % 1'000'000 != 0                ? 3
          : x.nanos != 0                            ? 2
          : x.second != 0                           ? 1
                                                    : 0;
      switch (format) {
        using enum time_of_day_format_t;
        case ALWAYS_FULL:
          return 4;
        case SHORT_MIN:
          return shortest;
        case SHORT_SEC:
          return std::max<index_t>(shortest, 1);
        case SHORT_MILLI:
          return std::max<index_t>(shortest, 2);
        case SHORT_MICRO:
          return std::max<index_t>(shortest, 3);
        case FLOOR_MIN:
          return 0;
        case FLOOR_SEC:
          return 1;
        case FLOOR_MILLI:
          return 2;
        case FLOOR_MICRO:
          return 3;
      }
      SILVA_ASSERT(false, "invalid time_of_day_format_t {}", static_cast<int>(format));
    }

    void time_of_day_to_string(string_t& out,
                               const time_of_day_civil_t& x,
                               const time_of_day_format_t format,
                               const bool iso)
    {
      const index_t level = time_of_day_level(x, format);
      const int32_t ms    = x.nanos / 1'000'000;
      const int32_t us    = (x.nanos / 1'000) % 1'000;
      const int32_t ns    = x.nanos % 1'000;
      out += fmt::format("{:02}:{:02}", x.hour, x.minute);
      if (level >= 1) {
        out += fmt::format(":{:02}", x.second);
      }
      if (level >= 2) {
        out += fmt::format("{}{:03}", iso ? '.' : '/', ms);
      }
      if (level >= 3) {
        out += iso ? fmt::format("{:03}", us) : fmt::format(".{:03}", us);
      }
      if (level >= 4) {
        out += iso ? fmt::format("{:03}", ns) : fmt::format(".{:03}", ns);
      }
    }
  }

  void time_of_day_civil_t::to_string(string_t& out, const time_of_day_format_t format) const
  {
    time_of_day_to_string(out, *this, format, false);
  }

  void time_of_day_civil_t::to_string_iso(string_t& out, const time_of_day_format_t format) const
  {
    time_of_day_to_string(out, *this, format, true);
  }

  expected_t<time_of_day_civil_t> time_of_day_civil_t::from_string(const string_view_t str)
  {
    const bool silva = !str.contains('.') || str.contains('/');
    parser_t p{.input = str};
    const time_of_day_civil_t retval = SILVA_EXPECT_FWD(p.time_of_day_civil(silva));
    SILVA_EXPECT_FWD(p.end());
    return retval;
  }

  // time_of_day_t

  time_of_day_t time_of_day_t::from_nanos_since_midnight(const time_repr_t repr)
  {
    SILVA_ASSERT(0 <= repr && repr < ns_per_d, "time-of-day repr {} out of range", repr);
    time_of_day_t retval;
    retval.nanos_since_midnight = repr;
    return retval;
  }

  expected_t<time_of_day_t> time_of_day_t::from_civil(const time_of_day_civil_t civil)
  {
    SILVA_EXPECT(0 <= civil.hour && civil.hour < 24 && 0 <= civil.minute && civil.minute < 60 &&
                     0 <= civil.second && civil.second < 60 && 0 <= civil.nanos &&
                     civil.nanos < ns_per_s,
                 MINOR,
                 "invalid time-of-day '{}'",
                 civil);
    return time_of_day_t::from_nanos_since_midnight(
        civil.hour * ns_per_h + civil.minute * ns_per_min + civil.second * ns_per_s + civil.nanos);
  }

  time_of_day_civil_t time_of_day_t::to_civil() const
  {
    return time_of_day_civil_t{
        .hour   = static_cast<int8_t>(nanos_since_midnight / ns_per_h),
        .minute = static_cast<int8_t>((nanos_since_midnight / ns_per_min) % 60),
        .second = static_cast<int8_t>((nanos_since_midnight / ns_per_s) % 60),
        .nanos  = static_cast<int32_t>(nanos_since_midnight % ns_per_s),
    };
  }

  void time_of_day_t::to_string(string_t& out, const time_of_day_format_t format) const
  {
    to_civil().to_string(out, format);
  }

  void time_of_day_t::to_string_iso(string_t& out, const time_of_day_format_t format) const
  {
    to_civil().to_string_iso(out, format);
  }

  expected_t<time_of_day_t> time_of_day_t::from_string(const string_view_t str)
  {
    return time_of_day_t::from_civil(SILVA_EXPECT_FWD(time_of_day_civil_t::from_string(str)));
  }

  // pretty_write

  void pretty_write_impl(const time_point_t& x, byte_sink_t* byte_sink)
  {
    string_t temp;
    x.to_string(temp, {}, time_of_day_format_t::ALWAYS_FULL);
    byte_sink->write_str(temp);
  }
  void pretty_write_impl(const time_delta_t& x, byte_sink_t* byte_sink)
  {
    string_t temp;
    x.to_string(temp);
    byte_sink->write_str(temp);
  }
  void pretty_write_impl(const time_of_day_civil_t& x, byte_sink_t* byte_sink)
  {
    string_t temp;
    x.to_string(temp, time_of_day_format_t::ALWAYS_FULL);
    byte_sink->write_str(temp);
  }
  void pretty_write_impl(const time_of_day_t& x, byte_sink_t* byte_sink)
  {
    string_t temp;
    x.to_string(temp, time_of_day_format_t::ALWAYS_FULL);
    byte_sink->write_str(temp);
  }
}
