#pragma once

#include "enum.hpp"
#include "expected.hpp"
#include "string_or_view.hpp"
#include "time_zone.hpp"

#include <charconv>
#include <utility>

namespace silva {
  void string_append_escaped(string_t& output_buffer, string_view_t unescaped_string);
  expected_t<void> string_append_unescaped(string_t& output_buffer, string_view_t escaped_string);

  bool string_escape_is_trivial(string_view_t unescaped_string);
  bool string_unescape_is_trivial(string_view_t escaped_string);

  string_t string_escaped(string_view_t unescaped_string);
  expected_t<string_t> string_unescaped(string_view_t escaped_string);
  expected_t<string_t> string_unescaped_quoted(string_view_t quoted_escaped_string);

  string_or_view_t string_or_view_escaped(string_view_t unescaped_string);
  expected_t<string_or_view_t> string_or_view_unescaped(string_view_t escaped_string);

  // The following functions correspond to the rules starting at "scalarLiteralSigned" in file
  // seed.globals.hpp.

  expected_t<none_t> string_to_none(string_view_t);
  expected_t<bool> string_to_boolean(string_view_t);
  template<typename I>
    requires(std::is_arithmetic_v<I> && !std::same_as<I, bool>)
  expected_t<I> string_to_number(string_view_t);
  expected_t<string_t> string_to_string(string_view_t);

  expected_t<date_t> string_to_date(string_view_t);
  expected_t<time_of_day_t> string_to_time_of_day(string_view_t);
  expected_t<time_delta_t> string_to_time_delta(string_view_t);
  expected_t<time_point_t> string_to_time_point(string_view_t);
  expected_t<time_zone_t> string_to_time_zone(string_view_t);
  expected_t<zoned_time_point_t> string_to_zoned_time_point(string_view_t);
  expected_t<zoned_date_t> string_to_zoned_date(string_view_t);
  expected_t<zoned_time_of_day_t> string_to_zoned_time_of_day(string_view_t);

  template<typename T>
  expected_t<T> string_to(string_view_t);
}

// IMPLEMENTATION

namespace silva {
  namespace impl {
    // Length of the longest prefix that matches the Seed "number.unsigned" rule (zero if none).
    index_t number_unsigned_prefix_length(string_view_t);
  }

  template<typename I>
    requires(std::is_arithmetic_v<I> && !std::same_as<I, bool>)
  expected_t<I> string_to_number(const string_view_t text)
  {
    string_view_t unsigned_text = text;
    const bool negative         = text.starts_with('-');
    if (negative || text.starts_with('+')) {
      unsigned_text.remove_prefix(1);
    }
    SILVA_EXPECT(!unsigned_text.empty() &&
                     impl::number_unsigned_prefix_length(unsigned_text) ==
                         index_t(unsigned_text.size()),
                 MINOR,
                 "'{}' is not a number",
                 text);
    string_t buffer;
    buffer.reserve(unsigned_text.size());
    for (const char c: unsigned_text) {
      if (c != '_') {
        buffer.push_back(c);
      }
    }
    string_view_t sv = buffer;
    int base         = 10;
    if (sv.size() >= 2 && sv[0] == '0') {
      if (sv[1] == 'b') {
        base = 2;
      }
      else if (sv[1] == 'o') {
        base = 8;
      }
      else if (sv[1] == 'x') {
        base = 16;
      }
      if (base != 10) {
        sv.remove_prefix(2);
      }
    }
    const char* const sv_end = sv.data() + sv.size();

    if constexpr (std::is_floating_point_v<I>) {
      if (base == 10) {
        I value{};
        const auto [ptr, ec] = std::from_chars(sv.data(), sv_end, value);
        SILVA_EXPECT(!sv.empty() && ec == std::errc{} && ptr == sv_end,
                     MINOR,
                     "could not convert '{}' to floating point number",
                     text);
        return negative ? -value : value;
      }
    }

    uint64_t magnitude   = 0;
    const auto [ptr, ec] = std::from_chars(sv.data(), sv_end, magnitude, base);
    SILVA_EXPECT(!sv.empty() && ec == std::errc{} && ptr == sv_end,
                 MINOR,
                 "could not convert '{}' to integer",
                 text);
    if constexpr (std::is_floating_point_v<I>) {
      const I value = static_cast<I>(magnitude);
      return negative ? -value : value;
    }
    else {
      if (!negative || magnitude == 0) {
        SILVA_EXPECT(std::in_range<I>(magnitude), MINOR, "integer '{}' out of range", text);
        return static_cast<I>(magnitude);
      }
      SILVA_EXPECT(std::is_signed_v<I>, MINOR, "negative integer '{}' for unsigned type", text);
      using unsigned_t = std::make_unsigned_t<I>;
      const uint64_t max_negative_magnitude =
          static_cast<uint64_t>(static_cast<unsigned_t>(std::numeric_limits<I>::max())) + 1;
      SILVA_EXPECT(magnitude <= max_negative_magnitude, MINOR, "integer '{}' out of range", text);
      return static_cast<I>(uint64_t{0} - magnitude);
    }
  }

  template<typename T>
  expected_t<T> string_to(string_view_t value)
  {
    if constexpr (std::same_as<none_t, T>) {
      return string_to_none(value);
    }
    else if constexpr (std::same_as<bool, T>) {
      return string_to_boolean(value);
    }
    else if constexpr (std::is_arithmetic_v<T>) {
      return string_to_number<T>(value);
    }
    else if constexpr (std::same_as<string_t, T>) {
      return string_to_string(value);
    }
    else if constexpr (std::same_as<date_t, T>) {
      return string_to_date(value);
    }
    else if constexpr (std::same_as<time_of_day_t, T>) {
      return string_to_time_of_day(value);
    }
    else if constexpr (std::same_as<time_delta_t, T>) {
      return string_to_time_delta(value);
    }
    else if constexpr (std::same_as<time_point_t, T>) {
      return string_to_time_point(value);
    }
    else if constexpr (std::same_as<time_zone_t, T>) {
      return string_to_time_zone(value);
    }
    else if constexpr (std::same_as<zoned_time_point_t, T>) {
      return string_to_zoned_time_point(value);
    }
    else if constexpr (std::same_as<zoned_date_t, T>) {
      return string_to_zoned_date(value);
    }
    else if constexpr (std::same_as<zoned_time_of_day_t, T>) {
      return string_to_zoned_time_of_day(value);
    }
    else if constexpr (std::is_enum_v<T>) {
      const auto& hm = enum_hashmap_from_string<T>();
      const auto it  = hm.find(value);
      SILVA_EXPECT(it != hm.end(),
                   MINOR,
                   "could not convert string '{}' to enum of type '{}'",
                   value,
                   rfl::type_name_t<T>().name());
      return it->second;
    }
    else {
      static_assert(false, "Unsupported type in silva::string_to");
    }
  }
}
