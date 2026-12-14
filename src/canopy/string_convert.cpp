#include "string_convert.hpp"

namespace silva {
  void string_append_escaped(string_t& obuf, const string_view_t unescaped_string)
  {
    for (const char c: unescaped_string) {
      switch (c) {
        case '\n':
          obuf += "\\n";
          break;
        case '\r':
          obuf += "\\r";
          break;
        case '\\':
          obuf += "\\\\";
          break;
        case '\"':
          obuf += "\\\"";
          break;
        default:
          obuf += c;
          break;
      }
    }
  }

  bool string_escape_is_trivial(const string_view_t unescaped_string)
  {
    for (const char c: unescaped_string) {
      switch (c) {
        case '\n':
          return false;
        case '\r':
          return false;
        case '\\':
          return false;
        case '\"':
          return false;
        default:
          break;
      }
    }
    return true;
  }

  expected_t<void> string_append_unescaped(string_t& obuf, const string_view_t escaped_string)
  {
    for (size_t i = 0; i < escaped_string.size(); ++i) {
      if (escaped_string[i] != '\\') {
        obuf += escaped_string[i];
        continue;
      }
      SILVA_EXPECT(i + 1 < escaped_string.size(), MINOR, "trailing backslash in string");
      ++i;
      switch (escaped_string[i]) {
        case 'n':
          obuf += '\n';
          break;
        case 'r':
          obuf += '\r';
          break;
        case '\\':
          obuf += '\\';
          break;
        case '\"':
          obuf += '\"';
          break;
        case '\'':
          obuf += '\'';
          break;
        default:
          SILVA_EXPECT(false, MINOR, "unknown escape sequence '\\{}'", escaped_string[i]);
      }
    }
    return {};
  }

  bool string_unescape_is_trivial(const string_view_t escaped_string)
  {
    return escaped_string.find('\\') == string_view_t::npos;
  }

  string_t string_escaped(string_view_t unescaped_string)
  {
    string_t retval;
    string_append_escaped(retval, unescaped_string);
    return retval;
  }

  expected_t<string_t> string_unescaped(const string_view_t escaped_string)
  {
    string_t retval;
    SILVA_EXPECT_FWD(string_append_unescaped(retval, escaped_string));
    return retval;
  }

  expected_t<string_t> string_unescaped_quoted(const string_view_t quoted_escaped_string)
  {
    const string_view_t s = quoted_escaped_string;
    SILVA_EXPECT(s.size() >= 2, MINOR);
    SILVA_EXPECT((s.front() == '\'' && s.back() == '\'') || (s.front() == '"' && s.back() == '"'),
                 MINOR);
    return string_unescaped(s.substr(1, s.size() - 2));
  }

  string_or_view_t string_or_view_escaped(const string_view_t unescaped_string)
  {
    if (string_escape_is_trivial(unescaped_string)) {
      return string_or_view_t(unescaped_string);
    }
    else {
      return string_or_view_t(string_escaped(unescaped_string));
    }
  }

  expected_t<string_or_view_t> string_or_view_unescaped(const string_view_t escaped_string)
  {
    if (string_unescape_is_trivial(escaped_string)) {
      return string_or_view_t(escaped_string);
    }
    else {
      return string_or_view_t(SILVA_EXPECT_FWD(string_unescaped(escaped_string)));
    }
  }

  expected_t<none_t> string_to_none(const string_view_t text)
  {
    SILVA_EXPECT(text == "none", MINOR, "could not convert string '{}' to none", text);
    return none;
  }

  expected_t<bool> string_to_boolean(const string_view_t text)
  {
    if (text == "true") {
      return true;
    }
    else if (text == "false") {
      return false;
    }
    else {
      SILVA_EXPECT(false, MINOR, "could not convert string '{}' to bool", text);
    }
  }

  index_t impl::number_unsigned_prefix_length(const string_view_t text)
  {
    const auto is_digit = [&](const size_t pos) {
      if (pos >= text.size()) {
        return false;
      }
      const char c = text[pos];
      return '0' <= c && c <= '9';
    };
    const auto is_alnum = [&](const size_t pos) {
      if (pos >= text.size()) {
        return false;
      }
      const char c = text[pos];
      return ('0' <= c && c <= '9') || ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z');
    };
    const auto is_grouping = [&](const size_t pos) {
      return pos < text.size() && text[pos] == '_';
    };
    const auto skip_decimal = [&](size_t pos) {
      while (is_digit(pos) || is_grouping(pos)) {
        pos += 1;
      }
      return pos;
    };

    if (text.starts_with("inf") || text.starts_with("nan")) {
      return is_alnum(3) || is_grouping(3) ? 0 : 3;
    }
    if (text.starts_with("0b") || text.starts_with("0o")) {
      return skip_decimal(2);
    }
    if (text.starts_with("0x")) {
      size_t pos = 2;
      while (is_alnum(pos) || is_grouping(pos)) {
        pos += 1;
      }
      return pos;
    }
    if (!is_digit(0)) {
      return 0;
    }
    size_t pos = skip_decimal(0);
    if (pos < text.size() && text[pos] == '.') {
      if (!is_digit(pos + 1)) {
        return 0;
      }
      pos = skip_decimal(pos + 1);
    }
    if (pos < text.size() && text[pos] == 'e') {
      pos += 1;
      if (pos < text.size() && (text[pos] == '+' || text[pos] == '-')) {
        pos += 1;
      }
      if (!is_digit(pos)) {
        return 0;
      }
      pos = skip_decimal(pos);
    }
    return pos;
  }

  expected_t<string_t> string_to_string(const string_view_t text)
  {
    constexpr string_view_t pilcrow = "¶";
    if (!text.starts_with(pilcrow)) {
      return string_unescaped_quoted(text);
    }
    string_t retval;
    string_view_t rest = text;
    bool is_first_line = true;
    while (true) {
      const size_t eol         = rest.find('\n');
      string_view_t line       = rest.substr(0, eol);
      const size_t line_offset = line.find(pilcrow);
      SILVA_EXPECT(line_offset != string_view_t::npos,
                   MINOR,
                   "multi-line string line does not contain '{}' in '{}'",
                   pilcrow,
                   text);
      if (!is_first_line) {
        retval += '\n';
      }
      is_first_line = false;
      retval += line.substr(line_offset + pilcrow.size());
      if (eol == string_view_t::npos) {
        break;
      }
      rest = rest.substr(eol + 1);
    }
    return retval;
  }

  expected_t<date_t> string_to_date(const string_view_t text)
  {
    return date_t::from_string(text);
  }

  expected_t<time_of_day_t> string_to_time_of_day(const string_view_t text)
  {
    return time_of_day_t::from_string(text);
  }

  expected_t<time_delta_t> string_to_time_delta(const string_view_t text)
  {
    return time_delta_t::from_string(text);
  }

  expected_t<time_point_t> string_to_time_point(const string_view_t text)
  {
    return time_point_t::from_string(text);
  }

  expected_t<time_zone_t> string_to_time_zone(const string_view_t text)
  {
    return time_zone_t::from_string(text);
  }

  expected_t<zoned_time_point_t> string_to_zoned_time_point(const string_view_t text)
  {
    return zoned_time_point_t::from_string(text);
  }

  expected_t<zoned_date_t> string_to_zoned_date(const string_view_t text)
  {
    return zoned_date_t::from_string(text);
  }

  expected_t<zoned_time_of_day_t> string_to_zoned_time_of_day(const string_view_t text)
  {
    return zoned_time_of_day_t::from_string(text);
  }
}
