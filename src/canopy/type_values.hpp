#pragma once

#include <type_traits>

namespace silva {
  template<typename T>
  struct type_t {
    using type = T;

    template<typename U, typename V>
    friend constexpr bool operator==(type_t<U>, type_t<V>) noexcept;
  };

  template<typename T>
  inline constexpr type_t<T> type_c{};
}

// IMPLEMENTATION

namespace silva {
  template<typename U, typename V>
  constexpr bool operator==(type_t<U>, type_t<V>) noexcept
  {
    return std::is_same_v<U, V>;
  }
}
