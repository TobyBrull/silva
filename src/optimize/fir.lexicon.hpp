#pragma once

#include "syntax/syntax_farm.hpp"

namespace silva::fir {
  struct lexicon_t : public silva::lexicon_t {
   private:
    lexicon_t(syntax_farm_ptr_t sfp) : silva::lexicon_t(sfp)
    {
      language_name = sfp->token_id("Fir");
    }
    friend struct silva::syntax_farm_t;

   public:
    const token_id_t ti_lt  = sfp->token_id("<");
    const token_id_t ti_gt  = sfp->token_id(">");
    const token_id_t ti_le  = sfp->token_id("<=");
    const token_id_t ti_ge  = sfp->token_id(">=");
    const token_id_t ti_eq  = sfp->token_id("==");
    const token_id_t ti_ne  = sfp->token_id("!=");
    const token_id_t ti_add = sfp->token_id("+");
    const token_id_t ti_sub = sfp->token_id("-");
    const token_id_t ti_mul = sfp->token_id("*");
    const token_id_t ti_div = sfp->token_id("/");
    const token_id_t ti_mod = sfp->token_id("%");
    const token_id_t ti_and = sfp->token_id("&");
    const token_id_t ti_or  = sfp->token_id("|");
    const token_id_t ti_xor = sfp->token_id("^");
    const token_id_t ti_shl = sfp->token_id("<<");
    const token_id_t ti_shr = sfp->token_id(">>");
    const token_id_t ti_inv = sfp->token_id("~");
    const token_id_t ti_not = sfp->token_id("!");

    const token_id_t ti_at    = sfp->token_id("@");
    const token_id_t ti_entry = sfp->token_id("Entry");

    const name_id_t ni_root = sfp->name_id_of("Fir");

    const name_id_t ni_fir          = sfp->name_id_of(name_id_seed, "Fir");
    const name_id_t ni_vreg_name    = sfp->name_id_of(ni_fir, "vregName");
    const name_id_t ni_type_name    = sfp->name_id_of(ni_fir, "typeName");
    const name_id_t ni_bb_name      = sfp->name_id_of(ni_fir, "bbName");
    const name_id_t ni_empty        = sfp->name_id_of(name_id_seed, "Empty");
    const name_id_t ni_symbol_name  = sfp->name_id_of(name_id_seed, "SymbolName");
    const name_id_t ni_definition   = sfp->name_id_of(ni_fir, "Definition");
    const name_id_t ni_scope        = sfp->name_id_of(ni_definition, "Scope");
    const name_id_t ni_value        = sfp->name_id_of(ni_fir, "value");
    const name_id_t ni_boolean      = sfp->name_id_of(name_id_seed, "boolean");
    const name_id_t ni_number       = sfp->name_id_of(name_id_seed, "number");
    const name_id_t ni_func         = sfp->name_id_of(ni_fir, "Function");
    const name_id_t ni_params       = sfp->name_id_of(ni_func, "Params");
    const name_id_t ni_param        = sfp->name_id_of(ni_func, "Param");
    const name_id_t ni_body         = sfp->name_id_of(ni_func, "Body");
    const name_id_t ni_consts       = sfp->name_id_of(ni_func, "Consts");
    const name_id_t ni_const        = sfp->name_id_of(ni_consts, "Single");
    const name_id_t ni_stack_slots  = sfp->name_id_of(ni_func, "StackSlots");
    const name_id_t ni_stack_slot   = sfp->name_id_of(ni_stack_slots, "Single");
    const name_id_t ni_bbs          = sfp->name_id_of(ni_func, "BasicBlocks");
    const name_id_t ni_bb           = sfp->name_id_of(ni_bbs, "Single");
    const name_id_t ni_instructions = sfp->name_id_of(ni_fir, "Instructions");
    const name_id_t ni_arguments    = sfp->name_id_of(ni_instructions, "Arguments");
    const name_id_t ni_insts        = sfp->name_id_of(ni_instructions, "Insts");
    const name_id_t ni_inst         = sfp->name_id_of(ni_insts, "Single");
    const name_id_t ni_store        = sfp->name_id_of(ni_insts, "Store");
    const name_id_t ni_call         = sfp->name_id_of(ni_insts, "Call");
    const name_id_t ni_targets      = sfp->name_id_of(ni_insts, "Targets");
    const name_id_t ni_assign       = sfp->name_id_of(ni_insts, "Assign");
    const name_id_t ni_target       = sfp->name_id_of(ni_insts, "Target");
    const name_id_t ni_load         = sfp->name_id_of(ni_insts, "Load");
    const name_id_t ni_cast         = sfp->name_id_of(ni_insts, "Cast");
    const name_id_t ni_binary       = sfp->name_id_of(ni_insts, "Binary");
    const name_id_t ni_binary_op    = sfp->name_id_of(ni_insts, "binaryOp");
    const name_id_t ni_unary        = sfp->name_id_of(ni_insts, "Unary");
    const name_id_t ni_unary_op     = sfp->name_id_of(ni_insts, "unaryOp");
    const name_id_t ni_term         = sfp->name_id_of(ni_instructions, "Terminator");
    const name_id_t ni_jump         = sfp->name_id_of(ni_term, "Jump");
    const name_id_t ni_dest         = sfp->name_id_of(ni_term, "Destination");
    const name_id_t ni_return       = sfp->name_id_of(ni_term, "Return");
  };
}
