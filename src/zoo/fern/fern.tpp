#include "fern.hpp"

#include "syntax/syntax.hpp"

#include <catch2/catch_all.hpp>

namespace silva::fern::test {
  TEST_CASE("fern", "[fern]")
  {
    const string_t fern_text = R"([
  none
  true
  'test' : 'Hello'
  42
  []
  [
    1
    'two' : 2
    3
  ]
]
)";

    syntax_farm_t sf;
    const auto se     = standard_seed_interpreter(sf.ptr());
    const auto fp     = SILVA_REQUIRE(fragmentize(sf.ptr(), "", fern_text));
    const auto pt     = SILVA_REQUIRE(se->apply(fp, sf.name_id_of(name_id_seed, "Fern")));
    const fern_t fern = SILVA_REQUIRE(create(pt.get()));
    CHECK(fern.to_string() == fern_text);

    const string_view_t expected_parse_tree_str = R"(
[0] Fern                                          [<NEWLINE><INDENT>no ... ]<NEWLINE><DEDENT>]<NEWLINE>¦
  [0] Fern.LabeledItem                            none<NEWLINE>¦
    [0] scalarLiteral                             none¦
      [0] none                                    ｢none｣
  [1] Fern.LabeledItem                            true<NEWLINE>¦
    [0] scalarLiteral                             true¦
      [0] boolean                                 ｢true｣
  [2] Fern.LabeledItem                            'test ... llo'<NEWLINE>¦
    [0] Fern.label                                'test'¦
      [0] string                                  'test'¦
    [1] scalarLiteral                             'Hello'¦
      [0] string                                  'Hello'¦
  [3] Fern.LabeledItem                            42<NEWLINE>¦
    [0] scalarLiteral                             42¦
      [0] number                                  42¦
  [4] Fern.LabeledItem                            []<NEWLINE>¦
    [0] Fern                                      []<NEWLINE>¦
  [5] Fern.LabeledItem                            [<NEWLINE><INDENT>1<NEWLINE> ... <NEWLINE><DEDENT>]<NEWLINE><DEDENT>¦
    [0] Fern                                      [<NEWLINE><INDENT>1<NEWLINE> ... <NEWLINE><DEDENT>]<NEWLINE><DEDENT>¦
      [0] Fern.LabeledItem                        1<NEWLINE>¦
        [0] scalarLiteral                         1¦
          [0] number                              1¦
      [1] Fern.LabeledItem                        'two' : 2<NEWLINE>¦
        [0] Fern.label                            'two'¦
          [0] string                              'two'¦
        [1] scalarLiteral                         2¦
          [0] number                              2¦
      [2] Fern.LabeledItem                        3<NEWLINE><DEDENT>¦
        [0] scalarLiteral                         3¦
          [0] number                              3¦
)";

    const string_t result_str = SILVA_REQUIRE(pt->span().to_string());
    CHECK(result_str == expected_parse_tree_str.substr(1));

    const string_view_t expected_parse_tree_str_graphviz = R"(
digraph parse_tree {
  "/" [label="[0]Fern\n[<NEWLINE><INDENT>no ... ]<NEWLINE><DEDENT>]<NEWLINE>"]
  "/" -> "/0/"
  "/0/" [label="[0]Fern.LabeledItem\nnone<NEWLINE>"]
  "/0/" -> "/0/0/"
  "/0/0/" [label="[0]scalarLiteral\nnone"]
  "/0/0/" -> "/0/0/0/"
  "/0/0/0/" [label="[0]none\nnone"]
  "/" -> "/1/"
  "/1/" [label="[1]Fern.LabeledItem\ntrue<NEWLINE>"]
  "/1/" -> "/1/0/"
  "/1/0/" [label="[0]scalarLiteral\ntrue"]
  "/1/0/" -> "/1/0/0/"
  "/1/0/0/" [label="[0]boolean\ntrue"]
  "/" -> "/2/"
  "/2/" [label="[2]Fern.LabeledItem\n'test ... llo'<NEWLINE>"]
  "/2/" -> "/2/0/"
  "/2/0/" [label="[0]Fern.label\n'test'"]
  "/2/0/" -> "/2/0/0/"
  "/2/0/0/" [label="[0]string\n'test'"]
  "/2/" -> "/2/1/"
  "/2/1/" [label="[1]scalarLiteral\n'Hello'"]
  "/2/1/" -> "/2/1/0/"
  "/2/1/0/" [label="[0]string\n'Hello'"]
  "/" -> "/3/"
  "/3/" [label="[3]Fern.LabeledItem\n42<NEWLINE>"]
  "/3/" -> "/3/0/"
  "/3/0/" [label="[0]scalarLiteral\n42"]
  "/3/0/" -> "/3/0/0/"
  "/3/0/0/" [label="[0]number\n42"]
  "/" -> "/4/"
  "/4/" [label="[4]Fern.LabeledItem\n[]<NEWLINE>"]
  "/4/" -> "/4/0/"
  "/4/0/" [label="[0]Fern\n[]<NEWLINE>"]
  "/" -> "/5/"
  "/5/" [label="[5]Fern.LabeledItem\n[<NEWLINE><INDENT>1<NEWLINE> ... <NEWLINE><DEDENT>]<NEWLINE><DEDENT>"]
  "/5/" -> "/5/0/"
  "/5/0/" [label="[0]Fern\n[<NEWLINE><INDENT>1<NEWLINE> ... <NEWLINE><DEDENT>]<NEWLINE><DEDENT>"]
  "/5/0/" -> "/5/0/0/"
  "/5/0/0/" [label="[0]Fern.LabeledItem\n1<NEWLINE>"]
  "/5/0/0/" -> "/5/0/0/0/"
  "/5/0/0/0/" [label="[0]scalarLiteral\n1"]
  "/5/0/0/0/" -> "/5/0/0/0/0/"
  "/5/0/0/0/0/" [label="[0]number\n1"]
  "/5/0/" -> "/5/0/1/"
  "/5/0/1/" [label="[1]Fern.LabeledItem\n'two' : 2<NEWLINE>"]
  "/5/0/1/" -> "/5/0/1/0/"
  "/5/0/1/0/" [label="[0]Fern.label\n'two'"]
  "/5/0/1/0/" -> "/5/0/1/0/0/"
  "/5/0/1/0/0/" [label="[0]string\n'two'"]
  "/5/0/1/" -> "/5/0/1/1/"
  "/5/0/1/1/" [label="[1]scalarLiteral\n2"]
  "/5/0/1/1/" -> "/5/0/1/1/0/"
  "/5/0/1/1/0/" [label="[0]number\n2"]
  "/5/0/" -> "/5/0/2/"
  "/5/0/2/" [label="[2]Fern.LabeledItem\n3<NEWLINE><DEDENT>"]
  "/5/0/2/" -> "/5/0/2/0/"
  "/5/0/2/0/" [label="[0]scalarLiteral\n3"]
  "/5/0/2/0/" -> "/5/0/2/0/0/"
  "/5/0/2/0/0/" [label="[0]number\n3"]
})";

    const string_t result_graphviz = SILVA_REQUIRE(pt->span().to_graphviz());
    CHECK(result_graphviz == expected_parse_tree_str_graphviz.substr(1));
  }

  TEST_CASE("fern-signed-number", "[fern]")
  {
    syntax_farm_t sf;
    const auto se     = standard_seed_interpreter(sf.ptr());
    const auto fp     = SILVA_REQUIRE(fragmentize(sf.ptr(), "", "[ -42 'x' : +1.5 -2.5e-1 ]\n"));
    const auto pt     = SILVA_REQUIRE(se->apply(fp, sf.name_id_of(name_id_seed, "Fern")));
    const fern_t fern = SILVA_REQUIRE(create(pt.get()));
    REQUIRE(fern.items.size() == 3);
    CHECK(std::get<double>(fern.items[0].value) == -42.0);
    CHECK(std::get<double>(fern.items[1].value) == 1.5);
    CHECK(std::get<double>(fern.items[2].value) == -0.25);
  }
}
