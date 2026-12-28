#include "fir_interpreter.hpp"

#include "fir.lexicon.hpp"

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

    const fir::lexicon_t& lexicon = sf.get_lexicon<lexicon_t>();

    const std::array<float, 3> data{0.5f, 1.5f, 2.5f};
    for (const name_id_t func_id: {
             sf.name_id_of("Fir", "Test", "Average", "normal"),
             sf.name_id_of("Fir", "Test", "Average", "llvm"),
             sf.name_id_of("Fir", "Test", "Average", "llvm_mem2reg"),
             sf.name_id_of("Fir", "Test", "Average", "cranelift"),
         }) {
      INFO(sf.name_id_str(func_id, lexicon.name_sep));
      const array_t<vreg_t> inputs{
          vreg_t{vreg_type_t::ptr_t, vreg_value_t{std::bit_cast<uint64_t>(data.data())}},
          vreg_t{vreg_type_t::u64_t, vreg_value_t{data.size()}},
      };
      const auto outputs = SILVA_REQUIRE(fi.apply(func_id, inputs));
      REQUIRE(outputs.size() == 1);
      CHECK(outputs[0].type == vreg_type_t::f64_t);
      CHECK(vreg_decode_value<double>(outputs[0].value) == 1.5);
    }

    {
      const name_id_t func_id = sf.name_id_of("Fir", "Test");
      for (const auto [n, res]: array_t<tuple_t<uint64_t, uint64_t>>{
               {3, 6},
               {4, 24},
           }) {
        const array_t<vreg_t> inputs{
            vreg_t{vreg_type_t::u64_t, vreg_encode_value(n)},
        };
        const auto outputs = SILVA_REQUIRE(fi.apply(func_id, inputs));
        REQUIRE(outputs.size() == 1);
        CHECK(outputs[0].type == vreg_type_t::u64_t);
        CHECK(vreg_decode_value<uint64_t>(outputs[0].value) == res);
      }
    }

    {
      const name_id_t func_id = sf.name_id_of("Fir", "Test", "Cytron", "fig_5");
      const auto conds        = std::to_array<bool>({
          // clang-format off
          true, true,  /*PQ*/ true, false, /*RS*/ false, true, /*RS*/ false, /*T*/
          false,       /*P */ true, true,  /*RS*/ false,       /*T */
          true, false, /*PQ*/ false, true, /*RS*/ true,        /*T */
          // clang-format on
      });
      std::array<uint64_t, 16> out{};
      const array_t<vreg_t> inputs{
          vreg_t{vreg_type_t::ptr_t, vreg_value_t{std::bit_cast<uint64_t>(conds.data())}},
          vreg_t{vreg_type_t::ptr_t, vreg_value_t{std::bit_cast<uint64_t>(out.data())}},
      };
      const auto outputs = SILVA_REQUIRE(fi.apply(func_id, inputs));
      CHECK(outputs.empty());
      const std::array<uint64_t, 16> expected{
          // clang-format off
          1,  1,  2, 2,
          7,  1,  4, 6,
          13, 13, 5, 3,
          0,  0,  0, 0,
          // clang-format on
      };
      CHECK(out == expected);
    }
  }
}
