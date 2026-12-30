#pragma once

#include "type_safe_wrapper.hpp"

namespace silva {

  // Byte offset of an item in an array_any_t.
  SILVA_TYPE_SAFE_WRAPPER(array_variant_index_t, index_t, 0);

  template<typename T>
  class array_variant_ref_t {
    array_variant_index_t idx;

   public:
  };

  template<typename... Ts>
  class array_variant_t {
    byte_t* _buffer        = nullptr;
    index_t _byte_size     = 0;
    index_t _byte_capacity = 0;
    index_t _size          = 0;

   public:
  };

}
