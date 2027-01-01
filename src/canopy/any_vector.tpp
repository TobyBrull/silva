#include "any_vector.hpp"

#include "pretty_write.hpp"

#include <catch2/catch_all.hpp>

#include <fmt/format.h>

namespace silva::test {
  TEST_CASE("any_vector", "[any_vector_t]")
  {
    any_vector_t<8, pretty_string_t> av(64);
    const auto i1 = av.push_back(string_t{"Hello"});
    const auto i2 = av.push_back(314);
    const auto i3 = av.push_back(tuple_t<int, int, int>{5, 1, 3});
    const auto i4 = av.push_back(array_t<int>{6, 2, 4});
    const auto i5 = av.push_back(array_fixed_t<int, 3>{7, 3, 5});
    CHECK(av.apply(i1, pretty_string) == "Hello");
    CHECK(av.apply(i2, pretty_string) == "314");
    CHECK(av.apply(i3, pretty_string) == "[ 5 1 3 ]");
    CHECK(av.apply(i4, pretty_string) == "[ 6 2 4 ]");
    CHECK(av.apply(i5, pretty_string) == "[ 7 3 5 ]");
    CHECK(av.size() == 5);
    CHECK(av.apply(i1, get_mem_layout)._sizeof == sizeof(string_t));
    CHECK(av.apply(i1, get_mem_layout).alignment == alignof(string_t));
    CHECK(av.apply(i2, get_mem_layout)._sizeof == sizeof(int));
    CHECK(av.apply(i2, get_mem_layout).alignment == alignof(int));
    CHECK(av.byte_size() ==
          8 + chunked_size(sizeof(string_t), av.alignment) +                   //
              8 + chunked_size(sizeof(int), av.alignment) +                    //
              8 + chunked_size(sizeof(tuple_t<int, int, int>), av.alignment) + //
              8 + chunked_size(sizeof(array_t<int>), av.alignment) +           //
              8 + chunked_size(sizeof(array_fixed_t<int, 3>), av.alignment) +  //
              0);
    av.resize_down_to(i2);
    CHECK(av.size() == 1);
    CHECK(av.byte_size() == 8 + chunked_size(sizeof(string_t), av.alignment));
    CHECK(av.apply(i1, pretty_string) == "Hello");
    const auto i6 = av.push_back(pair_t<int, float>{42, 1.5});
    const auto i7 = av.push_back(variant_t<pair_t<int, float>, float>{
        pair_t<int, float>{
            123,
            2.5,
        },
    });
    CHECK(av.size() == 3);
    CHECK(av.apply(i1, pretty_string) == "Hello");
    CHECK(av.apply(i6, pretty_string) == "[42 1.5]");
    CHECK(av.apply(i7, pretty_string) == "[123 2.5]");
    const auto i8 = av.push_back("World");
    CHECK(av.apply(i8, pretty_string) == "World");
  }

  struct deref_t : public customization_point_t<int(const void*)> {
    template<typename T>
    constexpr int operator()(const T& x) const
    {
      return *x;
    }
  };
  inline constexpr deref_t deref;

  TEST_CASE("any_vector move-only", "[any_vector_t]")
  {
    any_vector_t<8, deref_t> av(16);
    array_t<any_vector_index_t> indexes;
    for (int i = 0; i < 20; ++i) {
      indexes.push_back(av.push_back(std::make_unique<int>(i)));
    }
    CHECK(av.size() == 20);
    for (int i = 0; i < 20; ++i) {
      CHECK(av.apply(indexes[i], deref) == i);
    }
  }
}
