#pragma once

#include "types.hpp"

namespace silva {
  template<typename Signature>
  struct customization_point_t {
    using signature_t = Signature;

    template<typename T>
    function_t<Signature> function(this auto&& self);

    template<typename T>
    Signature* function_ptr(this auto&& self);
  };

  template<typename T>
  concept customization_point_c = std::is_empty_v<T> && std::is_trivial_v<T> && requires(T x) {
    { x.template function<int>() };
    { x.template function_ptr<int>() };
  };
}

// IMPLEMENTATION

namespace silva {
  template<typename Signature>
  template<typename T>
  function_t<Signature> customization_point_t<Signature>::function(this auto&& self)
  {
    return self.template function_ptr<T>();
  }

  template<typename Signature>
  template<typename T>
  Signature* customization_point_t<Signature>::function_ptr(this auto&& self)
  {
    using Derived = std::remove_cvref_t<decltype(self)>;
    static_assert(std::is_empty_v<Derived>);
    static_assert(std::is_trivially_default_constructible_v<Derived>);
    static_assert(std::is_trivially_copyable_v<Derived>);
    // Void is "void" or "const void", depending on the first parameter of Signature.
    return []<typename R, typename Void, typename... Args>(
               std::type_identity<R(Void*, Args...)>) -> Signature* {
      using Target = std::conditional_t<std::is_const_v<Void>, const T, T>;
      return [](Void* ptr, Args... args) -> R {
        return Derived{}(*static_cast<Target*>(ptr), std::forward<Args>(args)...);
      };
    }(std::type_identity<Signature>{});
  }
}
