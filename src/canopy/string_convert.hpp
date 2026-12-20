#pragma once

#include "enum.hpp"
#include "expected.hpp"
#include "string_or_view.hpp"
#include "time.hpp"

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

  // Converts a string matching the Seed "number" rule (with an optional sign) into a value of type
  // T.
  template<typename T>
    requires(std::is_arithmetic_v<T> && !std::same_as<T, bool>)
  expected_t<T> string_to_number(string_view_t);

  template<typename T>
  expected_t<T> string_to(string_view_t);
}

// IMPLEMENTATION

namespace silva {
  template<typename T>
    requires(std::is_arithmetic_v<T> && !std::same_as<T, bool>)
  expected_t<T> string_to_number(const string_view_t text)
  {
    string_t buffer;
    buffer.reserve(text.size());
    for (const char c: text) {
      if (c != '_') {
        buffer.push_back(c);
      }
    }
    string_view_t sv = buffer;
    bool negative    = false;
    if (!sv.empty() && (sv.front() == '+' || sv.front() == '-')) {
      negative = (sv.front() == '-');
      sv.remove_prefix(1);
    }
    int base = 10;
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

    if constexpr (std::is_floating_point_v<T>) {
      if (base == 10) {
        T value{};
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
    if constexpr (std::is_floating_point_v<T>) {
      const T value = static_cast<T>(magnitude);
      return negative ? -value : value;
    }
    else {
      if (!negative || magnitude == 0) {
        SILVA_EXPECT(std::in_range<T>(magnitude), MINOR, "integer '{}' out of range", text);
        return static_cast<T>(magnitude);
      }
      SILVA_EXPECT(std::is_signed_v<T>, MINOR, "negative integer '{}' for unsigned type", text);
      using unsigned_t = std::make_unsigned_t<T>;
      const uint64_t max_negative_magnitude =
          static_cast<uint64_t>(static_cast<unsigned_t>(std::numeric_limits<T>::max())) + 1;
      SILVA_EXPECT(magnitude <= max_negative_magnitude, MINOR, "integer '{}' out of range", text);
      return static_cast<T>(uint64_t{0} - magnitude);
    }
  }

  template<typename T>
  expected_t<T> string_to(string_view_t value)
  {
    if constexpr (std::same_as<bool, T>) {
      if (value == "true") {
        return true;
      }
      else if (value == "false") {
        return false;
      }
      else {
        SILVA_EXPECT(false, MINOR, "could not convert string '{}' to bool", value);
      }
    }
    else if constexpr (std::is_arithmetic_v<T>) {
      return string_to_number<T>(value);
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
      static_assert(false, "Unsupported type in silva::convert_to");
    }
    std::unreachable();
  }
}
