#pragma once

#include "customization_point.hpp"

namespace silva {
  struct mem_layout_t {
    size_t alignment = 0;
    size_t _sizeof   = 0;
  };
  struct get_mem_layout_t : public customization_point_t<mem_layout_t(const void*)> {
    template<typename T>
    constexpr mem_layout_t operator()(const T&) const;
  };
  inline constexpr get_mem_layout_t get_mem_layout;

  struct move_ctor_t : public customization_point_t<void(void*, byte_t*)> {
    template<typename T>
    constexpr void operator()(T& src, byte_t* tgt) const;
  };
  inline constexpr move_ctor_t move_ctor;

  struct dtor_t : public customization_point_t<void(void*)> {
    template<typename T>
    constexpr void operator()(T&) const;
  };
  inline constexpr dtor_t dtor;
}

// IMPLEMENTATION

namespace silva {
  template<typename T>
  constexpr mem_layout_t get_mem_layout_t::operator()(const T&) const
  {
    return mem_layout_t{
        .alignment = alignof(T),
        ._sizeof   = sizeof(T),
    };
  }

  template<typename T>
  constexpr void move_ctor_t::operator()(T& src, byte_t* tgt) const
  {
    new (tgt) T(std::move(src));
  }

  template<typename T>
  constexpr void dtor_t::operator()(T& tgt) const
  {
    tgt.~T();
  }
}
