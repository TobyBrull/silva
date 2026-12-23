#include "time_zone.hpp"

#include "assert.hpp"

#include <cctype>

namespace silva {
  namespace {
    struct zone_code_t {
      string_view_t iata_code;
      string_view_t iana_name;
    };
    constexpr zone_code_t zone_codes[] = {
        {"NYC", "America/New_York"},
        {"LON", "Europe/London"},
        {"BJS", "Asia/Shanghai"},
        {"BER", "Europe/Berlin"},
    };

    time_delta_t to_time_delta(const std::chrono::nanoseconds x)
    {
      return time_delta_t::from_nanos(time_repr_t{x.count()});
    }

    expected_t<time_zone_t> zone_locate(const string_view_t iana_name)
    {
      try {
        const std::chrono::time_zone* zone = std::chrono::locate_zone(iana_name);
        if (zone->name().starts_with("Etc/")) {
          return time_zone_t{.zone =
                                 to_time_delta(zone->get_info(std::chrono::sys_seconds{}).offset)};
        }
        return time_zone_t{.zone = zone};
      }
      catch (const std::exception& e) {
        SILVA_EXPECT(false,
                     MINOR,
                     "could not find time-zone '{}': {}",
                     string_t{iana_name},
                     string_t{e.what()});
      }
    }

    time_zone_t zone_locate_or_abort(const string_view_t iana_name)
    {
      return SILVA_ASSERT_FWD(zone_locate(iana_name), "could not find time-zone '{}'", iana_name);
    }

    time_delta_t zone_utc_offset(const time_zone_t& zone, const time_point_t tp)
    {
      if (const auto* offset = std::get_if<time_delta_t>(&zone.zone)) {
        return *offset;
      }
      const std::chrono::sys_time<std::chrono::nanoseconds> sys{
          std::chrono::nanoseconds{tp.nanos_since_epoch.val}};
      const auto* iana_zone = std::get<const std::chrono::time_zone*>(zone.zone);
      return to_time_delta(
          iana_zone->get_info(std::chrono::floor<std::chrono::seconds>(sys)).offset);
    }

    expected_t<time_point_t> utc_from_local(const time_repr_t local_nanos,
                                            const time_delta_t offset)
    {
      time_repr_t retval;
      SILVA_EXPECT(!__builtin_sub_overflow(local_nanos.val, offset.nanos.val, &retval.val),
                   MINOR,
                   "time-point out of range");
      return time_point_t::from_nanos_since_epoch(retval);
    }

    void append_offset(string_t& out, const time_delta_t offset, const bool prefer_iana)
    {
      const time_repr_t offset_minutes{offset.nanos.val / ns_per_min.val};
      if (offset_minutes.val == 0) {
        out += prefer_iana ? "Etc/UTC" : "Z";
        return;
      }
      const time_repr_t h{offset_minutes.val / 60};
      if (prefer_iana && offset_minutes.val % 60 == 0 && -12 <= h.val && h.val <= 14) {
        // The sign in these names is inverted, i.e., "Etc/GMT-1" means "+01:00".
        out += fmt::format("Etc/GMT{:+}", -h.val);
        return;
      }
      const time_repr_t abs_offset{std::abs(offset_minutes.val)};
      out += fmt::format("{}{:02}:{:02}",
                         offset_minutes.val < 0 ? '-' : '+',
                         abs_offset.val / 60,
                         abs_offset.val % 60);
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
      const std::chrono::hours h{(str[1] - '0') * 10 + (str[2] - '0')};
      const std::chrono::minutes m{(str[4] - '0') * 10 + (str[5] - '0')};
      SILVA_EXPECT(h < std::chrono::hours{24} && m < std::chrono::minutes{60},
                   MINOR,
                   "invalid time-zone offset '{}'",
                   str);
      return to_time_delta(str[0] == '-' ? -(h + m) : h + m);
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
    if (str == "Z") {
      return time_zone_t{.zone = time_delta_t{}};
    }
    if (str.starts_with('+') || str.starts_with('-')) {
      return time_zone_t{.zone = SILVA_EXPECT_FWD(offset_from_string(str))};
    }
    for (const auto& [iata_code, iana_name]: zone_codes) {
      if (str == iata_code) {
        return zone_locate(iana_name);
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
    return *lhs_iana <=> *rhs_iana;
  }

  bool operator==(const time_zone_t& lhs, const time_zone_t& rhs)
  {
    return (lhs <=> rhs) == 0;
  }

  const time_zone_t time_zone_nyc = zone_locate_or_abort("America/New_York");
  const time_zone_t time_zone_lon = zone_locate_or_abort("Europe/London");
  const time_zone_t time_zone_bjs = zone_locate_or_abort("Asia/Shanghai");
  const time_zone_t time_zone_ber = zone_locate_or_abort("Europe/Berlin");

  // zoned_time_point_t

  expected_t<time_point_t> zoned_time_point_t::to_utc(const conversion_mode_t mode) const
  {
    if (const auto* offset = std::get_if<time_delta_t>(&zone.zone)) {
      return utc_from_local(repr, *offset);
    }
    const std::chrono::local_time<std::chrono::nanoseconds> local{
        std::chrono::nanoseconds{repr.val}};
    const auto* iana_zone = std::get<const std::chrono::time_zone*>(zone.zone);
    const std::chrono::local_info info =
        iana_zone->get_info(std::chrono::floor<std::chrono::seconds>(local));
    if (info.result != std::chrono::local_info::unique && mode == ERROR) {
      string_t str;
      to_string(str);
      SILVA_EXPECT(false,
                   MINOR,
                   "local time {} is {}",
                   std::move(str),
                   string_view_t{info.result == std::chrono::local_info::ambiguous
                                     ? "ambiguous"
                                     : "non-existent"});
    }
    if (info.result == std::chrono::local_info::nonexistent) {
      return time_point_t::from_nanos_since_epoch(
          time_repr_t{std::chrono::nanoseconds{info.first.end.time_since_epoch()}.count()});
    }
    const bool use_second = info.result == std::chrono::local_info::ambiguous && mode == LATEST;
    return utc_from_local(repr, to_time_delta(use_second ? info.second.offset : info.first.offset));
  }

  expected_t<zoned_time_point_t> zoned_time_point_t::from_utc(const time_point_t tp,
                                                              const time_zone_t zone)
  {
    const time_delta_t offset = zone_utc_offset(zone, tp);
    time_repr_t nanos;
    SILVA_EXPECT(!__builtin_add_overflow(tp.nanos_since_epoch.val, offset.nanos.val, &nanos.val),
                 MINOR,
                 "time-point out of range");
    return zoned_time_point_t{nanos, zone};
  }

  expected_t<zoned_time_point_t> zoned_time_point_t::from_repr_and_zone(const time_repr_t nanos,
                                                                        const time_zone_t zone)
  {
    return zoned_time_point_t{nanos, zone};
  }

  void zoned_time_point_t::to_string(string_t& out,
                                     const time_of_day_format_t format,
                                     const bool prefer_iana) const
  {
    time_point_naive_to_string(out, repr, format);
    out += '/';
    zone.to_string(out, prefer_iana);
  }

  expected_t<zoned_time_point_t> zoned_time_point_t::from_string(const string_view_t str)
  {
    const auto result = SILVA_EXPECT_FWD(time_parse_result_t::from_string(str));
    return result.as_zoned_time_point();
  }

  zoned_time_point_t::zoned_time_point_t(const time_repr_t nanos, const time_zone_t zone)
    : repr(nanos), zone(zone)
  {
  }

  // zoned_date_t

  void zoned_date_t::to_string(string_t& out, const bool prefer_iana) const
  {
    date.to_string(out);
    out += '/';
    zone.to_string(out, prefer_iana);
  }

  expected_t<zoned_date_t> zoned_date_t::from_string(const string_view_t str)
  {
    const auto result = SILVA_EXPECT_FWD(time_parse_result_t::from_string(str));
    return result.as_zoned_date();
  }

  // zoned_time_of_day_t

  void zoned_time_of_day_t::to_string(string_t& out,
                                      const time_of_day_format_t format,
                                      const bool prefer_iana) const
  {
    time_of_day.to_string(out, format);
    out += '/';
    zone.to_string(out, prefer_iana);
  }

  expected_t<zoned_time_of_day_t> zoned_time_of_day_t::from_string(const string_view_t str)
  {
    const auto result = SILVA_EXPECT_FWD(time_parse_result_t::from_string(str));
    return result.as_zoned_time_of_day();
  }

  // time_parse_result_t

  expected_t<time_parse_result_t> time_parse_result_t::from_string(const string_view_t str)
  {
    time_parse_result_t retval;
    if (!is_digit(str, 0)) {
      retval.time_zone = SILVA_EXPECT_FWD(time_zone_t::from_string(str));
      return retval;
    }

    string_view_t rest = str;
    bool iso           = false;
    if (str.size() > 4 && str[4] == '-') {
      retval.date_civil = SILVA_EXPECT_FWD(date_civil_t::from_string(str.substr(0, 10)));
      rest.remove_prefix(10);
      if (rest.empty()) {
        return retval;
      }
      iso = rest[0] == 'T' || rest[0] == ' ';
      SILVA_EXPECT(iso || rest[0] == '/',
                   MINOR,
                   "expected '/', 'T', or ' ' after date in '{}'",
                   str);
      rest.remove_prefix(1);
      if (!iso && !is_digit(rest, 0)) {
        retval.time_zone = SILVA_EXPECT_FWD(time_zone_t::from_string(rest));
        return retval;
      }
    }

    size_t zone_pos = rest.find_first_of(iso ? "Z+-" : "/");
    while (!iso && zone_pos != string_view_t::npos && is_digit(rest, zone_pos + 1)) {
      zone_pos = rest.find('/', zone_pos + 1);
    }
    const bool has_zone                 = zone_pos != string_view_t::npos;
    const string_view_t time_of_day_str = rest.substr(0, zone_pos);

    const bool is_lone_time_of_day = !retval.date_civil && !has_zone;
    if (!is_lone_time_of_day) {
      const bool format_ok = iso
          ? !time_of_day_str.contains('/')
          : (time_of_day_str.contains('/') || !time_of_day_str.contains('.'));
      SILVA_EXPECT(format_ok, MINOR, "mixed silva and iso format in '{}'", str);
    }
    retval.time_of_day_civil = SILVA_EXPECT_FWD(time_of_day_civil_t::from_string(time_of_day_str));

    if (has_zone) {
      const string_view_t zone_str = rest.substr(iso ? zone_pos : zone_pos + 1);
      SILVA_EXPECT(!iso || zone_str == "Z" || zone_str[0] == '+' || zone_str[0] == '-',
                   MINOR,
                   "expected 'Z' or '+HH:MM' at end of ISO 8601 string '{}'",
                   str);
      retval.time_zone = SILVA_EXPECT_FWD(time_zone_t::from_string(zone_str));
    }
    return retval;
  }

  namespace {
    expected_t<date_t> date_from_valid_civil(const date_civil_t& civil)
    {
      SILVA_EXPECT(civil.is_valid(), MINOR, "invalid date '{}'", civil);
      return date_t::from_civil(civil);
    }

    expected_t<time_of_day_t> time_of_day_from_valid_civil(const time_of_day_civil_t& civil)
    {
      SILVA_EXPECT(civil.is_valid(), MINOR, "invalid time-of-day '{}'", civil);
      return time_of_day_t::from_civil(civil);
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
    return time_of_day_from_valid_civil(*time_of_day_civil);
  }

  expected_t<time_point_t> time_parse_result_t::as_time_point() const
  {
    SILVA_EXPECT(date_civil && time_of_day_civil && time_zone &&
                     std::holds_alternative<time_delta_t>(time_zone->zone),
                 MINOR,
                 "expected a date, a time-of-day, and 'Z' or a fixed offset as time-zone");
    const date_t dt         = SILVA_EXPECT_FWD(date_from_valid_civil(*date_civil));
    const time_of_day_t td  = SILVA_EXPECT_FWD(time_of_day_from_valid_civil(*time_of_day_civil));
    const time_repr_t nanos = SILVA_EXPECT_FWD(time_point_naive_compose(dt, td));
    return utc_from_local(nanos, std::get<time_delta_t>(time_zone->zone));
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
    const time_of_day_t td = SILVA_EXPECT_FWD(time_of_day_from_valid_civil(*time_of_day_civil));
    return zoned_time_of_day_t{.time_of_day = td, .zone = *time_zone};
  }

  expected_t<zoned_time_point_t> time_parse_result_t::as_zoned_time_point() const
  {
    SILVA_EXPECT(date_civil && time_of_day_civil && time_zone,
                 MINOR,
                 "expected a date, a time-of-day, and a time-zone");
    const date_t dt         = SILVA_EXPECT_FWD(date_from_valid_civil(*date_civil));
    const time_of_day_t td  = SILVA_EXPECT_FWD(time_of_day_from_valid_civil(*time_of_day_civil));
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
