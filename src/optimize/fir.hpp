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

  @ = Definition *

  Definition:
    @ = Scope | Function
    Scope = SymbolName ':' newline indent Definition + dedent

  Function:
    @ = SymbolName '=' "func" ~ Params '->' Params ':' newline Body
    Params = '(' ( Param ( ',' Param ) * ) ? ')'
    Param = vregName ':' typeName
    Body = indent Consts StackSlots BasicBlocks dedent
    Consts:
      @ = Single *
      Single = "const" ~ typeName vregName '=' value newline
    StackSlots:
      @ = Single *
      Single = "stack_slot" ~ typeName vregName newline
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
      Call = "call" ~ SymbolName Arguments '->' Targets
      Targets = '(' ( Target ( ',' Target ) * ) ? ')'
      Assign = ( Load | Cast | Binary | Unary | Copy ) '->' Target
      Target = vregName ( ':' typeName ) ?
      Load = "load" ~ typeName '*' vregName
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
