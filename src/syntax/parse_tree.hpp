#pragma once

#include "canopy/tree.hpp"

#include "fragmentization.hpp"

namespace silva {
  struct parse_tree_node_t : public tree_node_t {
    name_id_t rule_name;

    index_t fragment_begin = std::numeric_limits<index_t>::max();
    index_t fragment_end   = std::numeric_limits<index_t>::min();

    token_id_t token_id = token_id_invalid;

    friend auto operator<=>(const parse_tree_node_t&, const parse_tree_node_t&) = default;
    friend void pretty_write_impl(const parse_tree_node_t&, byte_sink_t*);
  };

  struct parse_tree_t : public sprite_t {
    fragmentization_ptr_t fp;
    array_t<parse_tree_node_t> nodes;

    auto span(this auto&&);
  };
  using parse_tree_ptr_t = ptr_t<const parse_tree_t>;

  struct parse_tree_span_t : public tree_span_t<const parse_tree_node_t> {
    parse_tree_ptr_t ptp;

    parse_tree_span_t() = default;
    parse_tree_span_t(const parse_tree_node_t* root, index_t stride, parse_tree_ptr_t);
    parse_tree_span_t(const parse_tree_t&);

    name_id_t rule_name() const;
    index_t fragment_begin() const;
    index_t fragment_end() const;

    parse_tree_t copy() const;

    parse_tree_span_t subspan_at(index_t) const;

    index_t count_children_with(name_id_t) const;

    expected_t<token_id_t> token() const;
    fragment_span_t fragment_span() const;
    fragment_location_t location() const;

    friend void pretty_write_impl(const parse_tree_span_t&, byte_sink_t*);

    expected_t<string_t> to_string(index_t fragment_indent = 50) const;
    expected_t<string_t> to_graphviz() const;

    friend bool operator==(const parse_tree_span_t&, const parse_tree_span_t&) = default;
  };

  expected_t<name_id_t>
  name_id_definition(const lexicon_t&, name_id_t scope_name, const parse_tree_span_t&);

  template<Namespace Ns>
  expected_t<name_id_t>
  name_id_lookup(const lexicon_t&, name_id_t scope_name, const parse_tree_span_t&, const Ns&);

  // Returns the definition with the given name. If that definition is a scope (according to
  // "is_scope"), returns the definition called "main_name" inside that scope instead.
  template<typename Definition, typename IsScope>
  expected_t<const Definition*> symbol_lookup(const lexicon_t&,
                                              const hash_map_t<name_id_t, Definition>&,
                                              name_id_t,
                                              token_id_t main_name,
                                              const IsScope& is_scope);

  // Makes sure that the given name and all its parents are defined as scopes (according to
  // "is_scope"), adding a default-constructed "ScopeDef" for each one that is not defined yet.
  template<typename ScopeDef, typename Definition, typename IsScope>
  expected_t<void> symbol_register_scope(const lexicon_t&,
                                         hash_map_t<name_id_t, Definition>&,
                                         name_id_t scope_name,
                                         token_id_t main_name,
                                         const IsScope& is_scope);

  struct name_id_ref_t {
    parse_tree_span_t pts;

    name_id_ref_t() = default;
    name_id_ref_t(parse_tree_span_t);

    void resolve_clear() const;

    template<Namespace Ns>
    expected_t<void> resolve(const name_id_t scope_name, const lexicon_t&, const Ns&) const;

    // Derived data; ignored for equality and hashing.
    mutable name_id_t resolved_name;
    operator name_id_t() const { return resolved_name; }

    friend bool operator==(const name_id_ref_t& lhs, const name_id_ref_t& rhs);
    friend hash_value_t hash_impl(const name_id_ref_t& x);
  };
}

// IMPLEMENTATION

namespace silva {
  inline auto parse_tree_t::span(this auto&& self)
  {
    return parse_tree_span_t{self};
  }

  inline name_id_t parse_tree_span_t::rule_name() const
  {
    return root->rule_name;
  }
  inline index_t parse_tree_span_t::fragment_begin() const
  {
    return root->fragment_begin;
  }
  inline index_t parse_tree_span_t::fragment_end() const
  {
    return root->fragment_end;
  }

  template<Namespace Ns>
  expected_t<name_id_t> name_id_lookup(const lexicon_t& lexicon,
                                       const name_id_t scope_name,
                                       const parse_tree_span_t& pts,
                                       const Ns& ns)
  {
    SILVA_EXPECT(pts.count_num_children() > 0, MINOR);
    const token_id_t front_token = SILVA_EXPECT_FWD(pts.subspan_at(1).token());
    if (front_token == lexicon.name_sep) {
      const name_id_t abs_name = SILVA_EXPECT_FWD(name_id_definition(lexicon, scope_name, pts));
      SILVA_EXPECT(ns.contains(abs_name),
                   MINOR,
                   "absolute name {} does not exist",
                   lexicon.name_id_wrap(abs_name));
      return abs_name;
    }
    else {
      name_id_t curr_scope = scope_name;
      error_nursery_t error_nursery;
      while (true) {
        const name_id_t curr_name = SILVA_EXPECT_FWD(name_id_definition(lexicon, curr_scope, pts));
        if (ns.contains(curr_name)) {
          return curr_name;
        }
        error_nursery.add_child_error(make_error(error_level_t::MINOR,
                                                 {},
                                                 "could not find {}",
                                                 lexicon.name_id_wrap(curr_name)));
        if (!curr_scope.is_valid()) {
          break;
        }
        curr_scope = lexicon.sfp->get(curr_scope).parent_name;
      }
      return std::unexpected(std::move(error_nursery)
                                 .finish(error_level_t::MINOR,
                                         "unable to lookup name in scope {}: {}",
                                         lexicon.name_id_wrap(scope_name),
                                         pts.fragment_span()));
    }
  }

  template<typename Definition, typename IsScope>
  expected_t<const Definition*> symbol_lookup(const lexicon_t& lexicon,
                                              const hash_map_t<name_id_t, Definition>& definitions,
                                              const name_id_t name,
                                              const token_id_t main_name,
                                              const IsScope& is_scope)
  {
    const auto it = definitions.find(name);
    SILVA_EXPECT(it != definitions.end(), MINOR, "unknown name {}", lexicon.name_id_wrap(name));
    if (!is_scope(it->second)) {
      return &it->second;
    }
    const name_id_t full_main_name = lexicon.sfp->name_id(name, main_name);
    const auto main_it             = definitions.find(full_main_name);
    SILVA_EXPECT(main_it != definitions.end(),
                 MINOR,
                 "scope {} does not contain {}",
                 lexicon.name_id_wrap(name),
                 lexicon.sfp->token_id_wrap(main_name));
    SILVA_EXPECT(!is_scope(main_it->second),
                 MINOR,
                 "{} must not be a scope",
                 lexicon.name_id_wrap(full_main_name));
    return &main_it->second;
  }

  template<typename ScopeDef, typename Definition, typename IsScope>
  expected_t<void> symbol_register_scope(const lexicon_t& lexicon,
                                         hash_map_t<name_id_t, Definition>& definitions,
                                         const name_id_t scope_name,
                                         const token_id_t main_name,
                                         const IsScope& is_scope)
  {
    if (!scope_name.is_valid()) {
      return {};
    }
    const name_info_t ni = lexicon.sfp->get(scope_name);
    SILVA_EXPECT(ni.base_name != main_name,
                 MINOR,
                 "{} must not be a scope",
                 lexicon.name_id_wrap(scope_name));
    SILVA_EXPECT_FWD(
        symbol_register_scope<ScopeDef>(lexicon, definitions, ni.parent_name, main_name, is_scope));
    const auto [it, inserted] = definitions.try_emplace(scope_name, ScopeDef{});
    SILVA_EXPECT(is_scope(it->second),
                 MINOR,
                 "{} expected scope, but it is already defined as something else",
                 lexicon.name_id_wrap(scope_name));
    return {};
  }

  template<Namespace Ns>
  expected_t<void>
  name_id_ref_t::resolve(const name_id_t scope_name, const lexicon_t& lexicon, const Ns& ns) const
  {
    resolved_name = SILVA_EXPECT_FWD(name_id_lookup(lexicon, scope_name, pts, ns));
    return {};
  }
}
