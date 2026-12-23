#include "time_point.hpp"

#include "assert.hpp"
#include "numeric.hpp"
#include "string_convert.hpp"
#include "time_zone.hpp"

#include <cctype>
#include <cmath>
#include <time.h>

namespace silva {
  namespace {
    constexpr time_repr_t ns_per_us{1'000};
    constexpr time_repr_t ns_per_ms{1'000'000};
    constexpr time_repr_t ns_per_s{1'000'000'000};
    constexpr time_repr_t ns_per_h{60 * ns_per_min.val};
    constexpr time_repr_t ns_per_d{24 * ns_per_h.val};
    constexpr time_repr_t ns_per_agy{31'556'952 * ns_per_s.val};
    constexpr time_repr_t ns_per_agm{2'629'746 * ns_per_s.val};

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
        {{1}, "ns", "nanos", "nano"},
    };
  }

  // time_of_day_civil_t

  namespace {
    index_t time_of_day_level(const time_of_day_civil_t& x, const time_of_day_format_t format)
    {
      const index_t shortest = x.ns.val != 0 ? 4
          : x.us.val != 0                    ? 3
          : x.ms.val != 0                    ? 2
          : x.sec.val != 0                   ? 1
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
      out += fmt::format("{:02}:{:02}", x.hr.val, x.min.val);
      if (level >= 1) {
        out += fmt::format(":{:02}", x.sec.val);
      }
      if (level >= 2) {
        out += fmt::format("{}{:03}", iso ? '.' : '/', x.ms.val);
      }
      if (level >= 3) {
        out += iso ? fmt::format("{:03}", x.us.val) : fmt::format(".{:03}", x.us.val);
      }
      if (level >= 4) {
        out += iso ? fmt::format("{:03}", x.ns.val) : fmt::format(".{:03}", x.ns.val);
      }
    }
  }

  bool time_of_day_civil_t::is_valid() const
  {
    return 0 <= hr.val && hr.val < 24 && 0 <= min.val && min.val < 60 && 0 <= sec.val &&
        sec.val < 60 && 0 <= ms.val && ms.val < 1'000 && 0 <= us.val && us.val < 1'000 &&
        0 <= ns.val && ns.val < 1'000;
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
    const string_view_t pattern = str.contains('/') ? "00:00:00/000.000.000" : "00:00:00.000000000";
    time_repr_t parts[6]        = {};
    index_t num_digits          = 0;
    bool matches                = !str.empty() && str.size() <= pattern.size();
    for (index_t i = 0; matches && i < index_t(str.size()); ++i) {
      if (pattern[i] != '0') {
        matches = str[i] == pattern[i];
        continue;
      }
      matches           = '0' <= str[i] && str[i] <= '9';
      time_repr_t& part = parts[num_digits < 6 ? num_digits / 2 : num_digits / 3 + 1];
      part.val          = part.val * 10 + (str[i] - '0');
      num_digits += 1;
    }
    // Must end after a complete component.
    matches = matches && str.back() != ':' && str.back() != '/' && str.back() != '.' &&
        (num_digits == 4 || (num_digits >= 6 && num_digits % 3 == 0));
    SILVA_EXPECT(matches,
                 MINOR,
                 "expected time-of-day 'HH:MM:SS/mmm.uuu.nnn' or 'HH:MM:SS.mmmuuunnn', got '{}'",
                 str);
    const time_of_day_civil_t retval{
        .hr  = parts[0],
        .min = parts[1],
        .sec = parts[2],
        .ms  = parts[3],
        .us  = parts[4],
        .ns  = parts[5],
    };
    SILVA_EXPECT(retval.is_valid(), MINOR, "invalid time-of-day '{}'", str);
    return retval;
  }

  // time_of_day_t

  expected_t<time_of_day_t> time_of_day_t::from_nanos_since_midnight(const time_repr_t repr)
  {
    SILVA_EXPECT(0 <= repr.val && repr < ns_per_d,
                 MINOR,
                 "time-of-day repr {} out of range",
                 repr.val);
    time_of_day_t retval;
    retval.nanos_since_midnight = repr;
    return retval;
  }

  expected_t<time_of_day_t> time_of_day_t::from_civil(const time_of_day_civil_t civil)
  {
    return time_of_day_t::from_nanos_since_midnight(
        time_repr_t{civil.hr.val * ns_per_h.val + civil.min.val * ns_per_min.val +
                    civil.sec.val * ns_per_s.val + civil.ms.val * ns_per_ms.val +
                    civil.us.val * ns_per_us.val + civil.ns.val});
  }

  time_of_day_civil_t time_of_day_t::to_civil() const
  {
    return time_of_day_civil_t{
        .hr  = {nanos_since_midnight.val / ns_per_h.val},
        .min = {(nanos_since_midnight.val / ns_per_min.val) % 60},
        .sec = {(nanos_since_midnight.val / ns_per_s.val) % 60},
        .ms  = {(nanos_since_midnight.val / ns_per_ms.val) % 1'000},
        .us  = {(nanos_since_midnight.val / ns_per_us.val) % 1'000},
        .ns  = {nanos_since_midnight.val % 1'000},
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

  // time_delta_t

  time_delta_t time_delta_t::from_nanos(const time_repr_t nanos)
  {
    time_delta_t retval;
    retval.nanos = nanos;
    return retval;
  }

  void time_delta_t::to_string(string_t& out, const bool short_form) const
  {
    if (nanos.val == 0) {
      out += short_form ? "0s" : "0seconds";
      return;
    }
    // Avoid overflow when negating the minimum value.
    unsigned long long rest = nanos.val < 0 ? 0ULL - static_cast<unsigned long long>(nanos.val)
                                            : static_cast<unsigned long long>(nanos.val);
    if (nanos.val < 0) {
      out += '-';
    }
    bool first = true;
    for (index_t i = 0; i < index_t(std::size(duration_units)); ++i) {
      const auto& unit             = duration_units[i];
      const unsigned long long cnt = rest / static_cast<unsigned long long>(unit.nanos.val);
      rest -= cnt * static_cast<unsigned long long>(unit.nanos.val);
      if (cnt != 0) {
        if (!first) {
          out += '_';
        }
        first                         = false;
        const string_view_t long_name = cnt == 1 ? unit.singular_name : unit.long_name;
        out += fmt::format("{}{}", cnt, short_form ? unit.short_name : long_name);
      }
    }
  }

  expected_t<time_delta_t> time_delta_t::from_string(const string_view_t str)
  {
    string_view_t rest  = str;
    const bool negative = rest.starts_with('-');
    if (negative || rest.starts_with('+')) {
      rest.remove_prefix(1);
    }
    SILVA_EXPECT(!rest.empty(), MINOR, "empty duration '{}'", str);
    __int128 total = 0;
    while (true) {
      const index_t number_len = impl::number_unsigned_prefix_length(rest);
      SILVA_EXPECT(number_len > 0, MINOR, "expected number in duration '{}'", str);
      const auto number =
          SILVA_EXPECT_FWD(string_to_number<long double>(rest.substr(0, number_len)));
      rest.remove_prefix(number_len);
      index_t len = 0;
      while (len < index_t(rest.size()) && std::isalpha(static_cast<unsigned char>(rest[len]))) {
        len += 1;
      }
      const string_view_t unit_str = rest.substr(0, len);
      rest.remove_prefix(len);
      const duration_unit_t* unit = nullptr;
      for (const auto& u: duration_units) {
        if (unit_str == u.short_name || unit_str == u.long_name || unit_str == u.singular_name) {
          unit = &u;
        }
      }
      SILVA_EXPECT(unit != nullptr, MINOR, "unknown duration unit '{}' in '{}'", unit_str, str);
      const long double part_nanos = number * unit->nanos.val;
      SILVA_EXPECT(part_nanos <= 0x1p63L, MINOR, "duration out of range '{}'", str);
      total += static_cast<__int128>(std::round(part_nanos));
      SILVA_EXPECT(total <= __int128{std::numeric_limits<time_repr_t::wrapped_t>::max()} + 1,
                   MINOR,
                   "duration out of range '{}'",
                   str);
      if (rest.empty()) {
        break;
      }
      SILVA_EXPECT(rest.starts_with('_'), MINOR, "expected '_' at '{}'", rest);
      rest.remove_prefix(1);
    }
    if (negative) {
      total = -total;
    }
    SILVA_EXPECT(total <= std::numeric_limits<time_repr_t::wrapped_t>::max(),
                 MINOR,
                 "duration out of range '{}'",
                 str);
    return time_delta_t::from_nanos(time_repr_t{static_cast<time_repr_t::wrapped_t>(total)});
  }

  // time_point_naive

  expected_t<time_repr_t> time_point_naive_compose(const date_t dt, const time_of_day_t td)
  {
    time_repr_t repr;
    SILVA_EXPECT(!__builtin_mul_overflow(time_repr_t::wrapped_t{dt.days_since_epoch.val},
                                         ns_per_d.val,
                                         &repr.val) &&
                     !__builtin_add_overflow(repr.val, td.nanos_since_midnight.val, &repr.val),
                 MINOR,
                 "time-point out of range");
    return repr;
  }

  tuple_t<date_t, time_of_day_t> time_point_naive_decompose(const time_repr_t nanos)
  {
    const auto [days, rest] = euclid_division(nanos.val, ns_per_d.val);
    const date_t dt =
        date_t::from_days_since_epoch(date_repr_t{static_cast<date_repr_t::wrapped_t>(days)});
    const time_of_day_t td =
        SILVA_ASSERT_FWD(time_of_day_t::from_nanos_since_midnight(time_repr_t{rest}));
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
    const auto result = SILVA_EXPECT_FWD(time_parse_result_t::from_string(str));
    SILVA_EXPECT(result.date_civil && result.time_of_day_civil && !result.time_zone,
                 MINOR,
                 "expected only a date and a time-of-day, got '{}'",
                 str);
    const date_t dt        = SILVA_EXPECT_FWD(date_t::from_civil(*result.date_civil));
    const time_of_day_t td = SILVA_EXPECT_FWD(time_of_day_t::from_civil(*result.time_of_day_civil));
    return time_point_naive_compose(dt, td);
  }

  // time_point_t

  time_point_t time_point_t::from_nanos_since_epoch(const time_repr_t nanos)
  {
    return time_point_t{nanos};
  }

  void time_point_t::to_string(string_t& out,
                               const time_delta_t offset,
                               const time_of_day_format_t format) const
  {
    const time_repr_t offset_minutes{offset.nanos.val / ns_per_min.val};
    time_point_naive_to_string(
        out,
        time_repr_t{nanos_since_epoch.val + offset_minutes.val * ns_per_min.val},
        format);
    out += '/';
    time_zone_t{.zone = offset}.to_string(out);
  }

  void time_point_t::to_string_iso(string_t& out,
                                   const char sep,
                                   const time_delta_t offset,
                                   const time_of_day_format_t format) const
  {
    const time_repr_t offset_minutes{offset.nanos.val / ns_per_min.val};
    time_point_naive_to_string_iso(
        out,
        time_repr_t{nanos_since_epoch.val + offset_minutes.val * ns_per_min.val},
        sep,
        format);
    time_zone_t{.zone = offset}.to_string(out);
  }

  expected_t<time_point_t> time_point_t::from_string(const string_view_t str)
  {
    const auto result = SILVA_EXPECT_FWD(time_parse_result_t::from_string(str));
    return SILVA_EXPECT_FWD(result.as_time_point(), "could not parse time-point '{}'", str);
  }

  expected_t<time_point_t> time_point_t::from_string_naive_as_utc(const string_view_t str)
  {
    return time_point_t::from_nanos_since_epoch(
        SILVA_EXPECT_FWD(time_point_naive_from_string(str)));
  }

  time_point_t time_point_t::clock_gettime_now()
  {
    timespec ts;
    SILVA_ASSERT(::clock_gettime(CLOCK_REALTIME, &ts) == 0, "could not read system clock");
    return time_point_t::from_nanos_since_epoch(time_repr_t{ts.tv_sec * ns_per_s.val + ts.tv_nsec});
  }

  time_point_t::time_point_t(const time_repr_t nanos) : nanos_since_epoch(nanos) {}

  // operators

  time_delta_t operator+(const time_delta_t lhs, const time_delta_t rhs)
  {
    return time_delta_t::from_nanos(time_repr_t{lhs.nanos.val + rhs.nanos.val});
  }

  time_delta_t operator-(const time_delta_t lhs, const time_delta_t rhs)
  {
    return time_delta_t::from_nanos(time_repr_t{lhs.nanos.val - rhs.nanos.val});
  }

  time_delta_t operator-(const time_point_t lhs, const time_point_t rhs)
  {
    return time_delta_t::from_nanos(
        time_repr_t{lhs.nanos_since_epoch.val - rhs.nanos_since_epoch.val});
  }

  time_point_t operator+(const time_point_t lhs, const time_delta_t rhs)
  {
    return time_point_t::from_nanos_since_epoch(
        time_repr_t{lhs.nanos_since_epoch.val + rhs.nanos.val});
  }

  time_point_t operator-(const time_point_t lhs, const time_delta_t rhs)
  {
    return time_point_t::from_nanos_since_epoch(
        time_repr_t{lhs.nanos_since_epoch.val - rhs.nanos.val});
  }

  // pretty_write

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
  void pretty_write_impl(const time_delta_t& x, byte_sink_t* byte_sink)
  {
    string_t temp;
    x.to_string(temp);
    byte_sink->write_str(temp);
  }
  void pretty_write_impl(const time_point_t& x, byte_sink_t* byte_sink)
  {
    string_t temp;
    x.to_string(temp, {}, time_of_day_format_t::ALWAYS_FULL);
    byte_sink->write_str(temp);
  }
}
