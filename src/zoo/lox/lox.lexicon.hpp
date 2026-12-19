#pragma once

#include "syntax/syntax_farm.hpp"

namespace silva::lox {
  struct lexicon_t : public silva::lexicon_t {
   private:
    lexicon_t(syntax_farm_ptr_t sfp) : silva::lexicon_t(sfp)
    {
      language_name = sfp->token_id("Lox");
    }
    friend struct silva::syntax_farm_t;

   public:
    token_id_t ti_true  = sfp->token_id("true");
    token_id_t ti_false = sfp->token_id("false");
    token_id_t ti_nil   = sfp->token_id("nil");
    token_id_t ti_this  = sfp->token_id("this");
    token_id_t ti_super = sfp->token_id("super");
    token_id_t ti_init  = sfp->token_id("init");

    name_id_t ni_identifier      = sfp->name_id_of(name_id_seed, "identifier");
    name_id_t ni_number_unsigned = sfp->name_id_of(name_id_seed, "number", "unsigned");
    name_id_t ni_string          = sfp->name_id_of(name_id_seed, "string");

    name_id_t ni_epsilon        = sfp->name_id_of(name_id_seed, "Epsilon");
    name_id_t ni_lox            = sfp->name_id_of(name_id_seed, "Lox");
    name_id_t ni_decl           = sfp->name_id_of(ni_lox, "Decl");
    name_id_t ni_decl_var       = sfp->name_id_of(ni_decl, "Var");
    name_id_t ni_decl_fun       = sfp->name_id_of(ni_decl, "Fun");
    name_id_t ni_decl_class     = sfp->name_id_of(ni_decl, "Class");
    name_id_t ni_decl_class_s   = sfp->name_id_of(ni_decl_class, "Super");
    name_id_t ni_stmt           = sfp->name_id_of(ni_lox, "Stmt");
    name_id_t ni_stmt_print     = sfp->name_id_of(ni_stmt, "Print");
    name_id_t ni_stmt_if        = sfp->name_id_of(ni_stmt, "If");
    name_id_t ni_stmt_for       = sfp->name_id_of(ni_stmt, "For");
    name_id_t ni_stmt_while     = sfp->name_id_of(ni_stmt, "While");
    name_id_t ni_stmt_return    = sfp->name_id_of(ni_stmt, "Return");
    name_id_t ni_stmt_block     = sfp->name_id_of(ni_stmt, "Block");
    name_id_t ni_stmt_expr      = sfp->name_id_of(ni_stmt, "ExprStmt");
    name_id_t ni_expr           = sfp->name_id_of(ni_lox, "Expr");
    name_id_t ni_expr_call      = sfp->name_id_of(ni_expr, "Call", "(");
    name_id_t ni_expr_member    = sfp->name_id_of(ni_expr, "Call", ".");
    name_id_t ni_expr_u_exc     = sfp->name_id_of(ni_expr, "Unary", "!");
    name_id_t ni_expr_u_sub     = sfp->name_id_of(ni_expr, "Unary", "-");
    name_id_t ni_expr_b_mul     = sfp->name_id_of(ni_expr, "Factor", "*");
    name_id_t ni_expr_b_div     = sfp->name_id_of(ni_expr, "Factor", "/");
    name_id_t ni_expr_b_add     = sfp->name_id_of(ni_expr, "Term", "+");
    name_id_t ni_expr_b_sub     = sfp->name_id_of(ni_expr, "Term", "-");
    name_id_t ni_expr_b_lt      = sfp->name_id_of(ni_expr, "Comparison", "<");
    name_id_t ni_expr_b_gt      = sfp->name_id_of(ni_expr, "Comparison", ">");
    name_id_t ni_expr_b_lte     = sfp->name_id_of(ni_expr, "Comparison", "<=");
    name_id_t ni_expr_b_gte     = sfp->name_id_of(ni_expr, "Comparison", ">=");
    name_id_t ni_expr_b_eq      = sfp->name_id_of(ni_expr, "Equality", "==");
    name_id_t ni_expr_b_neq     = sfp->name_id_of(ni_expr, "Equality", "!=");
    name_id_t ni_expr_b_and     = sfp->name_id_of(ni_expr, "LogicAnd", "and");
    name_id_t ni_expr_b_or      = sfp->name_id_of(ni_expr, "LogicOr", "or");
    name_id_t ni_expr_b_assign  = sfp->name_id_of(ni_expr, "Assign", "=");
    name_id_t ni_expr_atom      = sfp->name_id_of(ni_expr, "Atom");
    name_id_t ni_expr_literal   = sfp->name_id_of(ni_expr, "literal");
    name_id_t ni_function       = sfp->name_id_of(ni_lox, "Function");
    name_id_t ni_function_param = sfp->name_id_of(ni_function, "Parameter");
  };
  using lexicon_ptr_t = ptr_t<const lexicon_t>;
}
