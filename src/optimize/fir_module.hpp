#pragma once

#include "fir_types.hpp"

#include "syntax/syntax_farm.hpp"

namespace silva::fir {
  struct scope_t {};

  struct func_decl_t : public menhir_t {
    name_id_t name;
    index_t num_args = 0;
    array_t<vreg_param_t> signature;
  };
  using func_decl_ptr_t = ptr_t<const func_decl_t>;

  struct instruction_t {
    struct store_t {
      vreg_type_t type = vreg_type_t::none;
      token_id_t source;
      token_id_t target_addr;
    };
    struct load_t {
      vreg_type_t type = vreg_type_t::none;
      token_id_t source_addr;
      token_id_t target;
    };
    struct call_t {
      func_decl_ptr_t fp;
      array_t<> args;
    };
    struct cast_t {
      token_id_t source;
      vreg_type_t type = vreg_type_t::none;
      token_id_t target;
    };
    struct binary_t {
      vreg_type_t type = vreg_type_t::none;
      token_id_t lhs;
      token_id_t rhs;
      token_id_t target;
    };
    struct unary_t {
      vreg_type_t type = vreg_type_t::none;
      token_id_t lhs;
      token_id_t rhs;
      token_id_t target;
    };
    variant_t<store_t, load_t, call_t, cast_t, binary_t, unary_t> data;
  };

  struct terminator_t {};

  struct func_t {
    syntax_farm_ptr_t sfp;

    struct basic_block_t {
      token_id_t label;
      array_t<instruction_t> instructions;
      terminator_t terminator;
    };

    array_t<vreg_param_t> in_params;
    array_t<vreg_param_t> out_params;

    array_t<basic_block_t> basic_blocks;
  };

  struct module_t {
    using definition_t = variant_t<scope_t, func_t>;
    hash_map_t<name_id_t, definition_t> definitions;
  };
}
