#pragma once

#include "canopy/hash.hpp"
#include "syntax/parse_tree.hpp"

namespace silva::fir {
  const string_view_t seed_str = R"'(
language Fir:
  skip.@ = offSide
  skip.initial = offSide.initial

  @ = Function *

  type = $token identifier.snakeCase ending_with '_t'
  bbName = $token identifier.pascalCase
  vreg = $token identifier.snakeCase

  Function:
    @ = name '=' "func" ~ Params '->' Params ':' newline Body
    name = $token identifier.snakeCase
    Params = '(' ( Param ( ',' Param ) * ) ? ')'
    Param = vreg ':' type
    Body = indent Attributes ? StackSlot * BasicBlock + dedent
    Attributes = '[' identifier ( ',' identifier ) * ']' newline
    StackSlot = "stack_slot" ~ type '->' vreg newline
    BasicBlock = bbName Params ? ':' newline indent Instructions dedent

  Instructions:
    @ = Phis Insts Terminator
    Target = vreg ( ':' ( mutable type ? | type ) ) ?
    mutable = "mutable"

    Phis:
      @ = Single *
      Single = "phi" ~ Args '->' Target newline
      Args = Arg +
      Arg = '(' vreg ')' bbName

    Insts:
      @ = Single *
      Single = ( Store | Assign ) newline
      Store = "store" ~ vreg '->' '*' vreg
      Assign = ( Load | Const | Cast | Binary) '->' Target
      Load = "load" ~ type '*' vreg
      Const = value '::' type
      Cast = vreg "cast_to" type
      Binary = vreg binaryOp vreg
      binaryOp = $token [ '<=' '>=' '==' '!=' '<' '>' \
                   '+' '-' '*' '/' '%' \
                   '&' '|' '^' '<<' '>>' ]

    Terminator:
      @ = ( Jump | Return ) newline
      Jump = "jump" ~ Destination ( "if" ~ vreg "else" Destination ) ?
      Destination = bbName Arguments ?
      Arguments = '(' ( vreg ( ',' vreg ) * ) ? ')'
      Return = "return"

  value = [ '+' '-' ] ? number | boolean
)'";
}
