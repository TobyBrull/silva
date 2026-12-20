#include "fern.hpp"
#include "fern.lexicon.hpp"

#include "canopy/expected.hpp"
#include "canopy/string_convert.hpp"

#include "syntax/syntax_farm.hpp"

namespace silva::fern {

  fern_item_t::fern_item_t() : value(none) {}

  void fern_t::push_back(fern_labeled_item_t&& li)
  {
    const index_t index = items.size();
    items.push_back(std::move(li.item));
    if (li.label.has_value()) {
      labels.emplace(std::move(li.label.value()), index);
    }
  }

  struct to_str_visitor {
    int indent = 0;

    string_t operator()(none_t) { return "none\n"; }
    string_t operator()(const bool arg) { return arg ? "true\n" : "false\n"; }
    string_t operator()(const string_t& arg) { return fmt::format("'{}'\n", arg); }
    string_t operator()(const double arg) { return fmt::format("{}\n", arg); }
    string_t operator()(const unique_ptr_t<fern_t>& arg) { return arg->to_string(indent + 2); }
  };

  string_t fern_t::to_string(const int indent) const
  {
    const index_t n = items.size();
    string_t retval;
    if (items.empty()) {
      return "[]\n";
    }
    else {
      array_t<optional_t<string_view_t>> used_labels;
      used_labels.resize(n);
      for (const auto& [k, v]: labels) {
        used_labels[v] = k;
      }
      retval += "[\n";
      for (index_t i = 0; i < n; ++i) {
        retval += fmt::format("{:{}}", "", indent + 2);
        if (used_labels[i].has_value()) {
          retval += fmt::format("'{}' : ", used_labels[i].value());
        }
        retval += std::visit(to_str_visitor{indent}, items[i].value);
      }
      retval += fmt::format("{:{}}]\n", "", indent);
    }
    return retval;
  }

  namespace impl {
    void
    fern_t__to_graphviz__fern(string_t& retval, const fern_t& fern, const string_view_t prefix);

    void fern_t__to_graphviz__item(string_t& retval,
                                   const optional_t<string_t>& label,
                                   const fern_item_t& item,
                                   const string_view_t parent_name,
                                   const string_view_t item_name)
    {
      retval += fmt::format("  \"{}\" -> \"{}\"\n", parent_name, item_name);
      string_t label_str = label.has_value() ? fmt::format("\\n['{}']", label.value()) : "";
      struct visitor {
        string_t& retval;
        const string_view_t label_str;
        const fern_item_t& item;
        string_view_t item_name;

        void operator()(none_t) const
        {
          retval +=
              fmt::format("  \"{}\" [label=\"{}{}\\nnone\"]\n", item_name, item_name, label_str);
        }
        void operator()(const bool value) const
        {
          retval += fmt::format("  \"{}\" [label=\"{}\\n{}{}\"]\n",
                                item_name,
                                item_name,
                                label_str,
                                value ? "true" : "false");
        }
        void operator()(const double value) const
        {
          retval += fmt::format("  \"{}\" [label=\"{}{}\\n{}\"]\n",
                                item_name,
                                item_name,
                                label_str,
                                value);
        }
        void operator()(const string_t& value) const
        {
          retval += fmt::format("  \"{}\" [label=\"{}{}\\n'{}'\"]\n",
                                item_name,
                                item_name,
                                label_str,
                                value);
        }
        void operator()(const unique_ptr_t<fern_t>& value) const
        {
          fern_t__to_graphviz__fern(retval, *value, item_name);
        }
      };
      std::visit(
          visitor{
              .retval    = retval,
              .label_str = label_str,
              .item      = item,
              .item_name = item_name,
          },
          item.value);
    }

    void fern_t__to_graphviz__fern(string_t& retval, const fern_t& fern, const string_view_t prefix)
    {
      const index_t n = fern.items.size();
      array_t<optional_t<string_t>> labels(n);
      for (const auto& [k, v]: fern.labels) {
        labels[v] = k;
      }
      for (index_t i = 0; i < n; ++i) {
        fern_t__to_graphviz__item(retval,
                                  labels[i],
                                  fern.items[i],
                                  prefix,
                                  fmt::format("{}{}/", prefix, i));
      }
    }
  }

  string_t fern_t::to_graphviz() const
  {
    string_t retval;
    retval += "digraph Fern {\n";
    impl::fern_t__to_graphviz__fern(retval, *this, "/");
    retval += "}";
    return retval;
  }

  namespace impl {
    struct fern_nursery_t {
      const parse_tree_t* parse_tree = nullptr;
      syntax_farm_ptr_t sfp          = parse_tree->fp->sfp;
      const lexicon_t& lexicon       = sfp->get_lexicon<lexicon_t>();

      expected_t<fern_labeled_item_t> labeled_item(const parse_tree_span_t pts)
      {
        SILVA_EXPECT(pts.rule_name() == lexicon.ni_lbl_item, MINOR);
        fern_labeled_item_t retval;
        const auto pts_children = SILVA_EXPECT_FWD(pts.get_children_up_to<2>());
        SILVA_EXPECT(pts_children.size == 1 || pts_children.size == 2, MINOR);
        if (pts_children.size == 2) {
          const auto pts_label = pts_children[0];
          SILVA_EXPECT(pts_label.rule_name() == lexicon.ni_label, MINOR);
          const auto [pts_label_child] = SILVA_EXPECT_FWD(pts_label.get_children<1>());
          if (pts_label_child.rule_name() == lexicon.ni_string) {
            retval.label = SILVA_EXPECT_FWD(
                string_unescaped_quoted(pts_label_child.fragment_span().as_string_view()),
                MAJOR);
          }
          else {
            retval.label = sfp->get(SILVA_EXPECT_FWD(pts_label_child.token())).str;
          }
        }
        const auto pts_item = pts_children.back();
        if (pts_item.rule_name() == lexicon.ni_fern) {
          fern_t sub_fern   = SILVA_EXPECT_FWD(fern(pts_item));
          retval.item.value = std::make_unique<fern_t>(std::move(sub_fern));
        }
        else if (pts_item.rule_name() == lexicon.ni_scalar_literal) {
          const auto [pts_value_child] = SILVA_EXPECT_FWD(pts_item.get_children<1>());
          const name_id_t rn           = pts_value_child.rule_name();
          const string_view_t sv       = pts_value_child.fragment_span().as_string_view();
          if (rn == lexicon.ni_none) {
            retval.item.value = none;
          }
          else if (rn == lexicon.ni_boolean) {
            retval.item.value = (SILVA_EXPECT_FWD(pts_value_child.token()) == lexicon.ti_true);
          }
          else if (rn == lexicon.ni_string) {
            retval.item.value = SILVA_EXPECT_FWD(string_unescaped_quoted(sv), MAJOR);
          }
          else if (rn == lexicon.ni_number) {
            retval.item.value = SILVA_EXPECT_FWD(string_to_number<double>(sv), MAJOR);
          }
          else {
            SILVA_EXPECT(false, MINOR, "Unknown item '{}'", sv);
          }
        }
        else if (pts_item.rule_name() == lexicon.ni_signed) {
          const string_view_t sv = pts_item.fragment_span().as_string_view();
          retval.item.value      = SILVA_EXPECT_FWD(string_to_number<double>(sv), MAJOR);
        }
        else {
          SILVA_EXPECT(false, MINOR, "Unknown item '{}'", pts_item);
        }
        return retval;
      }

      expected_t<fern_t> fern(const parse_tree_span_t pts)
      {
        SILVA_EXPECT(pts.rule_name() == lexicon.ni_fern, MINOR);
        fern_t retval;
        for (const auto pts_child: pts.children_range()) {
          fern_labeled_item_t li = SILVA_EXPECT_FWD(labeled_item(pts_child));
          retval.push_back(std::move(li));
        }
        return retval;
      }
    };
  }

  expected_t<fern_t> create(const parse_tree_t* parse_tree, const index_t start_node)
  {
    impl::fern_nursery_t fern_nursery{.parse_tree = parse_tree};
    return fern_nursery.fern(parse_tree->span());
  }
}
