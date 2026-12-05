#include "fir_interpreter.hpp"

#include "syntax/syntax.hpp"

#include <catch2/catch_all.hpp>

namespace silva::fir::test {
  TEST_CASE("fir-interpreter", "[fir]")
  {
    syntax_farm_t sf;
    const auto se = standard_seed_interpreter(sf.ptr());
    const auto fp = SILVA_REQUIRE(
        fragmentize_load(sf.ptr(), filepath_t{SILVA_REPO_ROOT} / "src/optimize/example.fir"));
    const auto pt = SILVA_REQUIRE(se->apply(fp, sf.name_id_of(name_id_seed, "Fir")));

    interpreter_t fi(sf.ptr());
    SILVA_REQUIRE(fi.add_fir(pt->span()));

    const std::array<float, 3> data{0.5f, 1.5f, 2.5f};
    for (const string_view_t func_name: {
             "average_normal",
             "average_llvm",
             "average_llvm_mem2reg",
             "average_cranelift",
         }) {
      INFO(func_name);
      array_t<vreg_value_t> params{
          vreg_value_t{std::bit_cast<uint64_t>(data.data())},
          vreg_value_t{data.size()},
      };
      SILVA_REQUIRE(fi.apply(sf.name_id_of(func_name), params));
      REQUIRE(params.size() == 1);
      CHECK(std::bit_cast<double>(params[0].val) == 1.5);
    }
  }
}
