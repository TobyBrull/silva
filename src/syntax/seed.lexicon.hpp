#pragma once

#include "fragmentization.hpp"

namespace silva::seed {
  struct lexicon_t : public silva::lexicon_t {
   private:
    lexicon_t(syntax_farm_ptr_t sfp) : silva::lexicon_t(sfp)
    {
      language_name = sfp->token_id("Seed");
    }
    friend struct silva::syntax_farm_t;

   public:
    const fragmented_token_t ti_dot           = *fragmented_token(sfp, ".");
    const fragmented_token_t ti_comma         = *fragmented_token(sfp, ",");
    const fragmented_token_t ti_dash          = *fragmented_token(sfp, "-");
    const fragmented_token_t ti_equal         = *fragmented_token(sfp, "=");
    const fragmented_token_t ti_axe           = *fragmented_token(sfp, "axe", true);
    const fragmented_token_t ti_token         = *fragmented_token(sfp, "token", true);
    const fragmented_token_t ti_no_node       = *fragmented_token(sfp, "no_node", true);
    const fragmented_token_t ti_no_whitespace = *fragmented_token(sfp, "no_whitespace", true);
    const fragmented_token_t ti_lit_nodes     = *fragmented_token(sfp, "literal_nodes", true);
    const fragmented_token_t ti_right_arrow   = *fragmented_token(sfp, "->");
    const fragmented_token_t ti_brack_open    = *fragmented_token(sfp, "[");
    const fragmented_token_t ti_brack_close   = *fragmented_token(sfp, "]");
    const fragmented_token_t ti_brace_open    = *fragmented_token(sfp, "{");
    const fragmented_token_t ti_brace_close   = *fragmented_token(sfp, "}");
    const fragmented_token_t ti_paren_open    = *fragmented_token(sfp, "(");
    const fragmented_token_t ti_paren_close   = *fragmented_token(sfp, ")");
    const fragmented_token_t ti_identifier    = *fragmented_token(sfp, "identifier", true);
    const fragmented_token_t ti_slash         = *fragmented_token(sfp, "/");
    const fragmented_token_t ti_ltr           = *fragmented_token(sfp, "ltr", true);
    const fragmented_token_t ti_rtl           = *fragmented_token(sfp, "rtl", true);
    const fragmented_token_t ti_postfix       = *fragmented_token(sfp, "postfix", true);
    const fragmented_token_t ti_postfix_n     = *fragmented_token(sfp, "postfix_nest", true);
    const fragmented_token_t ti_infix         = *fragmented_token(sfp, "infix", true);
    const fragmented_token_t ti_infix_flat    = *fragmented_token(sfp, "infix_flat", true);
    const fragmented_token_t ti_infix_open    = *fragmented_token(sfp, "infix_open", true);
    const fragmented_token_t ti_ternary       = *fragmented_token(sfp, "ternary", true);
    const fragmented_token_t ti_prefix        = *fragmented_token(sfp, "prefix", true);
    const fragmented_token_t ti_prefix_n      = *fragmented_token(sfp, "prefix_nest", true);
    const fragmented_token_t ti_concat        = *fragmented_token(sfp, "concat", true);
    const fragmented_token_t ti_none          = *fragmented_token(sfp, "none", true);
    const fragmented_token_t ti_exclamation   = *fragmented_token(sfp, "!");
    const fragmented_token_t ti_ending_with   = *fragmented_token(sfp, "ending_with", true);
    const fragmented_token_t ti_starting_with = *fragmented_token(sfp, "starting_with", true);
    const fragmented_token_t ti_language      = *fragmented_token(sfp, "language", true);
    const fragmented_token_t ti_literals_of   = *fragmented_token(sfp, "literals_of", true);
    const fragmented_token_t ti_colon         = *fragmented_token(sfp, ":");
    const fragmented_token_t ti_triple_colon  = *fragmented_token(sfp, ":::");
    const fragmented_token_t ti_backslash     = *fragmented_token(sfp, "\\");
    const fragmented_token_t ti_pipe          = *fragmented_token(sfp, "|");
    const fragmented_token_t ti_qmark         = *fragmented_token(sfp, "?");
    const fragmented_token_t ti_star          = *fragmented_token(sfp, "*");
    const fragmented_token_t ti_plus          = *fragmented_token(sfp, "+");
    const fragmented_token_t ti_ampersand     = *fragmented_token(sfp, "&");
    const fragmented_token_t ti_eps           = *fragmented_token(sfp, "ε", true);
    const fragmented_token_t ti_commit        = *fragmented_token(sfp, "~");
    const fragmented_token_t ti_skip          = *fragmented_token(sfp, "skip", true);
    const fragmented_token_t ti_initial       = *fragmented_token(sfp, "initial", true);
    const fragmented_token_t ti_at            = *fragmented_token(sfp, "@");
    const fragmented_token_t ti_dollar        = *fragmented_token(sfp, "$");

    const fragmented_token_t ti_ID_START    = *fragmented_token(sfp, "ID_START");
    const fragmented_token_t ti_ID_CONTINUE = *fragmented_token(sfp, "ID_CONTINUE");
    const fragmented_token_t ti_ANY         = *fragmented_token(sfp, "ANY");
    const fragmented_token_t ti_LANGUAGE    = *fragmented_token(sfp, "LANGUAGE");

    const token_id_t ti_r_defaults = sfp->token_id("Defaults");
    const token_id_t ti_r_offside  = sfp->token_id("OffSide");
    const token_id_t ti_r_freeform = sfp->token_id("FreeForm");
    const token_id_t ti_r_seed     = sfp->token_id("Seed");
    const token_id_t ti_r_fern     = sfp->token_id("Fern");

    const name_id_t ni_id           = sfp->name_id_of(name_id_seed, "identifier");
    const name_id_t ni_id_camel     = sfp->name_id_of(name_id_seed, "identifier_camel_case");
    const name_id_t ni_id_pascal    = sfp->name_id_of(name_id_seed, "identifier_pascal_case");
    const name_id_t ni_id_macro     = sfp->name_id_of(name_id_seed, "identifier_macro_case");
    const name_id_t ni_string       = sfp->name_id_of(name_id_seed, "string");
    const name_id_t ni_none         = sfp->name_id_of(name_id_seed, "none");
    const name_id_t ni_number       = sfp->name_id_of(name_id_seed, "number");
    const name_id_t ni_num_integer  = sfp->name_id_of(ni_number, "integer");
    const name_id_t ni_num_int_dec  = sfp->name_id_of(ni_number, "integer", "decimal");
    const name_id_t ni_num_pm       = sfp->name_id_of(ni_number, "plusMinus");
    const name_id_t ni_num_uint_dec = sfp->name_id_of(ni_number, "unsigned", "integer", "decimal");
    const name_id_t ni_newline      = sfp->name_id_of(name_id_seed, "newline");
    const name_id_t ni_indent       = sfp->name_id_of(name_id_seed, "indent");
    const name_id_t ni_dedent       = sfp->name_id_of(name_id_seed, "dedent");

    const name_id_t ni_seed = sfp->name_id_of(name_id_seed, "Seed");

    const name_id_t ni_frag_name      = sfp->name_id_of(ni_seed, "fragName");
    const name_id_t ni_rule_name      = sfp->name_id_of(ni_seed, "ruleName");
    const name_id_t ni_token_cat_name = sfp->name_id_of(ni_seed, "tokenCategoryName");

    const name_id_t ni_language    = sfp->name_id_of(ni_seed, "Language");
    const name_id_t ni_scope       = sfp->name_id_of(ni_seed, "Scope");
    const name_id_t ni_rule        = sfp->name_id_of(ni_seed, "Rule");
    const name_id_t ni_qualifier   = sfp->name_id_of(ni_seed, "qualifier");
    const name_id_t ni_qual_name   = sfp->name_id_of(ni_qualifier, "name");
    const name_id_t ni_expr        = sfp->name_id_of(ni_seed, "Expr");
    const name_id_t ni_atom        = sfp->name_id_of(ni_expr, "Atom");
    const name_id_t ni_alternation = sfp->name_id_of(ni_expr, "Alternation");
    const name_id_t ni_quantifier  = sfp->name_id_of(ni_expr, "Quantifier");
    const name_id_t ni_comma       = sfp->name_id_of(ni_expr, "comma");
    const name_id_t ni_term        = sfp->name_id_of(ni_seed, "Terminal");
    const name_id_t ni_keyword     = sfp->name_id_of(ni_seed, "keyword");
    const name_id_t ni_tok_cat     = sfp->name_id_of(ni_seed, "TokenCategory");

    const name_id_t ni_expr_lookahead  = sfp->name_id_of(ni_expr, "Lookahead");
    const name_id_t ni_expr_repetition = sfp->name_id_of(ni_expr, "Repetition");
    const name_id_t ni_expr_concat     = sfp->name_id_of(ni_expr, "Concat");
    const name_id_t ni_expr_followup   = sfp->name_id_of(ni_expr, "Followup");
    const name_id_t ni_expr_affix      = sfp->name_id_of(ni_expr, "Affix");
    const name_id_t ni_expr_choice     = sfp->name_id_of(ni_expr, "Choice");

    const name_id_t ni_nt   = sfp->name_id_of(ni_seed, "Nonterminal");
    const name_id_t ni_name = sfp->name_id_of(ni_seed, "Name");

    const name_id_t ni_axe         = sfp->name_id_of(ni_seed, "Axe");
    const name_id_t ni_axe_level   = sfp->name_id_of(ni_axe, "Level");
    const name_id_t ni_axe_assoc   = sfp->name_id_of(ni_axe, "assoc");
    const name_id_t ni_axe_ops     = sfp->name_id_of(ni_axe, "Ops");
    const name_id_t ni_axe_op_type = sfp->name_id_of(ni_axe, "opType");
    const name_id_t ni_axe_op      = sfp->name_id_of(ni_axe, "op");
    const name_id_t ni_axe_op_spec = sfp->name_id_of(ni_axe_op, "special");
  };
  using lexicon_ptr_t = ptr_t<const lexicon_t>;
}
