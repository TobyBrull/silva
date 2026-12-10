#pragma once

#include "canopy/string.hpp"

namespace silva::seed {

  const string_view_t globals_str = R"'(
parenthesis = PARENTHESIS
operator:
  single = $no_node OPERATOR
  greedy = $no_node OPERATOR +

identifier:
  @ = $token ID_START ID_CONTINUE *
  withDashes  = $no_node ID_START ( ID_CONTINUE | '-' ) *
  kebabCase   = $no_node ID_LOWER [ '-' ID_LOWER DIGIT ] *           !ID_CONTINUE
  snakeCase   = $no_node [ '_' ID_LOWER ] [ '_' ID_LOWER DIGIT ] *   !ID_CONTINUE
  camelCase   = $no_node ID_LOWER [ ID_UPPER ID_LOWER DIGIT ] *      !ID_CONTINUE
  pascalCase  = $no_node ID_UPPER [ ID_UPPER ID_LOWER DIGIT ] *      !ID_CONTINUE
  macroCase   = $no_node ID_UPPER [ '_' ID_UPPER DIGIT ] +           !ID_CONTINUE

comment = $no_node '#' ( LANGUAGE | ANY ) *

indent  = $no_node INDENT offSide.blankLines
dedent  = $no_node DEDENT offSide.blankLines
newline = $no_node NEWLINE offSide.blankLines

offSide:
  @ = horizontal
  initial = blankLines
  horizontal = $no_node [ SPACE LINE_CONTINUATION comment ] *
  blankLines = $no_node ( horizontal NEWLINE ) *

freeForm = $no_node [ comment \
                     NEWLINE SPACE LINE_CONTINUATION \
                     INDENT DEDENT INDENTATION_BROKEN ] *

Epsilon = ε

scalarLiteral = none | boolean | time | date | time.ofDay | number | string

none = $token "none"

boolean = $token [ "true" "false" ]

number:
  unsigned:
    integer:
      grouping = $no_node '_'
      binary = $no_node '0b' ( DIGIT | grouping ) *
      octal = $no_node '0o' ( DIGIT | grouping ) *
      hexadecimal = $no_node '0x' ( DIGIT | ID_LOWER | ID_UPPER | grouping ) *
      decimal = $no_node DIGIT ( DIGIT | grouping ) *

    float:
      special = $no_node [ "inf" "nan" ]
      @ = $no_node special | integerPart ( exponent | fraction exponent ? )
      integerPart = $no_node integer.decimal
      fraction = $no_node '.' integer.decimal
      exponent = $no_node 'e' plusMinus ? integer.decimal

  plusMinus = $no_node [ '+' '-' ]

  integer:
    binary = $no_node plusMinus ? unsigned.integer.binary
    octal = $no_node plusMinus ? unsigned.integer.octal
    hexadecimal = $no_node plusMinus ? unsigned.integer.hexadecimal
    decimal = $no_node plusMinus ? unsigned.integer.decimal
    @ = $no_node [ binary octal hexadecimal decimal ]

  float:
    special = $no_node plusMinus ? unsigned.float.special
    @ = $no_node plusMinus ? unsigned.float

  @ = [ float float.special integer ]

string:
  @ = multiline | single | double
  single = $no_node '\'' ~ ( '\\' ANY | !'\'' ANY ) * '\''
  double = $no_node '"' ~ ( '\\' ANY | !'"' ANY ) * '"'
  multiline = $no_node MULTILINE_STRING

# date:               2026-03-07
date = DIGIT{4} '-' DIGIT{2} '-' DIGIT{2} !DIGIT

# time.ofDay:         23:56:04/123.456
# time.ofDay.rfc:     23:56:00.123456
# time.zone:          America/New_York
#                     UTC
# time.point.local:   2026-03-07/23:56:04/123.456
# time.point:         2026-03-07/23:56:04/123.456/America/New_York
#                     2026-03-07/23:56:04/123.456/UTC
#                     2026-03-07/23:56:04/123.456/Z
time:
  @ = point | point.local

  ofDay:
    @ = silva | rfc
    silva = $no_node ( DIGIT{2} ':' DIGIT{2} ⇒ ':' DIGIT{2} ⇒ '/' DIGIT{3} ⇒ '.' DIGIT{3} ⇒ '.' DIGIT{3} ) ![ DIGIT '.' ]
    rfc = $no_node ( DIGIT{2} ':' DIGIT{2} ⇒ ':' DIGIT{2} ⇒ '.' DIGIT{3} ⇒ DIGIT{3} ⇒ DIGIT{3} ) !DIGIT

  zone = $no_node ( "Z" | "UTC" | ( '+' | '-' ) DIGIT{2} ':' DIGIT{2} !DIGIT )

  point:
    @ = $no_node silva | rfc
    silva = $no_node local '/' time.zone
    rfc = $no_node local.rfc time.zone

    local:
      @ = $no_node silva | rfc
      silva = $no_node date '/' time.ofDay
      rfc = $no_node date ( 'T' | ' ' ) time.ofDay.rfc
)'";
}
