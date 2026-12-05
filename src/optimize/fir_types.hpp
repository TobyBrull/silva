#pragma once

namespace silva::fir {
  enum class vreg_type_t {
    none = 0,
    bool_t,
    ptr_t,
    ptrdiff_t,
    u64_t,
    u32_t,
    u16_t,
    u8_t,
    i64_t,
    i32_t,
    i16_t,
    i8_t,
    f64_t,
    f32_t,
  };
}
