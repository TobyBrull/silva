#include "seed.hpp"

#include "seed.globals.hpp"
#include "syntax.hpp"

#include <catch2/catch_all.hpp>

namespace silva::seed::test {
  TEST_CASE("seed-parse-root", "[seed][seed::interpreter_t]")
  {
    syntax_farm_t sf;
    const auto spr = standard_seed_interpreter(sf.ptr());
    for (const auto txt: {seed_str, globals_str}) {
      const auto fp    = SILVA_REQUIRE(fragmentize(sf.ptr(), "sf.code", string_t{txt}));
      const auto pts_1 = SILVA_REQUIRE(bootstrap_interpreter_t{sf.ptr()}.parse(fp));
      const auto pts_2 = SILVA_REQUIRE(spr->apply(fp, sf.name_id_of(name_id_seed, "Seed")));
      CHECK(pts_1->nodes == pts_2->nodes);
    }
  }

  TEST_CASE("seed", "[seed][seed::interpreter_t]")
  {
    const string_t sf_text = R"'(
string = '\'' ( !'\'' ANY ) * '\''
number = DIGIT +

language SimpleFern:
  @ = '[' ( LabeledItem ';' ? ) * ']'

  skip.@ = ( SPACE | LINE_CONTINUATION | INDENT | DEDENT | NEWLINE ) *

  LabeledItem = ( Label ':' ) ? Item
  Label = string
  Item = SimpleFern | string | number
)'";
    syntax_farm_t sf;
    const auto spr   = standard_seed_interpreter(sf.ptr());
    const auto fp    = SILVA_REQUIRE(fragmentize(sf.ptr(), "sf.seed", string_t{sf_text}));
    const auto pts_1 = SILVA_REQUIRE(bootstrap_interpreter_t{sf.ptr()}.parse(fp));
    const auto pts_2 = SILVA_REQUIRE(spr->apply(fp, sf.name_id_of(name_id_seed, "Seed")));
    CHECK(pts_1->nodes == pts_2->nodes);
    const std::string_view expected = R"(
[0] Seed                                          strin ... ber<NEWLINE><DEDENT>¦
  [0] Seed.Definition                             strin ... '\\''<NEWLINE>¦
    [0] Seed.Rule                                 strin ... '\\''<NEWLINE>¦
      [0] SymbolName                              string ¦
        [0] identifier                            ｢string｣
      [1] Seed.Rule.Expr                          '\\''  ...  '\\''¦
        [0] Seed.Rule.Expr.Concat.concat          '\\''  ...  '\\''¦
          [0] Seed.Rule.Terminal                  '\\'' ¦
            [0] string                            '\\''¦
          [1] Seed.Rule.Expr.Repetition.*         ( !'\\ ...  ) * ¦
            [0] Seed.Rule.Expr                    !'\\'' ANY ¦
              [0] Seed.Rule.Expr.Concat.concat    !'\\'' ANY ¦
                [0] Seed.Rule.Expr.Lookahead.!    !'\\'' ¦
                  [0] Seed.Rule.Terminal          '\\'' ¦
                    [0] string                    '\\''¦
                [1] Seed.Rule.Terminal            ANY ¦
                  [0] Seed.fragName               ｢ANY｣
          [2] Seed.Rule.Terminal                  '\\''¦
            [0] string                            '\\''¦
  [1] Seed.Definition                             numbe ... T +<NEWLINE><NEWLINE>¦
    [0] Seed.Rule                                 numbe ... T +<NEWLINE><NEWLINE>¦
      [0] SymbolName                              number ¦
        [0] identifier                            ｢number｣
      [1] Seed.Rule.Expr                          DIGIT +¦
        [0] Seed.Rule.Expr.Repetition.+           DIGIT +¦
          [0] Seed.Rule.Terminal                  DIGIT ¦
            [0] Seed.fragName                     ｢DIGIT｣
  [2] Seed.Definition                             langu ... ber<NEWLINE><DEDENT>¦
    [0] Seed.Definition.Language                  langu ... ber<NEWLINE><DEDENT>¦
      [0] Seed.ruleName                           ｢SimpleFern｣
      [1] Seed.Rule                               @ = ' ... ']'<NEWLINE><NEWLINE>¦
        [0] SymbolName                            @ ¦
          [0] literal                             ｢@｣
        [1] Seed.Rule.Expr                        '[' ( ... * ']'¦
          [0] Seed.Rule.Expr.Concat.concat        '[' ( ... * ']'¦
            [0] Seed.Rule.Terminal                '[' ¦
              [0] string                          '['¦
            [1] Seed.Rule.Expr.Repetition.*       ( Lab ...  ) * ¦
              [0] Seed.Rule.Expr                  Label ... ;' ? ¦
                [0] Seed.Rule.Expr.Concat.concat  Label ... ;' ? ¦
                  [0] SymbolName                  Label ... Item ¦
                    [0] identifier                ｢LabeledItem｣
                  [1] Seed.Rule.Expr.Repetition.? ';' ? ¦
                    [0] Seed.Rule.Terminal        ';' ¦
                      [0] string                  ';'¦
            [2] Seed.Rule.Terminal                ']'¦
              [0] string                          ']'¦
      [2] Seed.Rule                               skip. ... ) *<NEWLINE><NEWLINE>¦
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
      [3] Seed.Rule                               Label ... Item<NEWLINE>¦
        [0] SymbolName                            Label ... Item ¦
          [0] identifier                          ｢LabeledItem｣
        [1] Seed.Rule.Expr                        ( Lab ...  Item¦
          [0] Seed.Rule.Expr.Concat.concat        ( Lab ...  Item¦
            [0] Seed.Rule.Expr.Repetition.?       ( Lab ...  ) ? ¦
              [0] Seed.Rule.Expr                  Label ':' ¦
                [0] Seed.Rule.Expr.Concat.concat  Label ':' ¦
                  [0] SymbolName                  Label ¦
                    [0] identifier                ｢Label｣
                  [1] Seed.Rule.Terminal          ':' ¦
                    [0] string                    ':'¦
            [1] SymbolName                        Item¦
              [0] identifier                      ｢Item｣
      [4] Seed.Rule                               Label ... ring<NEWLINE>¦
        [0] SymbolName                            Label ¦
          [0] identifier                          ｢Label｣
        [1] Seed.Rule.Expr                        string¦
          [0] SymbolName                          string¦
            [0] identifier                        ｢string｣
      [5] Seed.Rule                               Item  ... mber<NEWLINE>¦
        [0] SymbolName                            Item ¦
          [0] identifier                          ｢Item｣
        [1] Seed.Rule.Expr                        Simpl ... umber¦
          [0] Seed.Rule.Expr.Choice.|             Simpl ... umber¦
            [0] SymbolName                        Simpl ... Fern ¦
              [0] identifier                      ｢SimpleFern｣
            [1] SymbolName                        string ¦
              [0] identifier                      ｢string｣
            [2] SymbolName                        number¦
              [0] identifier                      ｢number｣
)";

    const string_t pts_1_str = SILVA_REQUIRE(pts_1->span().to_string());
    const string_t pts_2_str = SILVA_REQUIRE(pts_2->span().to_string());
    CHECK(pts_1_str == expected.substr(1));
    CHECK(pts_2_str == expected.substr(1));

    {
      interpreter_t se(sf.ptr());
      SILVA_REQUIRE(se.add_seed(pts_1->span()));
      const string_t sf_code = " [ 'abc' ; [ 'def' 123 ] 'jkl' ;]\n";
      const auto fp          = SILVA_REQUIRE(fragmentize(sf.ptr(), "sf.code", sf_code));
      const auto sfpt = SILVA_REQUIRE(se.apply(fp, sf.name_id_of(name_id_seed, "SimpleFern")));
      const std::string_view expected_parse_tree = R"(
[0] SimpleFern                                    [ 'ab ...  ;]<NEWLINE><DEDENT>¦
  [0] SimpleFern.LabeledItem                      'abc' ¦
    [0] SimpleFern.Item                           'abc' ¦
      [0] string                                  'abc'¦
  [1] SimpleFern.LabeledItem                      [ 'de ... 23 ] ¦
    [0] SimpleFern.Item                           [ 'de ... 23 ] ¦
      [0] SimpleFern                              [ 'de ... 23 ] ¦
        [0] SimpleFern.LabeledItem                'def' ¦
          [0] SimpleFern.Item                     'def' ¦
            [0] string                            'def'¦
        [1] SimpleFern.LabeledItem                123 ¦
          [0] SimpleFern.Item                     123 ¦
            [0] number                            123¦
  [2] SimpleFern.LabeledItem                      'jkl' ¦
    [0] SimpleFern.Item                           'jkl' ¦
      [0] string                                  'jkl'¦
)";
      const string_t result{SILVA_REQUIRE(sfpt->span().to_string())};
      CHECK(result == expected_parse_tree.substr(1));
    }
  }

  TEST_CASE("tokenizers", "[seed][tokenizer]")
  {
    syntax_farm_t sf;
    const name_id_t id  = sf.name_id_of(name_id_seed, "identifier");
    const name_id_t num = sf.name_id_of(name_id_seed, "number");
    const name_id_t str = sf.name_id_of(name_id_seed, "string");
    const name_id_t boo = sf.name_id_of(name_id_seed, "boolean");
    const auto si       = standard_seed_interpreter(sf.ptr());

    const auto test = [&](string_t text,
                          const string_view_t rule,
                          array_t<string_view_t> expected_token_strs,
                          array_t<name_id_t> expected_rule_names) {
      INFO(text);
      const auto pts =
          SILVA_REQUIRE(si->apply_text("", std::move(text), sf.name_id_of(name_id_seed, rule)))
              ->span();
      const auto tok_ptses = pts.get_children_array();
      REQUIRE(tok_ptses.size() == expected_token_strs.size());
      REQUIRE(tok_ptses.size() == expected_rule_names.size());
      for (index_t i = 0; i < expected_rule_names.size(); ++i) {
        INFO(i);
        const token_id_t ti = SILVA_REQUIRE(tok_ptses[i].token());
        const name_id_t ni  = SILVA_REQUIRE(tok_ptses[i].iterate_to_child(0)).rule_name();
        CHECK(ti == sf.token_id(expected_token_strs[i]));
        CHECK(ni == expected_rule_names[i]);
      }
    };

    SECTION("test1")
    {
      SILVA_REQUIRE(si->add_seed_text("t.seed", R"'(
language Test:
  @ = val *
  val = $token ( boolean | number | identifier )
  skip.@ = freeForm
)'"));

      test("ab 123ab\n", "Test", {"ab", "123", "ab"}, {id, num, id});
      test("truedat\n", "Test", {"truedat"}, {id});
      test("1 2 3\n", "Test", {"1", "2", "3"}, {num, num, num});
      test("0xff false foo\n", "Test", {"0xff", "false", "foo"}, {num, boo, id});
    }
  }
}
