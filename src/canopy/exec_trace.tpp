#include "exec_trace.hpp"

#include <catch2/catch_all.hpp>

namespace silva::test {
  namespace {
    struct widget_t {
      struct data_t {
        string_t name;
        bool success = false;
      };
      exec_trace_t<data_t> et;

      explicit widget_t(const bool is_enabled) : et(is_enabled) {}

      void func_1()
      {
        auto ets = SILVA_EXEC_TRACE_SCOPE(et, "func_1");
        if (ets) {
          ets->success = true;
        }
      }

      void func_2()
      {
        auto ets = SILVA_EXEC_TRACE_SCOPE(et, "func_2");
        func_1();
        func_1();
      }
    };
  }

  TEST_CASE("exec-trace", "[exec_trace_t]")
  {
    widget_t widget(true);
    widget.func_2();
    widget.func_1();
    widget.func_2();
    auto etr = SILVA_REQUIRE(widget.et.as_tree("ROOT"));
    tree_span_t ets{etr};
    const string_t estr =
        SILVA_REQUIRE(ets.to_string_top_down([&](string_t& curr_line, auto& path) {
          const widget_t::data_t& dd = ets.subspan_at(path.back().node_index).node_at(0).item.data;
          curr_line += fmt::format("{} / {}", dd.name, dd.success);
        }));
    const string_view_t expected = R"(
[0] ROOT / false
  [0] func_2 / false
    [0] func_1 / true
    [1] func_1 / true
  [1] func_1 / true
  [2] func_2 / false
    [0] func_1 / true
    [1] func_1 / true
)";
    CHECK(estr == expected.substr(1));
  }

  TEST_CASE("exec-trace disabled", "[exec_trace_t]")
  {
    widget_t widget(false);
    widget.func_2();
    CHECK(widget.et.items.empty());
    CHECK(widget.et.depth == 0);
  }
}
