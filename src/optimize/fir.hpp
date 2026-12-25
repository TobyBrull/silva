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
    Body = indent Mutables BasicBlocks dedent
    Mutables:
      @ = Single *
      Single = "mutable" ~ type vreg newline
    BasicBlocks:
      @ = Single +
      Single = bbName Params ? ':' newline indent Instructions dedent

  Instructions:
    @ = Insts Terminator
    Arguments = '(' ( vreg ( ',' vreg ) * ) ? ')'

    Insts:
      @ = Single *
      Single = ( Store | Call | Assign ) newline
      Store = "store" ~ vreg '->' '*' vreg
      Call = "call" ~ Function.name Arguments '->' Targets
      Targets = '(' ( Target ( ',' Target ) * ) ? ')'
      Assign = ( Load | Const | Cast | Binary | Unary | Copy ) '->' Target
      Target = vreg ( ':' type ) ?
      Load = "load" ~ type '*' vreg
      Const = value '::' type
      Cast = vreg "cast_to" type
      Binary = vreg binaryOp vreg
      binaryOp = $token [ '<<' '>>' '&' '|' '^' \
                   '<=' '>=' '==' '!=' '<' '>' \
                   '+' '-' '*' '/' '%' ]
      Unary = unaryOp vreg
      unaryOp = $token [ '-' '~' '!' ]
      Copy = vreg

    Terminator:
      @ = ( Jump | Return ) newline
      Jump = "jump" ~ Destination ( "if" ~ vreg "else" Destination ) ?
      Destination = bbName Arguments ?
      Return = "return"

  value = [ '+' '-' ] ? number | boolean
)'";
}
