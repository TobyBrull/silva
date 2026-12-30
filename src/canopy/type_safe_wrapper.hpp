#pragma once

#include "hash.hpp"

namespace silva {
#define SILVA_TYPE_SAFE_WRAPPER(NAME_T, WRAPPED_T, DEFAULT_VAL)          \
  struct NAME_T {                                                        \
    using wrapped_t                         = WRAPPED_T;                 \
    WRAPPED_T val                           = DEFAULT_VAL;               \
    friend auto operator<=>(NAME_T, NAME_T) = default;                   \
    friend hash_value_t hash_impl(NAME_T x) { return hash_impl(x.val); } \
  };
}
