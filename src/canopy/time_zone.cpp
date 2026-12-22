#include "time_zone.hpp"

#include "assert.hpp"

#include <cctype>

using namespace std::chrono;

namespace silva {
  namespace {
    constexpr time_repr_t ns_per_min = 60'000'000'000;

    struct zone_code_t {
      string_view_t code;
      string_view_t name;
    };
    constexpr zone_code_t zone_codes[] = {
        {"NYC", "America/New_York"},
        {"LON", "Europe/London"},
        {"BJS", "Asia/Shanghai"},
        {"BER", "Europe/Berlin"},
    };

    time_delta_t to_time_delta(const nanoseconds x)
    {
      return time_delta_t::from_nanos(x.count());
    }

    expected_t<time_zone_t> zone_locate(const string_view_t name)
    {
      try {
        const std::chrono::time_zone* zone = std::chrono::locate_zone(name);
        if (zone->name().starts_with("Etc/")) {
          return time_zone_t{.zone = to_time_delta(zone->get_info(sys_seconds{}).offset)};
        }
        return time_zone_t{.zone = zone};
      }
      catch (const std::exception& e) {
        SILVA_EXPECT(false,
                     MINOR,
                     "could not find time-zone '{}': {}",
                     string_t{name},
                     string_t{e.what()});
      }
    }

    // Must not throw, because this runs during static initialization.
    time_zone_t zone_locate_or_null(const string_view_t name)
    {
      auto retval = zone_locate(name);
      return retval.has_value() ? *retval : time_zone_t{.zone = nullptr};
    }
  }

  time_zone_t time_zone_utc = {.zone = time_delta_t{}};
  time_zone_t time_zone_nyc = zone_locate_or_null("America/New_York");
  time_zone_t time_zone_lon = zone_locate_or_null("Europe/London");
  time_zone_t time_zone_bjs = zone_locate_or_null("Asia/Shanghai");
  time_zone_t time_zone_ber = zone_locate_or_null("Europe/Berlin");

  namespace {
    bool zone_is_set(const time_zone_t& zone)
    {
      return zone != time_zone_t{.zone = nullptr};
    }

    time_delta_t zone_utc_offset(const time_zone_t& zone, const time_point_t tp)
    {
      SILVA_ASSERT(zone_is_set(zone), "time-zone not set");
      if (const auto* offset = std::get_if<time_delta_t>(&zone.zone)) {
        return *offset;
      }
      return to_time_delta(
          std::get<const std::chrono::time_zone*>(zone.zone)
              ->get_info(floor<seconds>(sys_time<nanoseconds>{nanoseconds{tp.nanos_since_epoch}}))
              .offset);
    }

    expected_t<time_point_t> utc_from_local(const time_repr_t local_nanos,
                                            const time_delta_t offset)
    {
      time_repr_t retval = 0;
      SILVA_EXPECT(!__builtin_sub_overflow(local_nanos, offset.nanos, &retval),
                   MINOR,
                   "time-point out of range");
      return time_point_t::from_nanos_since_epoch(retval);
    }

    void append_offset(string_t& out, const time_delta_t offset, const bool prefer_iana)
    {
      const time_repr_t offset_minutes = offset.nanos / ns_per_min;
      if (offset_minutes == 0) {
        out += prefer_iana ? "Etc/UTC" : "UTC";
        return;
      }
      const time_repr_t h = offset_minutes / 60;
      if (prefer_iana && offset_minutes % 60 == 0 && -12 <= h && h <= 14) {
        // The sign in these names is inverted, i.e., "Etc/GMT-1" means "+01:00".
        out += fmt::format("Etc/GMT{:+}", -h);
        return;
      }
      const time_repr_t abs_offset = std::abs(offset_minutes);
      out += fmt::format("{}{:02}:{:02}",
                         offset_minutes < 0 ? '-' : '+',
                         abs_offset / 60,
                         abs_offset % 60);
    }

    bool is_digit(const string_view_t str, const index_t i)
    {
      return i < index_t(str.size()) && std::isdigit(static_cast<unsigned char>(str[i]));
    }

    // "+01:00"
    expected_t<time_delta_t> offset_from_string(const string_view_t str)
    {
      SILVA_EXPECT(str.size() == 6 && (str[0] == '+' || str[0] == '-') && is_digit(str, 1) &&
                       is_digit(str, 2) && str[3] == ':' && is_digit(str, 4) && is_digit(str, 5),
                   MINOR,
                   "expected time-zone offset '+HH:MM', got '{}'",
                   str);
      const hours h{(str[1] - '0') * 10 + (str[2] - '0')};
      const minutes m{(str[4] - '0') * 10 + (str[5] - '0')};
      SILVA_EXPECT(h < 24h && m < 60min, MINOR, "invalid time-zone offset '{}'", str);
      return to_time_delta(str[0] == '-' ? -(h + m) : h + m);
    }

    // Splits at the first '/' that is not followed by a digit, e.g., "09:30:01/250/LON" is split
    // into "09:30:01/250" and "LON".
    expected_t<tuple_t<string_view_t, time_zone_t>> split_zone(const string_view_t str)
    {
      size_t sep = str.find('/');
      while (sep != string_view_t::npos && is_digit(str, sep + 1)) {
        sep = str.find('/', sep + 1);
      }
      SILVA_EXPECT(sep != string_view_t::npos,
                   MINOR,
                   "expected '/<time-zone>' at end of '{}'",
                   str);
      const time_zone_t zone = SILVA_EXPECT_FWD(time_zone_t::from_string(str.substr(sep + 1)));
      return tuple_t<string_view_t, time_zone_t>{str.substr(0, sep), zone};
    }
  }

  // time_zone_t

  void time_zone_t::to_string(string_t& out, const bool prefer_iana) const
  {
    if (const auto* offset = std::get_if<time_delta_t>(&zone)) {
      append_offset(out, *offset, prefer_iana);
      return;
    }
    const auto* iana_zone = std::get<const std::chrono::time_zone*>(zone);
    if (iana_zone == nullptr) {
      out += "none";
      return;
    }
    if (!prefer_iana) {
      for (const auto& [code, name]: zone_codes) {
        if (iana_zone->name() == name) {
          out += code;
          return;
        }
      }
    }
    out += iana_zone->name();
  }

  expected_t<time_zone_t> time_zone_t::from_string(const string_view_t str)
  {
    if (str == "Z" || str == "UTC") {
      return time_zone_t{.zone = time_delta_t{}};
    }
    if (str.starts_with('+') || str.starts_with('-')) {
      return time_zone_t{.zone = SILVA_EXPECT_FWD(offset_from_string(str))};
    }
    for (const auto& [code, name]: zone_codes) {
      if (str == code) {
        return zone_locate(name);
      }
    }
    return zone_locate(str);
  }

  std::strong_ordering operator<=>(const time_zone_t& lhs, const time_zone_t& rhs)
  {
    if (lhs.zone.index() != rhs.zone.index()) {
      return lhs.zone.index() <=> rhs.zone.index();
    }
    if (const auto* lhs_offset = std::get_if<time_delta_t>(&lhs.zone)) {
      return *lhs_offset <=> std::get<time_delta_t>(rhs.zone);
    }
    const auto* lhs_iana = std::get<const std::chrono::time_zone*>(lhs.zone);
    const auto* rhs_iana = std::get<const std::chrono::time_zone*>(rhs.zone);
    if (lhs_iana == nullptr || rhs_iana == nullptr) {
      return (lhs_iana != nullptr) <=> (rhs_iana != nullptr);
    }
    return *lhs_iana <=> *rhs_iana;
  }

  bool operator==(const time_zone_t& lhs, const time_zone_t& rhs)
  {
    return (lhs <=> rhs) == 0;
  }

  // zoned_time_point_t

  zoned_time_point_t::zoned_time_point_t(const time_repr_t nanos, const time_zone_t zone)
    : repr(nanos), zone(zone)
  {
  }

  expected_t<time_point_t> zoned_time_point_t::to_utc(const conversion_mode_t mode) const
  {
    SILVA_EXPECT(zone_is_set(zone), MINOR, "time-zone not set");
    if (const auto* offset = std::get_if<time_delta_t>(&zone.zone)) {
      return utc_from_local(repr, *offset);
    }
    const local_info info = std::get<const std::chrono::time_zone*>(zone.zone)->get_info(
        floor<seconds>(local_time<nanoseconds>{nanoseconds{repr}}));
    if (info.result != local_info::unique && mode == ERROR) {
      string_t str;
      to_string(str);
      SILVA_EXPECT(
          false,
          MINOR,
          "local time {} is {}",
          std::move(str),
          string_view_t{info.result == local_info::ambiguous ? "ambiguous" : "non-existent"});
    }
    if (info.result == local_info::nonexistent) {
      return time_point_t::from_nanos_since_epoch(
          nanoseconds{info.first.end.time_since_epoch()}.count());
    }
    const bool use_second = info.result == local_info::ambiguous && mode == LATEST;
    return utc_from_local(repr, to_time_delta(use_second ? info.second.offset : info.first.offset));
  }

  expected_t<zoned_time_point_t> zoned_time_point_t::from_utc(const time_point_t tp,
                                                              const time_zone_t zone)
  {
    SILVA_EXPECT(zone_is_set(zone), MINOR, "time-zone not set");
    const time_delta_t offset = zone_utc_offset(zone, tp);
    time_repr_t nanos         = 0;
    SILVA_EXPECT(!__builtin_add_overflow(tp.nanos_since_epoch, offset.nanos, &nanos),
                 MINOR,
                 "time-point out of range");
    return zoned_time_point_t{nanos, zone};
  }

  expected_t<zoned_time_point_t> zoned_time_point_t::from_repr_and_zone(const time_repr_t nanos,
                                                                        const time_zone_t zone)
  {
    SILVA_EXPECT(zone_is_set(zone), MINOR, "time-zone not set");
    return zoned_time_point_t{nanos, zone};
  }

  void zoned_time_point_t::to_string(string_t& out, const time_of_day_format_t format) const
  {
    time_point_naive_to_string(out, repr, format);
    out += '/';
    zone.to_string(out);
  }

  expected_t<zoned_time_point_t> zoned_time_point_t::from_string(const string_view_t str)
  {
    const auto [tp_str, zone] = SILVA_EXPECT_FWD(split_zone(str));
    SILVA_EXPECT(tp_str.size() > 10 && tp_str[10] == '/',
                 MINOR,
                 "expected '<date>/<time-of-day>/<time-zone>', got '{}'",
                 str);
    const time_repr_t nanos = SILVA_EXPECT_FWD(time_point_naive_from_string(tp_str));
    return zoned_time_point_t::from_repr_and_zone(nanos, zone);
  }

  // zoned_date_t

  void zoned_date_t::to_string(string_t& out) const
  {
    date.to_string(out);
    out += '/';
    zone.to_string(out);
  }

  expected_t<zoned_date_t> zoned_date_t::from_string(const string_view_t str)
  {
    const auto [date_str, zone] = SILVA_EXPECT_FWD(split_zone(str));
    const date_t date           = SILVA_EXPECT_FWD(date_t::from_string(date_str));
    return zoned_date_t{.date = date, .zone = zone};
  }

  // zoned_time_of_day_t

  void zoned_time_of_day_t::to_string(string_t& out, const time_of_day_format_t format) const
  {
    time_of_day.to_string(out, format);
    out += '/';
    zone.to_string(out);
  }

  expected_t<zoned_time_of_day_t> zoned_time_of_day_t::from_string(const string_view_t str)
  {
    const auto [td_str, zone] = SILVA_EXPECT_FWD(split_zone(str));
    SILVA_EXPECT(td_str.contains('/') || !td_str.contains('.'),
                 MINOR,
                 "expected '<time-of-day>/<time-zone>', got '{}'",
                 str);
    const time_of_day_t td = SILVA_EXPECT_FWD(time_of_day_t::from_string(td_str));
    return zoned_time_of_day_t{.time_of_day = td, .zone = zone};
  }

  // time_parse_result_t

  namespace {
    expected_t<date_t> date_from_valid_civil(const date_civil_t& civil)
    {
      SILVA_EXPECT(civil.is_valid(), MINOR, "invalid date '{}'", civil);
      return date_t::from_civil(civil);
    }
  }

  expected_t<date_t> time_parse_result_t::as_date() const
  {
    SILVA_EXPECT(date_civil && !time_of_day_civil && !time_zone, MINOR, "expected only a date");
    return date_from_valid_civil(*date_civil);
  }

  expected_t<time_of_day_t> time_parse_result_t::as_time_of_day() const
  {
    SILVA_EXPECT(!date_civil && time_of_day_civil && !time_zone,
                 MINOR,
                 "expected only a time-of-day");
    return time_of_day_t::from_civil(*time_of_day_civil);
  }

  expected_t<time_point_t> time_parse_result_t::as_time_point() const
  {
    const zoned_time_point_t zoned = SILVA_EXPECT_FWD(as_zoned_time_point());
    return zoned.to_utc();
  }

  expected_t<time_zone_t> time_parse_result_t::as_time_zone() const
  {
    SILVA_EXPECT(!date_civil && !time_of_day_civil && time_zone,
                 MINOR,
                 "expected only a time-zone");
    return *time_zone;
  }

  expected_t<zoned_date_t> time_parse_result_t::as_zoned_date() const
  {
    SILVA_EXPECT(date_civil && !time_of_day_civil && time_zone,
                 MINOR,
                 "expected a date and a time-zone");
    const date_t date = SILVA_EXPECT_FWD(date_from_valid_civil(*date_civil));
    return zoned_date_t{.date = date, .zone = *time_zone};
  }

  expected_t<zoned_time_of_day_t> time_parse_result_t::as_zoned_time_of_day() const
  {
    SILVA_EXPECT(!date_civil && time_of_day_civil && time_zone,
                 MINOR,
                 "expected a time-of-day and a time-zone");
    const time_of_day_t td = SILVA_EXPECT_FWD(time_of_day_t::from_civil(*time_of_day_civil));
    return zoned_time_of_day_t{.time_of_day = td, .zone = *time_zone};
  }

  expected_t<zoned_time_point_t> time_parse_result_t::as_zoned_time_point() const
  {
    SILVA_EXPECT(date_civil && time_of_day_civil && time_zone,
                 MINOR,
                 "expected a date, a time-of-day, and a time-zone");
    const date_t dt         = SILVA_EXPECT_FWD(date_from_valid_civil(*date_civil));
    const time_of_day_t td  = SILVA_EXPECT_FWD(time_of_day_t::from_civil(*time_of_day_civil));
    const time_repr_t nanos = SILVA_EXPECT_FWD(time_point_naive_compose(dt, td));
    return zoned_time_point_t::from_repr_and_zone(nanos, *time_zone);
  }

  // pretty_write

  void pretty_write_impl(const time_zone_t& x, byte_sink_t* byte_sink)
  {
    string_t temp;
    x.to_string(temp);
    byte_sink->write_str(temp);
  }
  void pretty_write_impl(const zoned_time_point_t& x, byte_sink_t* byte_sink)
  {
    string_t temp;
    x.to_string(temp, time_of_day_format_t::ALWAYS_FULL);
    byte_sink->write_str(temp);
  }
  void pretty_write_impl(const zoned_date_t& x, byte_sink_t* byte_sink)
  {
    string_t temp;
    x.to_string(temp);
    byte_sink->write_str(temp);
  }
  void pretty_write_impl(const zoned_time_of_day_t& x, byte_sink_t* byte_sink)
  {
    string_t temp;
    x.to_string(temp, time_of_day_format_t::ALWAYS_FULL);
    byte_sink->write_str(temp);
  }
}
