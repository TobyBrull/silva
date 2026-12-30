#pragma once

#include "fir_types.hpp"

#include "syntax/syntax_farm.hpp"

namespace silva::fir {
  struct scope_t {};

  SILVA_TYPE_SAFE_WRAPPER(token_idx_t, int16_t, 0);

  struct function_t {
    syntax_farm_ptr_t sfp;
    array_t<token_id_t> token_ids;

    // (2 byte slots)
    // load <-
    // f64_t
    // sp_sum
    // sum_0
    // load <-
    // u64_t
    // sp_i
    // i_0
    // call <-
    // Impl.sum_up_valoue
    // 3
    // sum_0
    // i_0
    // p_array
    // 1
    // sum_1
    // store <-
    // f64_t
    // sum_1
    // sp_sum
    // + <-
    // u64_t
    // i_0
    // c_1
    // i_1
    // store <-
    // ...

    struct instruction_t {
      struct store_t {
        token_idx_t source;
        token_idx_t target_addr;
      };
      struct load_t {
        vreg_type_t type = vreg_type_t::none;
        token_idx_t source_addr;
        token_idx_t target;
      };
      template<index_t NumArgs, index_t NumRetval>
      struct call_t {
        array_fixed_t<token_idx_t, NumArgs> args;
        array_fixed_t<token_idx_t, NumArgs> retval;
      };
      struct cast_t {
        token_idx_t source;
        vreg_type_t type = vreg_type_t::none;
        token_idx_t target;
      };
      struct binary_t {
        vreg_type_t type = vreg_type_t::none;
        token_idx_t lhs;
        token_idx_t rhs;
        token_idx_t target;
      };
      struct unary_t {};
      variant_t<store_t, load_t, call_t<1, 1>, cast_t, binary_t, unary_t> data;
    };
    struct terminator_t {};

    struct basic_block_t {
      token_idx_t label;
      array_t<instruction_t> instructions;
      terminator_t terminator;
    };

    array_t<vreg_param_t> in_params;
    array_t<vreg_param_t> out_params;

    array_t<basic_block_t> basic_blocks;
  };

  struct module_t {
    using definition_t = variant_t<scope_t, function_t>;
    hash_map_t<name_id_t, definition_t> definitions;
  };
}
