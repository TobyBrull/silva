#pragma once

#include "canopy/expected.hpp"
#include "canopy/type_safe_wrapper.hpp"
#include "syntax/syntax_farm.hpp"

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
    ieee_f64_t,
    ieee_f32_t,
  };

  SILVA_TYPE_SAFE_WRAPPER(vreg_value_t, uint64_t, 0);

  struct vreg_t {
    vreg_type_t type = vreg_type_t::none;
    vreg_value_t value;
  };

  struct vreg_param_t {
    vreg_type_t vreg_type = vreg_type_t::none;
    token_id_t name;
  };

  template<typename T>
  vreg_value_t vreg_encode_value(T);

  template<typename T>
  T vreg_decode_value(vreg_value_t);

  template<typename F>
  std::invoke_result_t<F, std::type_identity<bool>> visit_type(vreg_type_t, F&&);
}

// IMPLEMENTATION

namespace silva::fir {
  template<typename T>
  vreg_value_t vreg_encode_value(const T x)
  {
    static_assert(sizeof(T) <= sizeof(uint64_t));
    vreg_value_t retval;
    std::memcpy(&retval.val, &x, sizeof(T));
    return retval;
  }

  template<typename T>
  T vreg_decode_value(const vreg_value_t x)
  {
    static_assert(sizeof(T) <= sizeof(uint64_t));
    T retval;
    std::memcpy(&retval, &x.val, sizeof(T));
    return retval;
  }

  template<typename F>
  std::invoke_result_t<F, std::type_identity<bool>> visit_type(const vreg_type_t type, F&& f)
  {
    switch (type) {
      case vreg_type_t::bool_t:
        return f(std::type_identity<bool>{});
      case vreg_type_t::ptr_t:
        return f(std::type_identity<uint64_t>{});
      case vreg_type_t::ptrdiff_t:
        return f(std::type_identity<int64_t>{});
      case vreg_type_t::u64_t:
        return f(std::type_identity<uint64_t>{});
      case vreg_type_t::u32_t:
        return f(std::type_identity<uint32_t>{});
      case vreg_type_t::u16_t:
        return f(std::type_identity<uint16_t>{});
      case vreg_type_t::u8_t:
        return f(std::type_identity<uint8_t>{});
      case vreg_type_t::i64_t:
        return f(std::type_identity<int64_t>{});
      case vreg_type_t::i32_t:
        return f(std::type_identity<int32_t>{});
      case vreg_type_t::i16_t:
        return f(std::type_identity<int16_t>{});
      case vreg_type_t::i8_t:
        return f(std::type_identity<int8_t>{});
      case vreg_type_t::f64_t:
      case vreg_type_t::ieee_f64_t:
        return f(std::type_identity<double>{});
      case vreg_type_t::f32_t:
      case vreg_type_t::ieee_f32_t:
        return f(std::type_identity<float>{});
      case vreg_type_t::none:
        break;
    }
    SILVA_EXPECT(false, MINOR, "invalid vreg type {}", std::to_underlying(type));
    return {};
  }
}
