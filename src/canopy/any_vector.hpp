#pragma once

#include "array.hpp"
#include "assert.hpp"
#include "bit.hpp"
#include "hash.hpp"
#include "iterator_facade.hpp"
#include "memory.hpp"
#include "misc.hpp"

#include <atomic>
#include <type_traits>
#include <utility>

namespace silva {

  class any_vector_index_t {
    template<index_t Alignment, typename... Fs>
    friend struct any_vector_t;
    index_t byte_index = 0;
    explicit any_vector_index_t(index_t byte_index) : byte_index(byte_index) {}

   public:
    any_vector_index_t() = default;

    friend auto operator<=>(const any_vector_index_t&, const any_vector_index_t&) = default;
    friend hash_value_t hash_impl(const any_vector_index_t& x);
  };

  // Each item in an any_vector_t is aligned to Alignment, and consists of
  //  * Alignment / 2 bytes: total size of the item (including the header).
  //  * Alignment / 2 bytes: index of the contained type.
  //  * in-place constructed payload.

  template<index_t Alignment, typename... Fs>
  class any_vector_t {
    index_t _chunk_byte_capacity = 0;

    using all_fs_t = tuple_t<get_mem_layout_t, move_ctor_t, dtor_t, Fs...>;
    array_t<tuple_t<get_mem_layout_t::signature_t*,
                    move_ctor_t::signature_t*,
                    dtor_t::signature_t*,
                    typename Fs::signature_t*...>>
        _type_funcs;

    inline static std::atomic<index_t> _next_type_id = 0;
    template<typename T>
    static index_t type_id();
    array_t<index_t> _type_id_to_index; // -1 for types that are not registered.
    template<typename T>
    index_t type_index_of();

    static_assert(std::has_single_bit(static_cast<uint32_t>(Alignment))); // power of 2
    static_assert(2 <= Alignment && Alignment <= 16);

    using header_field_t = std::conditional_t<
        Alignment == 2,
        uint8_t,
        std::conditional_t<Alignment == 4,
                           uint16_t,
                           std::conditional_t<Alignment == 8, uint32_t, uint64_t>>>;

    constexpr static size_t header_field_max = std::numeric_limits<header_field_t>::max();
    struct header_t {
      header_field_t item_size  = 0;
      header_field_t type_index = 0;
    };
    static_assert(sizeof(header_t) == Alignment);
    header_t header_at(any_vector_index_t) const;

    byte_t* _buffer        = nullptr;
    index_t _byte_size     = 0;
    index_t _byte_capacity = 0;
    index_t _size          = 0;

   public:
    constexpr static inline index_t alignment = Alignment;

    static_assert((customization_point_c<Fs> && ...));
    static_assert((!std::same_as<get_mem_layout_t, Fs> && ...));
    static_assert((!std::same_as<move_ctor_t, Fs> && ...));
    static_assert((!std::same_as<dtor_t, Fs> && ...));

    any_vector_t(index_t chunk_byte_capacity = 4 * 1'024);

    any_vector_t(any_vector_t&&);
    any_vector_t& operator=(any_vector_t&&);

    any_vector_t(const any_vector_t&)            = delete;
    any_vector_t& operator=(const any_vector_t&) = delete;

    ~any_vector_t();

    bool is_empty() const;
    index_t size() const;
    index_t byte_size() const;
    index_t byte_capacity() const;

    void clear();

    void resize_down_to(any_vector_index_t);

    void reserve_bytes(index_t);

    any_vector_index_t next_index() const;

    template<typename T>
    any_vector_index_t push_back(T&&);
    template<index_t N>
    any_vector_index_t push_back(const char (&x)[N]);

    template<typename T, typename... Args>
    any_vector_index_t emplace_back(Args&&...);

    template<typename F, typename... Args>
    auto apply(this auto&&, any_vector_index_t, F, Args&&...);

    struct index_iter_t : public iterator_facade_t {
      const any_vector_t* any_vector = nullptr;
      any_vector_index_t avi;

      any_vector_index_t dereference() const;
      void increment();
      friend auto operator<=>(const index_iter_t&, const index_iter_t&) = default;
    };
    auto index_range() const;
    index_iter_t index_iter_at(any_vector_index_t) const;
    index_iter_t index_iter_begin() const;
    index_iter_t index_iter_end() const;
  };
}

// IMPLEMENTATION

namespace silva {
  inline hash_value_t hash_impl(const any_vector_index_t& x)
  {
    return hash(x.byte_index);
  }

  template<index_t Alignment, typename... Fs>
  template<typename T>
  index_t any_vector_t<Alignment, Fs...>::type_id()
  {
    static const index_t retval = _next_type_id++;
    return retval;
  }

  template<index_t Alignment, typename... Fs>
  template<typename T>
  index_t any_vector_t<Alignment, Fs...>::type_index_of()
  {
    static_assert(alignof(T) <= alignment);
    const index_t tid = type_id<T>();
    if (tid >= _type_id_to_index.size()) {
      _type_id_to_index.resize(tid + 1, -1);
    }
    index_t& type_index = _type_id_to_index[tid];
    if (type_index < 0) {
      SILVA_ASSERT(static_cast<size_t>(_type_funcs.size()) <= header_field_max);
      _type_funcs.push_back(std::make_tuple(get_mem_layout.function_ptr<T>(),
                                            move_ctor.function_ptr<T>(),
                                            dtor.function_ptr<T>(),
                                            Fs{}.template function_ptr<T>()...));
      type_index = _type_funcs.size() - 1;
    }
    return type_index;
  }

  template<index_t Alignment, typename... Fs>
  any_vector_t<Alignment, Fs...>::header_t
  any_vector_t<Alignment, Fs...>::header_at(const any_vector_index_t avi) const
  {
    return bit_cast_ptr<header_t>(_buffer + avi.byte_index);
  }

  template<index_t Alignment, typename... Fs>
  any_vector_t<Alignment, Fs...>::any_vector_t(const index_t chunk_byte_capacity)
    : _chunk_byte_capacity(chunk_byte_capacity)
  {
  }

  template<index_t Alignment, typename... Fs>
  any_vector_t<Alignment, Fs...>::any_vector_t(any_vector_t&& other)
    : _chunk_byte_capacity(other._chunk_byte_capacity)
    , _type_funcs(std::move(other._type_funcs))
    , _type_id_to_index(std::move(other._type_id_to_index))
    , _buffer(std::exchange(other._buffer, nullptr))
    , _byte_size(std::exchange(other._byte_size, 0))
    , _byte_capacity(std::exchange(other._byte_capacity, 0))
    , _size(std::exchange(other._size, 0))
  {
  }

  template<index_t Alignment, typename... Fs>
  any_vector_t<Alignment, Fs...>& any_vector_t<Alignment, Fs...>::operator=(any_vector_t&& other)
  {
    if (this != &other) {
      clear();
      _chunk_byte_capacity = other._chunk_byte_capacity;
      _type_funcs          = std::move(other._type_funcs);
      _type_id_to_index    = std::move(other._type_id_to_index);
      _buffer              = std::exchange(other._buffer, nullptr);
      _byte_size           = std::exchange(other._byte_size, 0);
      _byte_capacity       = std::exchange(other._byte_capacity, 0);
      _size                = std::exchange(other._size, 0);
    }
    return *this;
  }

  template<index_t Alignment, typename... Fs>
  any_vector_t<Alignment, Fs...>::~any_vector_t()
  {
    clear();
  }

  template<index_t Alignment, typename... Fs>
  bool any_vector_t<Alignment, Fs...>::is_empty() const
  {
    return _size == 0;
  }

  template<index_t Alignment, typename... Fs>
  index_t any_vector_t<Alignment, Fs...>::size() const
  {
    return _size;
  }

  template<index_t Alignment, typename... Fs>
  index_t any_vector_t<Alignment, Fs...>::byte_size() const
  {
    return _byte_size;
  }

  template<index_t Alignment, typename... Fs>
  index_t any_vector_t<Alignment, Fs...>::byte_capacity() const
  {
    return _byte_capacity;
  }

  template<index_t Alignment, typename... Fs>
  void any_vector_t<Alignment, Fs...>::clear()
  {
    resize_down_to(any_vector_index_t{0});
    delete[] _buffer;
    _buffer        = nullptr;
    _byte_size     = 0;
    _byte_capacity = 0;
    _size          = 0;
  }

  template<index_t Alignment, typename... Fs>
  void any_vector_t<Alignment, Fs...>::resize_down_to(const any_vector_index_t avi)
  {
    const auto end = index_iter_end();
    index_t count  = 0;
    for (auto it = index_iter_at(avi); it != end; ++it) {
      apply(*it, dtor);
      count += 1;
    }
    _byte_size = avi.byte_index;
    _size -= count;
  }

  template<index_t Alignment, typename... Fs>
  void any_vector_t<Alignment, Fs...>::reserve_bytes(const index_t min_bytes)
  {
    const index_t new_byte_capacity =
        std::max(_byte_capacity, chunked_size(min_bytes, _chunk_byte_capacity));
    if (new_byte_capacity > _byte_capacity) {
      byte_t* new_buffer = new byte_t[new_byte_capacity];
      for (const auto avi: index_range()) {
        const header_t header = header_at(avi);
        bit_write_at<header_t>(new_buffer + avi.byte_index, header);
        apply(avi, move_ctor, new_buffer + avi.byte_index + Alignment);
      }
      const index_t old_size      = _size;
      const index_t old_byte_size = _byte_size;
      clear();
      _buffer        = new_buffer;
      _byte_size     = old_byte_size;
      _byte_capacity = new_byte_capacity;
      _size          = old_size;
    }
  }

  template<index_t Alignment, typename... Fs>
  any_vector_index_t any_vector_t<Alignment, Fs...>::next_index() const
  {
    return any_vector_index_t{_byte_size};
  }

  template<index_t Alignment, typename... Fs>
  template<typename T>
  any_vector_index_t any_vector_t<Alignment, Fs...>::push_back(T&& x)
  {
    return emplace_back<std::remove_cvref_t<T>>(std::forward<T>(x));
  }
  template<index_t Alignment, typename... Fs>
  template<index_t N>
  any_vector_index_t any_vector_t<Alignment, Fs...>::push_back(const char (&x)[N])
  {
    return emplace_back<string_view_t>(string_view_t{x});
  }

  template<index_t Alignment, typename... Fs>
  template<typename T, typename... Args>
  any_vector_index_t any_vector_t<Alignment, Fs...>::emplace_back(Args&&... args)
  {
    const any_vector_index_t retval = next_index();
    constexpr index_t item_size     = Alignment + chunked_size(sizeof(T), Alignment);
    static_assert(static_cast<size_t>(item_size) <= header_field_max);
    const header_t header{
        .item_size  = static_cast<header_field_t>(item_size),
        .type_index = static_cast<header_field_t>(type_index_of<T>()),
    };
    reserve_bytes(_byte_size + item_size);
    bit_write_at<header_t>(_buffer + retval.byte_index, header);
    std::construct_at<T>(reinterpret_cast<T*>(_buffer + retval.byte_index + Alignment),
                         std::forward<Args>(args)...);
    _byte_size += item_size;
    _size += 1;
    return retval;
  }

  template<index_t Alignment, typename... Fs>
  template<typename F, typename... Args>
  auto any_vector_t<Alignment, Fs...>::apply(this auto&& self,
                                             const any_vector_index_t avi,
                                             F,
                                             Args&&... args)
  {
    constexpr index_t F_index = []<typename... Gs>(std::type_identity<tuple_t<Gs...>>) {
      index_t retval = -1;
      index_t i      = 0;
      ((retval = std::same_as<Gs, F> ? i : retval, ++i), ...);
      return retval;
    }(std::type_identity<all_fs_t>{});
    static_assert(F_index >= 0);
    const header_t header = self.header_at(avi);
    const auto& type_func = self._type_funcs[header.type_index];
    return std::get<F_index>(type_func)(self._buffer + avi.byte_index + Alignment,
                                        std::forward<Args>(args)...);
  }

  template<index_t Alignment, typename... Fs>
  any_vector_index_t any_vector_t<Alignment, Fs...>::index_iter_t::dereference() const
  {
    return avi;
  }

  template<index_t Alignment, typename... Fs>
  void any_vector_t<Alignment, Fs...>::index_iter_t::increment()
  {
    avi.byte_index += any_vector->header_at(avi).item_size;
  }

  template<index_t Alignment, typename... Fs>
  auto any_vector_t<Alignment, Fs...>::index_range() const
  {
    return std::ranges::subrange<index_iter_t, index_iter_t>(index_iter_begin(), index_iter_end());
  }

  template<index_t Alignment, typename... Fs>
  any_vector_t<Alignment, Fs...>::index_iter_t
  any_vector_t<Alignment, Fs...>::index_iter_at(const any_vector_index_t avi) const
  {
    return index_iter_t{
        .any_vector = this,
        .avi        = avi,
    };
  }

  template<index_t Alignment, typename... Fs>
  any_vector_t<Alignment, Fs...>::index_iter_t
  any_vector_t<Alignment, Fs...>::index_iter_begin() const
  {
    return index_iter_t{
        .any_vector = this,
        .avi        = any_vector_index_t{0},
    };
  }

  template<index_t Alignment, typename... Fs>
  any_vector_t<Alignment, Fs...>::index_iter_t
  any_vector_t<Alignment, Fs...>::index_iter_end() const
  {
    return index_iter_t{
        .any_vector = this,
        .avi        = any_vector_index_t{_byte_size},
    };
  }
}
