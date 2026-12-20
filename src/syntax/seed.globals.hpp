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

scalarLiteral = none | boolean | time.any | number | string
scalarLiteralSigned:
  @ = $no_node scalarLiteral | signed
  signed = [ '-' '+' ] ( time.delta | number )

none = $token "none"

boolean = $token [ "true" "false" ]

number:
  @ = [ float float.special integer ]

  integer:
    @ = $no_node [ binary octal hexadecimal decimal ]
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
    exponent = $no_node 'e' [ '+' '-' ] ? integer.decimal

string:
  @ = multiline | single | double
  single = $no_node '\'' ~ ( '\\' ANY | !'\'' ANY ) * '\''
  double = $no_node '"' ~ ( '\\' ANY | !'"' ANY ) * '"'
  multiline = $no_node MULTILINE_STRING

# date:                   2026-03-07
# time.timeOfDay:         23:56
#                         23:56:04/123.456
#                         23:56:04.123456
# time.delta:             3d_4h_5m
#                         1.5hours
#                         3_000d
# time.point:             2026-03-07/23:56:04/123.456.789     # implicitly UTC
#                         2026-03-07/23:56:04/123.456/UTC
#                         2026-03-07/23:56:04/123/+01:00
#                         2026-03-07T23:56:04.123Z
#                         2026-03-07 23:56:04.123456+01:00
# time.zone:              UTC
#                         Z
#                         +01:00
#                         NYC
#                         America/New_York
# time.zoned.timePoint:   2026-03-07/23:56:04/123.456/NYC
#                         2026-03-07/23:56:04/123.456/America/New_York
# time.zoned.date:        2026-03-07/NYC
# time.zoned.timeOfDay:   23:56/NYC

date = DIGIT{4} '-' DIGIT{2} '-' DIGIT{2} !DIGIT

time:
  any = $no_node point | zoned.timePoint | zoned.timeOfDay | zoned.date | timeOfDay | date | delta

  timeOfDay:
    @ = silva | iso
    silva = $no_node ( DIGIT{2} ':' DIGIT{2} ⇒ ':' DIGIT{2} ⇒ '/' DIGIT{3} ⇒ '.' DIGIT{3} ⇒ '.' DIGIT{3} ) ![ DIGIT '.' ]
    iso = $no_node ( DIGIT{2} ':' DIGIT{2} ⇒ ':' DIGIT{2} ⇒ '.' DIGIT{3} ⇒ DIGIT{3} ⇒ DIGIT{3} ) ![ DIGIT '.' ]

  delta:
    @ = part ( '_' part ) * !ID_CONTINUE
    part = $no_node [ number.float number.integer ] unit
    unit = $no_node [ 'nanos' 'nano' 'ns' 'micros' 'micro' 'us' 'millis' 'milli' 'ms' \
                      'seconds' 'second' 's' 'minutes' 'minute' 'm' 'hours' 'hour' 'h' \
                      'days' 'day' 'd' 'agmonths' 'agmonth' 'agm' 'agyears' 'agyear' 'agy' ] !ID_LOWER

  point:
    @ = iso | silva
    silva = $no_node ( date '/' timeOfDay.silva ⇒ '/' zone.trivial ) !'/'
    iso = $no_node date [ 'T' ' ' ] timeOfDay.iso zone.trivial

  zone:
    @ = $no_node trivial | iana | iata
    trivial = $no_node "Z" | "UTC" | [ '-' '+' ] DIGIT{2} ':' DIGIT{2} ![ DIGIT ':' ]
    iata = $no_node ID_UPPER{3} !ID_CONTINUE
    iana = $no_node ianaPart ( '/' ianaPart ) +
    ianaPart = $no_node ID_UPPER [ ID_UPPER ID_LOWER DIGIT '_' '-' '+' ] *

  zoned:
    timePoint = .Seed.date '/' timeOfDay.silva '/' zone
    date = .Seed.date '/' zone
    timeOfDay = timeOfDay.silva '/' zone
)'";
}
