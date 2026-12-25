#include "seed_interpreter.hpp"

#include "fragmentization.hpp"
#include "syntax.hpp"

#include <catch2/catch_all.hpp>

namespace silva::seed::test {
  TEST_CASE("not-lookahead", "[seed-interpreter][seed]")
  {
    const string_view_t frog_seed = R"'(
language Frog:
  @ = Rule *
  skip.@ = ( SPACE | LINE_CONTINUATION | INDENT | DEDENT | NEWLINE ) *
  identifier = ID_START ID_CONTINUE *
  Rule = RuleName Expr
  RuleName = $no_node Keyword
  Expr = Primary +
  Primary = !literals_of Keyword identifier
  Keyword:
    @ = 'keyword1' | 'keyword2' | 'keyword3'
)'";
    syntax_farm_t sf;
    interpreter_t se(sf.ptr());
    auto ptp = SILVA_REQUIRE(se.add_seed_text("frog.seed", string_t{frog_seed}));
    const string_view_t expected_seed_pt = R"(
[0] Seed                                          langu ... 3'<NEWLINE><DEDENT><DEDENT>¦
  [0] Seed.Definition                             langu ... 3'<NEWLINE><DEDENT><DEDENT>¦
    [0] Seed.Definition.Language                  langu ... 3'<NEWLINE><DEDENT><DEDENT>¦
      [0] Seed.ruleName                           ｢Frog｣
      [1] Seed.Rule                               @ = R ... le *<NEWLINE>¦
        [0] SymbolName                            @ ¦
          [0] literal                             ｢@｣
        [1] Seed.Rule.Expr                        Rule *¦
          [0] Seed.Rule.Expr.Repetition.*         Rule *¦
            [0] SymbolName                        Rule ¦
              [0] identifier                      ｢Rule｣
      [2] Seed.Rule                               skip. ...  ) *<NEWLINE>¦
        [0] SymbolName                            skip.@ ¦
          [0] identifier                          ｢skip｣
          [1] literal                             ｢.｣
          [2] literal                             ｢@｣
        [1] Seed.Rule.Expr                        ( SPA ... E ) *¦
          [0] Seed.Rule.Expr.Repetition.*         ( SPA ... E ) *¦
            [0] Seed.Rule.Expr                    SPACE ... LINE ¦
              [0] Seed.Rule.Expr.Choice.|         SPACE ... LINE ¦
                [0] Seed.Rule.Terminal            SPACE ¦
                  [0] Seed.fragName               ｢SPACE｣
                [1] Seed.Rule.Terminal            LINE_ ... TION ¦
                  [0] Seed.fragName               ｢LINE_CONTINUATION｣
                [2] Seed.Rule.Terminal            INDENT ¦
                  [0] Seed.fragName               ｢INDENT｣
                [3] Seed.Rule.Terminal            DEDENT ¦
                  [0] Seed.fragName               ｢DEDENT｣
                [4] Seed.Rule.Terminal            NEWLINE ¦
                  [0] Seed.fragName               ｢NEWLINE｣
      [3] Seed.Rule                               ident ... UE *<NEWLINE>¦
        [0] SymbolName                            ident ... fier ¦
          [0] identifier                          ｢identifier｣
        [1] Seed.Rule.Expr                        ID_ST ... NUE *¦
          [0] Seed.Rule.Expr.Concat.concat        ID_ST ... NUE *¦
            [0] Seed.Rule.Terminal                ID_START ¦
              [0] Seed.fragName                   ｢ID_START｣
            [1] Seed.Rule.Expr.Repetition.*       ID_CO ... NUE *¦
              [0] Seed.Rule.Terminal              ID_CO ... INUE ¦
                [0] Seed.fragName                 ｢ID_CONTINUE｣
      [4] Seed.Rule                               Rule  ... Expr<NEWLINE>¦
        [0] SymbolName                            Rule ¦
          [0] identifier                          ｢Rule｣
        [1] Seed.Rule.Expr                        RuleN ...  Expr¦
          [0] Seed.Rule.Expr.Concat.concat        RuleN ...  Expr¦
            [0] SymbolName                        RuleName ¦
              [0] identifier                      ｢RuleName｣
            [1] SymbolName                        Expr¦
              [0] identifier                      ｢Expr｣
      [5] Seed.Rule                               RuleN ... word<NEWLINE>¦
        [0] SymbolName                            RuleName ¦
          [0] identifier                          ｢RuleName｣
        [1] Seed.Rule.qualifier.name              ｢no_node｣
        [2] Seed.Rule.Expr                        Keyword¦
          [0] SymbolName                          Keyword¦
            [0] identifier                        ｢Keyword｣
      [6] Seed.Rule                               Expr  ... ry +<NEWLINE>¦
        [0] SymbolName                            Expr ¦
          [0] identifier                          ｢Expr｣
        [1] Seed.Rule.Expr                        Primary +¦
          [0] Seed.Rule.Expr.Repetition.+         Primary +¦
            [0] SymbolName                        Primary ¦
              [0] identifier                      ｢Primary｣
      [7] Seed.Rule                               Prima ... fier<NEWLINE>¦
        [0] SymbolName                            Primary ¦
          [0] identifier                          ｢Primary｣
        [1] Seed.Rule.Expr                        !lite ... ifier¦
          [0] Seed.Rule.Expr.Concat.concat        !lite ... ifier¦
            [0] Seed.Rule.Expr.Lookahead.!        !lite ... word ¦
              [0] Seed.Rule.Terminal              liter ... word ¦
                [0] SymbolName                    Keyword ¦
                  [0] identifier                  ｢Keyword｣
            [1] SymbolName                        identifier¦
              [0] identifier                      ｢identifier｣
      [8] Seed.Definition.Scope                   Keywo ... d3'<NEWLINE><DEDENT>¦
        [0] SymbolName                            Keyword¦
          [0] identifier                          ｢Keyword｣
        [1] Seed.Rule                             @ = ' ... rd3'<NEWLINE>¦
          [0] SymbolName                          @ ¦
            [0] literal                           ｢@｣
          [1] Seed.Rule.Expr                      'keyw ... ord3'¦
            [0] Seed.Rule.Expr.Choice.|           'keyw ... ord3'¦
              [0] Seed.Rule.Terminal              'keyw ... rd1' ¦
                [0] string                        'keyword1'¦
              [1] Seed.Rule.Terminal              'keyw ... rd2' ¦
                [0] string                        'keyword2'¦
              [2] Seed.Rule.Terminal              'keyword3'¦
                [0] string                        'keyword3'¦
)";
    const string_t seed_pt_str{SILVA_REQUIRE(ptp->span().to_string())};
    CHECK(seed_pt_str == expected_seed_pt.substr(1));

    const string_t frog_text = R"'(
    keyword1 a b c
    keyword2 d e
    keyword1 f
    keyword3 g h i
)'";
    const auto frog_pt =
        SILVA_REQUIRE(se.apply_text("", frog_text, sf.name_id_of(name_id_seed, "Frog")));
    const string_view_t expected = R"(
[0] Frog                                          keywo ... h i<NEWLINE><DEDENT>¦
  [0] Frog.Rule                                   keywo ...  b c<NEWLINE>¦
    [0] Frog.Keyword                              keyword1 ¦
    [1] Frog.Expr                                 a b c<NEWLINE>¦
      [0] Frog.Primary                            a ¦
        [0] Frog.identifier                       a¦
      [1] Frog.Primary                            b ¦
        [0] Frog.identifier                       b¦
      [2] Frog.Primary                            c<NEWLINE>¦
        [0] Frog.identifier                       c¦
  [1] Frog.Rule                                   keywo ...  d e<NEWLINE>¦
    [0] Frog.Keyword                              keyword2 ¦
    [1] Frog.Expr                                 d e<NEWLINE>¦
      [0] Frog.Primary                            d ¦
        [0] Frog.identifier                       d¦
      [1] Frog.Primary                            e<NEWLINE>¦
        [0] Frog.identifier                       e¦
  [2] Frog.Rule                                   keywo ... d1 f<NEWLINE>¦
    [0] Frog.Keyword                              keyword1 ¦
    [1] Frog.Expr                                 f<NEWLINE>¦
      [0] Frog.Primary                            f<NEWLINE>¦
        [0] Frog.identifier                       f¦
  [3] Frog.Rule                                   keywo ... h i<NEWLINE><DEDENT>¦
    [0] Frog.Keyword                              keyword3 ¦
    [1] Frog.Expr                                 g h i<NEWLINE><DEDENT>¦
      [0] Frog.Primary                            g ¦
        [0] Frog.identifier                       g¦
      [1] Frog.Primary                            h ¦
        [0] Frog.identifier                       h¦
      [2] Frog.Primary                            i<NEWLINE><DEDENT>¦
        [0] Frog.identifier                       i¦
)";
    const string_t frog_pt_str{SILVA_REQUIRE(frog_pt->span().to_string())};
    CHECK(frog_pt_str == expected.substr(1));
  }

  TEST_CASE("apply-fragmentization", "[seed-interpreter]")
  {
    syntax_farm_t sf;
    auto se = standard_seed_interpreter(sf.ptr());

    const string_view_t testor_lang = R"'(
language Testor:
  @ = Assign *
  skip.@ = freeForm
  Assign = identifier '=' identifier operator.single identifier
)'";
    SILVA_REQUIRE(se->add_seed_text("testor.seed", string_t{testor_lang}));

    const string_view_t src = "x = a + b\ny = c * d\n";

    const auto fp = SILVA_REQUIRE(fragmentize(sf.ptr(), "test.src", string_t{src}));
    CHECK(fp->fragments.size() == 22);
    const auto pt = SILVA_REQUIRE(se->apply(fp, sf.name_id_of(name_id_seed, "Testor")));

    const string_view_t expected = R"(
[0] Testor                                        x = a ...  * d<NEWLINE>¦
  [0] Testor.Assign                               x = a + b<NEWLINE>¦
    [0] identifier                                ｢x｣
    [1] identifier                                ｢a｣
    [2] identifier                                ｢b｣
  [1] Testor.Assign                               y = c * d<NEWLINE>¦
    [0] identifier                                ｢y｣
    [1] identifier                                ｢c｣
    [2] identifier                                ｢d｣
)";
    const string_t result        = SILVA_REQUIRE(pt->span().to_string());
    CHECK(result == expected.substr(1));
  }

  TEST_CASE("commit", "[seed-interpreter]")
  {
    const string_view_t testor_seed = R"'(
language Testor:
  skip.@ = freeForm
  @ = Plain
  Plain          =   "static" "func" identifier | "static" identifier number
  NoPrefix       = ε "static" "func" identifier | "static" identifier number
  NoPrefixCommit = ε "static" "func" ~ identifier | "static" identifier number
  EarlyCommit    =   "static" ~ "func" identifier | "static" identifier number
)'";
    syntax_farm_t sf;
    auto se = standard_seed_interpreter(sf.ptr());
    SILVA_REQUIRE(se->add_seed_text("testor.seed", string_t{testor_seed}));

    const name_id_t ni_plain            = sf.name_id_of(name_id_seed, "Testor", "Plain");
    const name_id_t ni_no_prefix        = sf.name_id_of(name_id_seed, "Testor", "NoPrefix");
    const name_id_t ni_no_prefix_commit = sf.name_id_of(name_id_seed, "Testor", "NoPrefixCommit");
    const name_id_t ni_early_commit     = sf.name_id_of(name_id_seed, "Testor", "EarlyCommit");

    SILVA_REQUIRE(se->apply_text("", "static class 42\n", ni_plain));
    SILVA_REQUIRE(se->apply_text("", "static class 42\n", ni_no_prefix));
    SILVA_REQUIRE(se->apply_text("", "static class 42\n", ni_no_prefix_commit));
    SILVA_REQUIRE_ERROR(se->apply_text("", "static class 42\n", ni_early_commit));

    SILVA_REQUIRE_ERROR(se->apply_text("", "static func 42\n", ni_plain));
    SILVA_REQUIRE(se->apply_text("", "static func 42\n", ni_no_prefix));
    SILVA_REQUIRE_ERROR(se->apply_text("", "static func 42\n", ni_no_prefix_commit));
    SILVA_REQUIRE_ERROR(se->apply_text("", "static func 42\n", ni_early_commit));
  }

  TEST_CASE("multiple-texts", "[seed-interpreter]")
  {
    const string_view_t text1_seed = R"'(
language Foo:
  @ = 'a' 'b' 'c' Bar ?
  skip.@ = ( SPACE | LINE_CONTINUATION | INDENT | DEDENT | NEWLINE ) *
)'";
    const string_view_t text2_seed = R"'(
Bar:
  @ = 'x' 'y' 'z' Foo ?
  Blub = 'u' 'v' 'w'
)'";
    syntax_farm_t sf;
    interpreter_t se(sf.ptr());
    SILVA_REQUIRE(se.add_seed_text("text1.seed", string_t{text1_seed}));
    SILVA_REQUIRE(se.add_seed_text("text2.seed", string_t{text2_seed}));

    const string_t text = R"'(
    a b c x y z a b c
)'";

    auto pt = SILVA_REQUIRE(se.apply_text("", text, sf.name_id_of(name_id_seed, "Foo")));

    const string_view_t expected = R"(
[0] Foo                                           a b c ... b c<NEWLINE><DEDENT>¦
  [0] Bar                                         x y z ... b c<NEWLINE><DEDENT>¦
    [0] Foo                                       a b c<NEWLINE><DEDENT>¦
)";
    const string_t result_str{SILVA_REQUIRE(pt->span().to_string())};
    CHECK(result_str == expected.substr(1));
  }

  TEST_CASE("branch-rule-in-twig-rule", "[seed-interpreter]")
  {
    const string_view_t fstr_seed = R"'(
language Fstr:
  @ = fstring
  skip.@ = freeForm
  fstring = '"' ( Field | chunk ) * '"'
  chunk = ( ![ '"' '{' '}' ] ANY ) +
  Field = '{' Sum formatSpec ? '}'
  formatSpec = ':' ( Field | formatChunk ) *
  formatChunk = ( ![ '{' '}' ] ANY ) +
  Sum:
    @ = axe Atom
      Add = ltr infix '+'
    Atom = identifier
)'";
    syntax_farm_t sf;
    auto se = standard_seed_interpreter(sf.ptr());
    SILVA_REQUIRE(se->add_seed_text("fstr.seed", string_t{fstr_seed}));

    const string_t text = R"'(" _ { x : a { y + y1 : b { z } } } _ "
)'";
    const auto pt = SILVA_REQUIRE(se->apply_text("", text, sf.name_id_of(name_id_seed, "Fstr")));
    const string_view_t expected = R"(
[0] Fstr                                          \" _ { ...  _ \"<NEWLINE>¦
  [0] Fstr.fstring                                \" _ { ... } _ \"¦
    [0] Fstr.chunk                                 _ ¦
    [1] Fstr.Field                                { x : ... } } }¦
      [0] Fstr.Sum                                x ¦
        [0] Fstr.Sum.Atom                         x ¦
          [0] identifier                          ｢x｣
      [1] Fstr.formatSpec                         : a { ...  } } ¦
        [0] Fstr.formatChunk                       a ¦
        [1] Fstr.Field                            { y + ... z } }¦
          [0] Fstr.Sum                            y + y1 ¦
            [0] Fstr.Sum.Add.+                    y + y1 ¦
              [0] Fstr.Sum.Atom                   y ¦
                [0] identifier                    ｢y｣
              [1] Fstr.Sum.Atom                   y1 ¦
                [0] identifier                    ｢y1｣
          [1] Fstr.formatSpec                     : b { z } ¦
            [0] Fstr.formatChunk                   b ¦
            [1] Fstr.Field                        { z }¦
              [0] Fstr.Sum                        z ¦
                [0] Fstr.Sum.Atom                 z ¦
                  [0] identifier                  ｢z｣
            [2] Fstr.formatChunk                   ¦
        [2] Fstr.formatChunk                       ¦
    [2] Fstr.chunk                                 _ ¦
)";
    const string_t result        = SILVA_REQUIRE(pt->span().to_string());
    CHECK(result == expected.substr(1));
  }

  TEST_CASE("definition-name-case", "[seed-interpreter]")
  {
    syntax_farm_t sf;
    auto se = standard_seed_interpreter(sf.ptr());
    CHECK(se->add_seed_text("", "fooBar = $token 'a'\n").has_value());
    CHECK(se->add_seed_text("", "fooScope:\n  @ = $token 'a'\n").has_value());
    CHECK(!se->add_seed_text("", "FooBar = $token 'a'\n").has_value());
    CHECK(!se->add_seed_text("", "FooScope:\n  @ = $token 'a'\n").has_value());
    CHECK(!se->add_seed_text("", "_foo = 'a'\n").has_value());
  }

  TEST_CASE("branch-rule-in-twig-rule-unskip-backtrack", "[seed-interpreter]")
  {
    const string_view_t unskip_seed = R"'(
language Unskip:
  skip.@ = ( SPACE | NEWLINE ) *
  @ = backtrack
  backtrack = Backtrack SPACE 'x' SPACE 'z'
  Backtrack = 'a' ( 'x' 'y' ) ?
)'";
    syntax_farm_t sf;
    auto se = standard_seed_interpreter(sf.ptr());
    SILVA_REQUIRE(se->add_seed_text("unskip.seed", string_t{unskip_seed}));

    const auto pt =
        SILVA_REQUIRE(se->apply_text("", "a x z\n", sf.name_id_of(name_id_seed, "Unskip")));
    const string_view_t expected = R"(
[0] Unskip                                        a x z<NEWLINE>¦
  [0] Unskip.backtrack                            a x z¦
    [0] Unskip.Backtrack                          a¦
)";
    const string_t result        = SILVA_REQUIRE(pt->span().to_string());
    CHECK(result == expected.substr(1));
  }

  TEST_CASE("branch-rule-in-twig-rule-unskip-zero-width", "[seed-interpreter]")
  {
    const string_view_t unskip_seed = R"'(
language Unskip:
  skip.@ = ( SPACE | NEWLINE ) *
  @ = zeroWidth
  zeroWidth = ZeroWidth 'x'
  ZeroWidth = 'a' maybeY
  maybeY = 'y' ?
)'";
    syntax_farm_t sf;
    auto se = standard_seed_interpreter(sf.ptr());
    SILVA_REQUIRE(se->add_seed_text("unskip.seed", string_t{unskip_seed}));

    const auto pt =
        SILVA_REQUIRE(se->apply_text("", "a x\n", sf.name_id_of(name_id_seed, "Unskip")));
    const string_view_t expected = R"(
[0] Unskip                                        a x<NEWLINE>¦
  [0] Unskip.zeroWidth                            a x¦
    [0] Unskip.ZeroWidth                          a ¦
      [0] Unskip.maybeY                           ¦
)";
    const string_t result        = SILVA_REQUIRE(pt->span().to_string());
    CHECK(result == expected.substr(1));
  }
}
