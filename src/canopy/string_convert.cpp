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
}
