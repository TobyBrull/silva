#pragma once

namespace silva {
#define SILVA_TYPE_SAFE_WRAPPER(name_t, wrapped_t)                       \
  struct name_t {                                                        \
    wrapped_t val = 0;                                                   \
    bool is_valid() const { return *this != name_t{}; }                  \
    friend auto operator<=>(name_t, name_t) = default;                   \
    friend hash_value_t hash_impl(name_t x) { return hash_impl(x.val); } \
  };
}
