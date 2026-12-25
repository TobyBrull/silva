#pragma once

#include "fir_types.hpp"

#include "syntax/parse_tree.hpp"

namespace silva::fir {
  struct interpreter_t {
    syntax_farm_ptr_t sfp;

    struct func_def_t {
      parse_tree_span_t pts;
      array_t<vreg_param_t> in_params;
      array_t<vreg_param_t> out_params;
      hash_map_t<token_id_t, vreg_type_t> mutables;
      hash_map_t<token_id_t, parse_tree_span_t> basic_blocks;
    };
    using def_t = variant_t<func_def_t>;
    hash_map_t<name_id_t, def_t> defs;

    interpreter_t(syntax_farm_ptr_t);

    expected_t<void> add_fir(parse_tree_span_t pts_seed);
    expected_t<void> add_fir_copy(const parse_tree_span_t& pts_seed);

    expected_t<const func_def_t*> get_func(name_id_t) const;

    expected_t<array_t<vreg_t>> apply(name_id_t, span_t<const vreg_t> inputs) const;
  };
}
