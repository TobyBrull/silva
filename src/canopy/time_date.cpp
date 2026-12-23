#include "time_date.hpp"

#include "numeric.hpp"

#include <utility>

namespace silva {
  namespace {
    // https://howardhinnant.github.io/date_algorithms.html
    //
    // Years are shifted to start in March, so that the leap day is the last day of the year. An
    // "era" is the 400 year period (146097 days) after which the Gregorian calendar repeats.

    constexpr int64_t days_per_era      = 146'097;
    constexpr int64_t days_before_epoch = 719'468; // from 0000-03-01 to 1970-01-01

    constexpr int64_t days_from_civil(const date_civil_t& x)
    {
      const int64_t y   = int64_t{x.year.val} - (x.month.val <= 2 ? 1 : 0);
      const int64_t era = euclid_div(y, int64_t{400});
      const int64_t yoe = y - era * 400;
      const int64_t doy =
          (153 * (x.month.val > 2 ? x.month.val - 3 : x.month.val + 9) + 2) / 5 + x.day.val - 1;
      const int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
      return era * days_per_era + doe - days_before_epoch;
    }

    constexpr date_civil_t civil_from_days(const int64_t days)
    {
      const int64_t z   = days + days_before_epoch;
      const int64_t era = euclid_div(z, days_per_era);
      const int64_t doe = z - era * days_per_era;
      const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
      const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
      const int64_t mp  = (5 * doy + 2) / 153;
      const int64_t m   = mp < 10 ? mp + 3 : mp - 9;
      return date_civil_t{
          .year  = {static_cast<date_repr_t::wrapped_t>(yoe + era * 400 + (m <= 2 ? 1 : 0))},
          .month = {static_cast<date_repr_t::wrapped_t>(m)},
          .day   = {static_cast<date_repr_t::wrapped_t>(doy - (153 * mp + 2) / 5 + 1)},
      };
    }
  }

  // date_civil_t

  bool date_civil_t::is_valid() const
  {
    if (month.val < 1 || 12 < month.val) {
      return false;
    }
    constexpr int8_t days_per_month[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool is_leap = year.val % 4 == 0 && (year.val % 100 != 0 || year.val % 400 == 0);
    const int last_day = days_per_month[month.val - 1] + (month.val == 2 && is_leap ? 1 : 0);
    return 1 <= day.val && day.val <= last_day;
  }

  void date_civil_t::to_string(string_t& out) const
  {
    out += fmt::format("{:04}-{:02}-{:02}", year.val, month.val, day.val);
  }

  expected_t<date_civil_t> date_civil_t::from_string(const string_view_t str)
  {
    SILVA_EXPECT(str.size() == 10, MINOR, "expected date 'YYYY-MM-DD', got '{}'", str);
    date_repr_t parts[3] = {};
    index_t part_id      = 0;
    for (index_t i = 0; i < 10; ++i) {
      const char c = str[i];
      if (i == 4 || i == 7) {
        SILVA_EXPECT(c == '-', MINOR, "expected date 'YYYY-MM-DD', got '{}'", str);
        ++part_id;
      }
      else {
        SILVA_EXPECT('0' <= c && c <= '9', MINOR, "expected date 'YYYY-MM-DD', got '{}'", str);
        parts[part_id].val = parts[part_id].val * 10 + (c - '0');
      }
    }
    const date_civil_t retval{
        .year  = parts[0],
        .month = parts[1],
        .day   = parts[2],
    };
    SILVA_EXPECT(retval.is_valid(), MINOR, "invalid date '{}'", str);
    return retval;
  }

  // date_t

  date_t::date_t(const date_repr_t days) : days_since_epoch(days) {}

  date_t date_t::from_days_since_epoch(const date_repr_t repr)
  {
    return date_t{repr};
  }

  expected_t<date_t> date_t::from_civil(const date_civil_t civil)
  {
    const int64_t days = days_from_civil(civil);
    SILVA_EXPECT(std::in_range<date_repr_t::wrapped_t>(days),
                 MINOR,
                 "date '{}' out of range",
                 civil);
    return date_t::from_days_since_epoch(date_repr_t{static_cast<date_repr_t::wrapped_t>(days)});
  }

  date_civil_t date_t::to_civil() const
  {
    return civil_from_days(days_since_epoch.val);
  }

  void date_t::to_string(string_t& out) const
  {
    to_civil().to_string(out);
  }

  expected_t<date_t> date_t::from_string(const string_view_t str)
  {
    return date_t::from_civil(SILVA_EXPECT_FWD(date_civil_t::from_string(str)));
  }

  // pretty_write

  void pretty_write_impl(const date_civil_t& x, byte_sink_t* byte_sink)
  {
    string_t temp;
    x.to_string(temp);
    byte_sink->write_str(temp);
  }
  void pretty_write_impl(const date_t& x, byte_sink_t* byte_sink)
  {
    string_t temp;
    x.to_string(temp);
    byte_sink->write_str(temp);
  }
}
