#pragma once

#include "syntax/syntax_farm.hpp"

namespace silva::fern {
  struct lexicon_t : public silva::lexicon_t {
   private:
    lexicon_t(syntax_farm_ptr_t sfp) : silva::lexicon_t(sfp)
    {
      language_name = sfp->token_id("Fern");
    }
    friend struct silva::syntax_farm_t;

   public:
    const token_id_t ti_true = sfp->token_id("true");

    const name_id_t ni_none           = sfp->name_id_of(name_id_seed, "none");
    const name_id_t ni_boolean        = sfp->name_id_of(name_id_seed, "boolean");
    const name_id_t ni_number         = sfp->name_id_of(name_id_seed, "number");
    const name_id_t ni_string         = sfp->name_id_of(name_id_seed, "string");
    const name_id_t ni_scalar_literal = sfp->name_id_of(name_id_seed, "scalarLiteral");
    const name_id_t ni_signed = sfp->name_id_of(name_id_seed, "scalarLiteralSigned", "signed");

    const name_id_t ni_fern     = sfp->name_id_of(name_id_seed, "Fern");
    const name_id_t ni_lbl_item = sfp->name_id_of(ni_fern, "LabeledItem");
    const name_id_t ni_label    = sfp->name_id_of(ni_fern, "label");
  };
  using lexicon_ptr_t = ptr_t<const lexicon_t>;
}
