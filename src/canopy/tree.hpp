#pragma once

#include "array_small.hpp"
#include "canopy/iterator_facade.hpp"
#include "expected.hpp"
#include "preprocessor.hpp"
#include "tree_types.hpp"

#include <algorithm>
#include <numeric>

namespace silva {

  template<typename NodeData>
  struct tree_span_t {
    static_assert(std::derived_from<NodeData, tree_node_t>);

    NodeData* root = nullptr;
    index_t stride = 0;

    tree_span_t() = default;
    tree_span_t(NodeData* root, index_t stride);
    explicit tree_span_t(span_t<NodeData>);
    explicit tree_span_t(array_t<NodeData>&);

    index_t subtree_size() const;

    bool has_exactly_one_child() const;

    auto& node_at(this auto&&, index_t);
    tree_span_t subspan_at(index_t) const;

    auto children_range(this auto&&);
    auto children_range_idx(this auto&&);
    index_t count_num_children() const;

    bool is_consistent() const;

    // Invokes the Visitor once (ON_LEAF for leaves) or twice (ON_ENTRY and ON_EXIT for non-leaves)
    // for each node. The visitation order is such that ON_ENTRY for a node happens immediately
    // before the first child invocations and ON_EXIT happens immediately after the last child
    // invokation. The "span" always contains a range that describes the path from the root node to
    // the current node.
    //
    // The Visitor is expected to have return type "expected_t<bool>". Any error returned from
    // Visitor stops the traversal and returns the same error from this function. Otherwise, the
    // returned bool is interpreted as whether the visitation should continue; "false" stops the
    // visitation and makes this function return without an error.
    template<typename Visitor>
      requires std::invocable<Visitor, span_t<const tree_branch_t>, tree_event_t>
    expected_t<void> visit_subtree(Visitor) const;

    template<typename Self>
    expected_t<Self> iterate_to_child(this const Self&, index_t);

    template<typename Self>
    array_t<Self> get_children_array(this const Self&);

    // Get the direct child tree-spans if the number of children is exactly equal to "N".
    template<index_t N, typename Self>
    expected_t<array_fixed_t<Self, N>> get_children(this const Self&);

    // Get the direct child tree-spans if the number of children is less-or-equal to "N".
    template<index_t N, typename Self>
    expected_t<array_small_t<Self, N>> get_children_up_to(this const Self&);

    // Calls KeyFunc on each node that has siblings and (stably) sorts every set of siblings by the
    // index_t that KeyFunc is expected to return. Like NodeDataFunc, KeyFunc is given the path from
    // the root to the node.
    template<typename KeyFunc>
      requires std::invocable<KeyFunc, span_t<const tree_branch_t>>
    array_t<std::remove_const_t<NodeData>> sorted(KeyFunc) const;

    friend bool operator==(const tree_span_t&, const tree_span_t&) = default;
    // friend hash_value_t hash_impl(const tree_span_t& x);

    template<typename NodeDataFunc>
    expected_t<string_t> to_string_top_down(NodeDataFunc) const;

    template<typename NodeDataFunc>
    expected_t<string_t> to_string_bottom_up(NodeDataFunc) const;

    template<typename NodeDataFunc>
    expected_t<string_t> to_string_flat_top_down(NodeDataFunc) const;

    template<typename NodeDataFunc>
    expected_t<string_t> to_string_flat_bottom_up(NodeDataFunc) const;

    template<typename NodeDataFunc>
    expected_t<string_t> to_graphviz(NodeDataFunc) const;
  };

  struct tree_span_child_pts_sentinel_t {
    index_t pos = 0;
  };

  template<typename Span, bool WithIdx>
  struct tree_span_child_pts_iter_t : public iterator_facade_t {
    Span tree_span;
    index_t pos         = 1;
    index_t child_index = 0;

    auto dereference() const;
    void increment();

    friend bool operator==(const tree_span_child_pts_iter_t& it,
                           const tree_span_child_pts_sentinel_t sentinel)
    {
      return it.pos == sentinel.pos;
    }
  };

  template<typename NodeData>
    requires std::derived_from<NodeData, tree_node_t>
  using tree_t = array_t<NodeData>;
}

// IMPLEMENTATION

namespace silva {

  template<typename Span, bool WithIdx>
  auto tree_span_child_pts_iter_t<Span, WithIdx>::dereference() const
  {
    if constexpr (WithIdx) {
      return pair_t<Span, index_t>{tree_span.subspan_at(pos), child_index};
    }
    else {
      return tree_span.subspan_at(pos);
    }
  }

  template<typename Span, bool WithIdx>
  void tree_span_child_pts_iter_t<Span, WithIdx>::increment()
  {
    pos += tree_span.node_at(pos).subtree_size;
    child_index += 1;
  }

  template<typename NodeData>
  tree_span_t<NodeData>::tree_span_t(NodeData* root, index_t stride) : root{root}, stride{stride}
  {
  }

  template<typename NodeData>
  tree_span_t<NodeData>::tree_span_t(span_t<NodeData> vec) : root{vec.data()}, stride{1}
  {
  }

  template<typename NodeData>
  tree_span_t<NodeData>::tree_span_t(array_t<NodeData>& vec) : root{vec.data()}, stride{1}
  {
  }

  template<typename NodeData>
  index_t tree_span_t<NodeData>::subtree_size() const
  {
    return root->subtree_size;
  }

  template<typename NodeData>
  bool tree_span_t<NodeData>::has_exactly_one_child() const
  {
    if (root->subtree_size <= 1) {
      return false;
    }
    const auto& child = node_at(1);
    return child.subtree_size + 1 == root->subtree_size;
  }

  template<typename NodeData>
  auto& tree_span_t<NodeData>::node_at(this auto&& self, const index_t i)
  {
    return *(self.root + self.stride * i);
  }

  template<typename NodeData>
  tree_span_t<NodeData> tree_span_t<NodeData>::subspan_at(const index_t pos) const
  {
    return {&((*this).node_at(pos)), stride};
  }

  namespace impl {
    template<bool WithIdx, typename Span>
    auto children_range_pts(const Span& self)
    {
      using iter_t     = tree_span_child_pts_iter_t<Span, WithIdx>;
      using sentinel_t = tree_span_child_pts_sentinel_t;
      static_assert(std::sentinel_for<sentinel_t, iter_t>);
      iter_t begin{
          .tree_span   = self,
          .pos         = 1,
          .child_index = 0,
      };
      const sentinel_t end{.pos = self.root->subtree_size};
      return std::ranges::subrange<iter_t, sentinel_t>(begin, end);
    }
  }

  template<typename NodeData>
  auto tree_span_t<NodeData>::children_range(this auto&& self)
  {
    return impl::children_range_pts<false, std::remove_cvref_t<decltype(self)>>(self);
  }

  template<typename NodeData>
  auto tree_span_t<NodeData>::children_range_idx(this auto&& self)
  {
    return impl::children_range_pts<true, std::remove_cvref_t<decltype(self)>>(self);
  }

  template<typename NodeData>
  index_t tree_span_t<NodeData>::count_num_children() const
  {
    index_t retval = 0;
    for (index_t pos = 1; pos < root->subtree_size; pos += node_at(pos).subtree_size) {
      retval += 1;
    }
    return retval;
  }

  template<typename NodeData>
  template<typename Visitor>
    requires std::invocable<Visitor, span_t<const tree_branch_t>, tree_event_t>
  expected_t<void> tree_span_t<NodeData>::visit_subtree(Visitor visitor) const
  {
    array_t<tree_branch_t> path;
    const auto clean_stack_till =
        [&](const index_t new_node_index) -> expected_t<optional_t<index_t>> {
      index_t next_child_index = 0;
      while (!path.empty() &&
             path.back().node_index + (*this).node_at(path.back().node_index).subtree_size <=
                 new_node_index) {
        const bool is_leaf = ((*this).node_at(path.back().node_index).subtree_size == 1);
        next_child_index   = path.back().child_index + 1;
        if (!is_leaf) {
          const bool cont =
              SILVA_EXPECT_FWD(visitor(span_t<const tree_branch_t>{path}, tree_event_t::ON_EXIT));
          if (!cont) {
            return {{none}};
          }
        }
        path.pop_back();
      }
      return {next_child_index};
    };

    const index_t end_node_index = (*this).subtree_size();
    for (index_t node_index = 0; node_index < end_node_index; ++node_index) {
      const optional_t<index_t> maybe_new_child_index =
          SILVA_EXPECT_FWD(clean_stack_till(node_index));
      if (!maybe_new_child_index) {
        return {};
      }
      path.push_back({.node_index = node_index, .child_index = maybe_new_child_index.value()});
      const bool is_leaf = ((*this).node_at(node_index).subtree_size == 1);
      if (is_leaf) {
        const bool cont =
            SILVA_EXPECT_FWD(visitor(span_t<const tree_branch_t>{path}, tree_event_t::ON_LEAF));
        if (!cont) {
          return {};
        }
      }
      else {
        const bool cont =
            SILVA_EXPECT_FWD(visitor(span_t<const tree_branch_t>{path}, tree_event_t::ON_ENTRY));
        if (!cont) {
          return {};
        }
      }
    }

    const optional_t<index_t> maybe_new_child_index =
        SILVA_EXPECT_FWD(clean_stack_till(end_node_index));
    if (!maybe_new_child_index) {
      return {};
    }
    SILVA_EXPECT(maybe_new_child_index.value() == 1,
                 ASSERT,
                 "Invalid tree at ",
                 SILVA_CPP_LOCATION);
    SILVA_EXPECT(path.empty(), ASSERT, "Path not empty at " SILVA_CPP_LOCATION);
    return {};
  }

  template<typename NodeData>
  template<typename Self>
  expected_t<Self> tree_span_t<NodeData>::iterate_to_child(this const Self& self, index_t idx)
  {
    if (0 <= idx) {
      const index_t end = self.subtree_size();
      index_t pos       = 1;
      while (idx > 0 && pos < end) {
        pos += self.node_at(pos).subtree_size;
        idx -= 1;
      }
      SILVA_EXPECT(pos < end, MINOR);
      return self.subspan_at(pos);
    }
    else {
      const index_t nc = self.count_num_children();
      SILVA_EXPECT(-nc <= idx && idx <= -1, MINOR);
      return self.iterate_to_child(nc + idx);
    }
  }

  template<typename NodeData>
  template<typename Self>
  array_t<Self> tree_span_t<NodeData>::get_children_array(this const Self& self)
  {
    array_t<Self> retval;
    for (const auto pts_child: self.children_range()) {
      retval.emplace_back(pts_child);
    }
    return retval;
  }

  template<typename NodeData>
  template<index_t N, typename Self>
  expected_t<array_fixed_t<Self, N>> tree_span_t<NodeData>::get_children(this const Self& self)
  {
    static_assert(std::derived_from<Self, tree_span_t<NodeData>>);
    array_fixed_t<Self, N> retval;
    index_t num_children = 0;
    for (const auto pts_child: self.children_range()) {
      if (num_children < N) {
        retval[num_children] = pts_child;
      }
      num_children += 1;
    }
    SILVA_EXPECT(num_children == N, MAJOR, "expected {} children, got {}", N, num_children);
    return retval;
  }

  template<typename NodeData>
  template<index_t N, typename Self>
  expected_t<array_small_t<Self, N>>
  tree_span_t<NodeData>::get_children_up_to(this const Self& self)
  {
    static_assert(std::derived_from<Self, tree_span_t<NodeData>>);
    array_small_t<Self, N> retval;
    for (const auto pts_child: self.children_range()) {
      SILVA_EXPECT(retval.size < N, MAJOR);
      retval.emplace_back(pts_child);
    }
    return retval;
  }

  template<typename NodeData>
  template<typename KeyFunc>
    requires std::invocable<KeyFunc, span_t<const tree_branch_t>>
  array_t<std::remove_const_t<NodeData>> tree_span_t<NodeData>::sorted(KeyFunc key_func) const
  {
    const auto& self = *this;
    array_t<std::remove_const_t<NodeData>> retval;
    retval.reserve(self.subtree_size());
    array_t<tree_branch_t> path;
    array_t<index_t> child_positions;
    array_t<index_t> keys;
    const auto visit = [&](this const auto& visit) -> void {
      const index_t node_index = path.back().node_index;
      retval.push_back(self.node_at(node_index));
      const index_t base     = child_positions.size();
      const index_t node_end = node_index + self.node_at(node_index).subtree_size;
      for (index_t pos = node_index + 1; pos < node_end; pos += self.node_at(pos).subtree_size) {
        child_positions.push_back(pos);
      }
      const index_t num_children = child_positions.size() - base;
      array_t<index_t> order(num_children);
      std::iota(order.begin(), order.end(), 0);
      if (num_children > 1) {
        keys.clear();
        for (index_t i = 0; i < num_children; ++i) {
          path.push_back({.node_index = child_positions[base + i], .child_index = i});
          keys.push_back(key_func(span_t<const tree_branch_t>{path}));
          path.pop_back();
        }
        std::ranges::stable_sort(order, [&](const index_t a, const index_t b) {
          return keys[a] < keys[b];
        });
      }
      for (const index_t i: order) {
        path.push_back({.node_index = child_positions[base + i], .child_index = i});
        visit();
        path.pop_back();
      }
      child_positions.resize(base);
    };
    path.push_back({.node_index = 0, .child_index = 0});
    visit();
    return retval;
  }

  template<typename NodeData>
  hash_value_t hash_impl(const tree_span_t<NodeData>& x)
  {
    return hash(tuple_t<NodeData*, index_t>{x.root, x.stride});
  }

  template<typename NodeData>
  template<typename NodeDataFunc>
  expected_t<string_t> tree_span_t<NodeData>::to_string_top_down(NodeDataFunc node_data_func) const
  {
    string_t retval;
    auto result = visit_subtree(
        [&](const span_t<const tree_branch_t> path, const tree_event_t event) -> expected_t<bool> {
          if (!is_on_entry(event)) {
            return true;
          }
          SILVA_EXPECT(!path.empty(), ASSERT, "Empty path at " SILVA_CPP_LOCATION);
          string_t curr_line;
          curr_line.assign(2 * (path.size() - 1), ' ');
          curr_line += fmt::format("[{}] ", path.back().child_index);
          node_data_func(curr_line, path);
          retval += curr_line;
          retval += '\n';
          return true;
        });
    SILVA_EXPECT_FWD(std::move(result));
    return retval;
  }

  template<typename NodeData>
  template<typename NodeDataFunc>
  expected_t<string_t> tree_span_t<NodeData>::to_string_bottom_up(NodeDataFunc node_data_func) const
  {
    const auto& self = *this;
    string_t retval;
    array_t<tree_branch_t> path;
    array_t<index_t> child_positions;
    const auto visit = [&](this const auto& visit) -> void {
      const index_t node_index = path.back().node_index;
      const index_t base       = child_positions.size();
      const index_t node_end   = node_index + self.node_at(node_index).subtree_size;
      for (index_t pos = node_index + 1; pos < node_end; pos += self.node_at(pos).subtree_size) {
        child_positions.push_back(pos);
      }
      const index_t num_children = child_positions.size() - base;
      for (index_t child_index = num_children - 1; child_index >= 0; --child_index) {
        path.push_back({
            .node_index  = child_positions[base + child_index],
            .child_index = child_index,
        });
        visit();
        path.pop_back();
      }
      child_positions.resize(base);
      string_t curr_line;
      curr_line.assign(2 * (path.size() - 1), ' ');
      curr_line += fmt::format("[{}] ", path.back().child_index);
      const span_t<const tree_branch_t> path_span{path};
      node_data_func(curr_line, path_span);
      retval += curr_line;
      retval += '\n';
    };
    path.push_back({.node_index = 0, .child_index = 0});
    visit();
    return retval;
  }

  namespace impl {
    const static array_t<string_view_t> tree_box_chars = {
        "  ", // [0] gap
        "│ ", // [1] pass-through
        "├─", // [2] inner branch
        "┌─", // [3] outer branch (bottom-up)
        "└─", // [4] outer branch (top-down)
    };

    template<bool TopDown, typename TreeSpan, typename NodeDataFunc>
    expected_t<string_t> tree_to_string_flat(const TreeSpan& self, NodeDataFunc& node_data_func)
    {
      string_t retval;
      array_t<index_t> box_levels;
      array_t<tree_branch_t> path;
      array_t<index_t> child_positions;
      const auto visit = [&](this const auto& visit, const optional_t<index_t> branch) -> void {
        if (branch.has_value()) {
          box_levels.push_back(branch.value() == 2 ? 1 : 0);
        }
        const auto emit_line = [&] {
          for (index_t i = 0; i < box_levels.size(); ++i) {
            const bool is_innermost = (i + 1 == box_levels.size());
            retval += tree_box_chars[(branch.has_value() && is_innermost) ? branch.value()
                                                                          : box_levels[i]];
          }
          const span_t<const tree_branch_t> path_span{path};
          node_data_func(retval, path_span);
          retval += '\n';
        };
        if constexpr (TopDown) {
          emit_line();
        }
        const index_t node_index = path.back().node_index;
        const index_t base       = child_positions.size();
        const index_t node_end   = node_index + self.node_at(node_index).subtree_size;
        for (index_t pos = node_index + 1; pos < node_end; pos += self.node_at(pos).subtree_size) {
          child_positions.push_back(pos);
        }
        const index_t num_children = child_positions.size() - base;
        for (index_t k = 0; k < num_children; ++k) {
          const index_t child_index = TopDown ? k : (num_children - 1 - k);
          optional_t<index_t> child_branch;
          if (num_children > 1) {
            child_branch = (child_index + 1 == num_children) ? (TopDown ? 4 : 3) : 2;
          }
          path.push_back({
              .node_index  = child_positions[base + child_index],
              .child_index = child_index,
          });
          visit(child_branch);
          path.pop_back();
        }
        child_positions.resize(base);
        if constexpr (!TopDown) {
          emit_line();
        }
        if (branch.has_value()) {
          box_levels.pop_back();
        }
      };
      path.push_back({.node_index = 0, .child_index = 0});
      visit(optional_t<index_t>{});
      return retval;
    }
  }

  template<typename NodeData>
  template<typename NodeDataFunc>
  expected_t<string_t>
  tree_span_t<NodeData>::to_string_flat_top_down(NodeDataFunc node_data_func) const
  {
    return impl::tree_to_string_flat<true>(*this, node_data_func);
  }

  template<typename NodeData>
  template<typename NodeDataFunc>
  expected_t<string_t>
  tree_span_t<NodeData>::to_string_flat_bottom_up(NodeDataFunc node_data_func) const
  {
    return impl::tree_to_string_flat<false>(*this, node_data_func);
  }

  template<typename NodeData>
  template<typename NodeDataFunc>
  expected_t<string_t> tree_span_t<NodeData>::to_graphviz(NodeDataFunc node_data_func) const
  {
    string_t retval;
    retval += "digraph parse_tree {\n";
    auto result = visit_subtree(
        [&](const span_t<const tree_branch_t> path, const tree_event_t event) -> expected_t<bool> {
          if (!is_on_entry(event)) {
            return true;
          }
          SILVA_EXPECT(!path.empty(), ASSERT, "Empty path at " SILVA_CPP_LOCATION);
          const auto& node = (*this).node_at(path.back().node_index);
          string_t node_name{"/"};
          string_t curr_line;
          if (path.size() >= 2) {
            string_t parent_node_name = "/";
            for (index_t i = 1; i < path.size() - 1; ++i) {
              parent_node_name += fmt::format("{}/", path[i].child_index);
            }
            node_name = fmt::format("{}{}/", parent_node_name, path.back().child_index);
            curr_line += fmt::format("  \"{}\" -> \"{}\"\n", parent_node_name, node_name);
          }
          curr_line += fmt::format("  \"{}\" [label=\"[{}]", node_name, path.back().child_index);
          node_data_func(curr_line, path);
          curr_line += "\"]\n";
          retval += curr_line;
          return true;
        });
    SILVA_EXPECT_FWD(std::move(result));
    retval += "}";
    return retval;
  }
}
