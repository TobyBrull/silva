#pragma once

#include "canopy/hash.hpp"
#include "syntax/parse_tree.hpp"

namespace silva::fir {
  const string_view_t seed_str = R"'(
language Fir:
  skip.@ = offSide
  skip.initial = offSide.initial

  typeName = $token identifier.snakeCase ending_with '_t'
  bbName = $token identifier.pascalCase
  vregName = $token identifier.snakeCase
  symbolName:
    @ = $literal_nodes '.' ? ( part '.' ) * [ part '@' ]
    part = $token identifier

  @ = Definition *

  Definition:
    @ = Scope | Function
    Scope = symbolName ':' newline indent Definition + dedent

  Function:
    @ = symbolName '=' "func" ~ Params '->' Params ':' newline Body
    Params = '(' ( Param ( ',' Param ) * ) ? ')'
    Param = vregName ':' typeName
    Body = indent Mutables BasicBlocks dedent
    Mutables:
      @ = Single *
      Single = "mutable" ~ typeName vregName newline
    BasicBlocks:
      @ = Single +
      Single = bbName Params ? ':' newline indent Instructions dedent

  Instructions:
    @ = Insts Terminator
    Arguments = '(' ( vregName ( ',' vregName ) * ) ? ')'

    Insts:
      @ = Single *
      Single = ( Store | Call | Assign ) newline
      Store = "store" ~ vregName '->' '*' vregName
      Call = "call" ~ symbolName Arguments '->' Targets
      Targets = '(' ( Target ( ',' Target ) * ) ? ')'
      Assign = ( Load | Const | Cast | Binary | Unary | Copy ) '->' Target
      Target = vregName ( ':' typeName ) ?
      Load = "load" ~ typeName '*' vregName
      Const = value '::' typeName
      Cast = vregName "cast_to" typeName
      Binary = vregName binaryOp vregName
      binaryOp = $token [ '<<' '>>' '&' '|' '^' \
                   '<=' '>=' '==' '!=' '<' '>' \
                   '+' '-' '*' '/' '%' ]
      Unary = unaryOp vregName
      unaryOp = $token [ '-' '~' '!' ]
      Copy = vregName

    Terminator:
      @ = ( Jump | Return ) newline
      Jump = "jump" ~ Destination ( "if" ~ vregName "else" Destination ) ?
      Destination = bbName Arguments ?
      Return = "return"

  value = [ '+' '-' ] ? number | boolean
)'";
}
