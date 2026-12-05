#pragma once

#include "fir.hpp"

namespace silva::fir {
  SILVA_TYPE_SAFE_WRAPPER(vreg_value_t, uint64_t);

  struct interpreter_t {
    syntax_farm_ptr_t sfp;

    struct func_def_t {
      parse_tree_span_t pts;
      hash_map_t<token_id_t, parse_tree_span_t> basic_blocks;
    };
    using def_t = variant_t<func_def_t>;
    hash_map_t<name_id_t, def_t> defs;

    interpreter_t(syntax_farm_ptr_t);

    expected_t<void> add_fir(parse_tree_span_t pts_seed);
    expected_t<void> add_fir_copy(const parse_tree_span_t& pts_seed);

    expected_t<void> apply(name_id_t, array_t<vreg_value_t>& params);
  };
}
