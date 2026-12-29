#include "fir_interpreter.hpp"

#include "fir.lexicon.hpp"

#include "canopy/enum.hpp"
#include "canopy/expected.hpp"
#include "canopy/string_convert.hpp"
#include "syntax/syntax_farm.hpp"

#include <cmath>
#include <concepts>
#include <cstring>
#include <functional>
#include <limits>
#include <type_traits>
#include <utility>

using enum silva::error_level_t;

namespace silva::fir::impl {
  expected_t<vreg_type_t>
  get_type(const syntax_farm_ptr_t& sfp, const lexicon_t& lexicon, const parse_tree_span_t& pts)
  {
    SILVA_EXPECT(pts.rule_name() == lexicon.ni_type_name, MINOR, "{} expected type", pts);
    const token_id_t ti = SILVA_EXPECT_FWD(pts.token());
    const auto& hm      = enum_hashmap_from_string<vreg_type_t>();
    const auto it       = hm.find(string_t{sfp->get(ti).str});
    SILVA_EXPECT(it != hm.end() && it->second != vreg_type_t::none, MINOR, "{} unknown type", pts);
    return it->second;
  }

  expected_t<vreg_value_t>
  eval_value(const lexicon_t& lexicon, const vreg_type_t type, const parse_tree_span_t& pts)
  {
    SILVA_EXPECT(pts.rule_name() == lexicon.ni_value, MINOR, "{} expected value", pts);
    const auto [pts_child] = SILVA_EXPECT_FWD(pts.get_children<1>());
    const name_id_t ni     = pts_child.rule_name();
    const string_view_t sv = pts.fragment_span().as_string_view();
    return visit_type(type, [&]<typename T>(type_t<T>) -> expected_t<vreg_value_t> {
      if (ni == lexicon.ni_boolean) {
        SILVA_EXPECT((std::is_same_v<T, bool>), MINOR, "{} boolean requires bool_t", pts);
        return vreg_encode_value<bool>(SILVA_EXPECT_FWD(string_to_boolean(sv)));
      }
      else if (ni == lexicon.ni_number) {
        if constexpr (std::same_as<T, bool>) {
          SILVA_EXPECT(false, MINOR, "{} number requires non-bool type", pts);
        }
        else {
          const T x = SILVA_EXPECT_FWD(string_to_number<T>(sv), MINOR);
          return vreg_encode_value<T>(x);
        }
      }
      else {
        SILVA_EXPECT(false, MINOR, "{} unexpected value", pts);
      }
    });
  }

  struct jump_t {
    token_id_t target;
    array_t<vreg_t> args;
  };

  struct executor_t {
    syntax_farm_ptr_t sfp;
    const lexicon_t& lexicon;
    const interpreter_t& interpreter;
    const interpreter_t::func_def_t& func_def;

    hash_map_t<token_id_t, vreg_t> vregs;
    array_t<vreg_value_t> stack_memory;

    executor_t(const interpreter_t& interpreter, const interpreter_t::func_def_t& func_def)
      : sfp(interpreter.sfp)
      , lexicon(sfp->get_lexicon<lexicon_t>())
      , interpreter(interpreter)
      , func_def(func_def)
      , vregs(func_def.consts)
      , stack_memory(func_def.stack_slots.size())
    {
      index_t idx = 0;
      for (const auto& [name, type]: func_def.stack_slots) {
        const auto addr = reinterpret_cast<uintptr_t>(&stack_memory[idx++].val);
        vregs[name]     = vreg_t{vreg_type_t::ptr_t, vreg_value_t{addr}};
      }
    }

    string_view_t token_str(const token_id_t ti) const { return sfp->get(ti).str; }

    expected_t<vreg_type_t> get_type(const parse_tree_span_t& pts) const
    {
      return impl::get_type(sfp, lexicon, pts);
    }

    expected_t<vreg_t> get_vreg(const parse_tree_span_t& pts) const
    {
      SILVA_EXPECT(pts.rule_name() == lexicon.ni_vreg_name, MINOR, "{} expected vreg", pts);
      const token_id_t ti = SILVA_EXPECT_FWD(pts.token());
      const auto it       = vregs.find(ti);
      SILVA_EXPECT(it != vregs.end(), MINOR, "{} vreg used before assignment", pts);
      return it->second;
    }

    expected_t<void> set_vreg(const parse_tree_span_t& pts, const vreg_t tv)
    {
      SILVA_EXPECT(pts.rule_name() == lexicon.ni_vreg_name, MINOR, "{} expected vreg", pts);
      const token_id_t ti = SILVA_EXPECT_FWD(pts.token());
      vregs[ti]           = tv;
      return {};
    }

    template<std::integral I, std::floating_point F>
    expected_t<void> check_float_to_int(const parse_tree_span_t& pts, const F x) const
    {
      const F lower   = static_cast<F>(std::numeric_limits<I>::min());
      const F upper   = std::ldexp(F{1}, std::numeric_limits<I>::digits);
      const F x_trunc = std::trunc(x);
      SILVA_EXPECT(lower <= x_trunc && x_trunc < upper,
                   MINOR,
                   "{} value {} out of range for cast",
                   pts,
                   x);
      return {};
    }

    expected_t<vreg_t> eval_cast(const parse_tree_span_t& pts)
    {
      const auto [pts_vreg, pts_type] = SILVA_EXPECT_FWD(pts.get_children<2>());
      const vreg_t src                = SILVA_EXPECT_FWD(get_vreg(pts_vreg));
      const vreg_type_t dst_type      = SILVA_EXPECT_FWD(get_type(pts_type));
      const auto value                = SILVA_EXPECT_FWD(
          visit_type(src.type, [&]<typename S>(type_t<S>) -> expected_t<vreg_value_t> {
            const S x = vreg_decode_value<S>(src.value);
            return visit_type(dst_type, [&]<typename D>(type_t<D>) -> expected_t<vreg_value_t> {
              if constexpr (std::is_floating_point_v<S> && std::is_integral_v<D> &&
                            !std::is_same_v<D, bool>) {
                SILVA_EXPECT_FWD(check_float_to_int<D>(pts, x));
              }
              return vreg_encode_value<D>(static_cast<D>(x));
            });
          }));
      return vreg_t{dst_type, value};
    }

    expected_t<vreg_t> eval_load(const parse_tree_span_t& pts)
    {
      const auto [pts_type, pts_vreg] = SILVA_EXPECT_FWD(pts.get_children<2>());
      const vreg_type_t type          = SILVA_EXPECT_FWD(get_type(pts_type));
      const vreg_t ptr                = SILVA_EXPECT_FWD(get_vreg(pts_vreg));
      SILVA_EXPECT(ptr.type == vreg_type_t::ptr_t, MINOR, "{} load from non-pointer", pts);
      const void* addr = reinterpret_cast<const void*>(static_cast<uintptr_t>(ptr.value.val));
      const auto value =
          SILVA_EXPECT_FWD(visit_type(type, [&]<typename T>(type_t<T>) -> expected_t<vreg_value_t> {
            vreg_value_t x;
            std::memcpy(&x.val, addr, sizeof(T));
            return x;
          }));
      return vreg_t{type, value};
    }

    expected_t<void> exec_store(const parse_tree_span_t& pts)
    {
      const auto [pts_src, pts_ptr] = SILVA_EXPECT_FWD(pts.get_children<2>());
      const vreg_t src              = SILVA_EXPECT_FWD(get_vreg(pts_src));
      const vreg_t ptr              = SILVA_EXPECT_FWD(get_vreg(pts_ptr));
      SILVA_EXPECT(ptr.type == vreg_type_t::ptr_t, MINOR, "{} store to non-pointer", pts);
      void* addr = reinterpret_cast<void*>(static_cast<uintptr_t>(ptr.value.val));
      SILVA_EXPECT_FWD(visit_type(src.type, [&]<typename T>(type_t<T>) -> expected_t<void> {
        std::memcpy(addr, &src.value.val, sizeof(T));
        return {};
      }));
      return {};
    }

    template<std::integral T>
    expected_t<void> check_division(const parse_tree_span_t& pts, const T x, const T y) const
    {
      SILVA_EXPECT(y != 0, MINOR, "{} division by zero", pts);
      if constexpr (std::is_signed_v<T>) {
        SILVA_EXPECT(x != std::numeric_limits<T>::min() || y != -1,
                     MINOR,
                     "{} division overflow",
                     pts);
      }
      return {};
    }

    template<std::integral T>
    expected_t<void> check_shift(const parse_tree_span_t& pts, const T count) const
    {
      SILVA_EXPECT(std::cmp_greater_equal(count, 0) && std::cmp_less(count, 8 * sizeof(T)),
                   MINOR,
                   "{} shift count out of range",
                   pts);
      return {};
    }

    template<typename T, typename Op>
    static T check_int_wrap_around(const T x, const T y, const Op op)
    {
      if constexpr (std::is_integral_v<T>) {
        return static_cast<T>(op(static_cast<uint64_t>(x), static_cast<uint64_t>(y)));
      }
      else {
        return op(x, y);
      }
    }

    expected_t<vreg_t> eval_binary(const parse_tree_span_t& pts)
    {
      const auto [pts_lhs, pts_op, pts_rhs] = SILVA_EXPECT_FWD(pts.get_children<3>());
      SILVA_EXPECT(pts_op.rule_name() == lexicon.ni_binary_op, MINOR);
      const vreg_t lhs    = SILVA_EXPECT_FWD(get_vreg(pts_lhs));
      const vreg_t rhs    = SILVA_EXPECT_FWD(get_vreg(pts_rhs));
      const token_id_t op = SILVA_EXPECT_FWD(pts_op.token());
      const bool is_cmp   = (op == lexicon.ti_lt || op == lexicon.ti_gt || op == lexicon.ti_le ||
                             op == lexicon.ti_ge || op == lexicon.ti_eq || op == lexicon.ti_ne);

      if (!is_cmp && lhs.type == vreg_type_t::ptr_t && rhs.type != vreg_type_t::ptr_t) {
        SILVA_EXPECT(op == lexicon.ti_add || op == lexicon.ti_sub,
                     MINOR,
                     "{} unsupported pointer arithmetic",
                     pts);
        SILVA_EXPECT(rhs.type == vreg_type_t::ptrdiff_t,
                     MINOR,
                     "{} pointer offset must be ptrdiff_t",
                     pts);
        const uint64_t base   = lhs.value.val;
        const uint64_t offset = rhs.value.val;
        const uint64_t ptr    = (op == lexicon.ti_add) ? base + offset : base - offset;
        return vreg_t{vreg_type_t::ptr_t, vreg_value_t{ptr}};
      }

      SILVA_EXPECT(lhs.type == rhs.type, MINOR, "{} operand types differ", pts);
      if (!is_cmp && lhs.type == vreg_type_t::ptr_t) {
        SILVA_EXPECT(op == lexicon.ti_sub, MINOR, "{} unsupported pointer arithmetic", pts);
        const uint64_t diff = lhs.value.val - rhs.value.val;
        return vreg_t{vreg_type_t::ptrdiff_t, vreg_value_t{diff}};
      }
      const vreg_type_t result_type = is_cmp ? vreg_type_t::bool_t : lhs.type;
      const auto value              = SILVA_EXPECT_FWD(
          visit_type(lhs.type, [&]<typename T>(type_t<T>) -> expected_t<vreg_value_t> {
            const T x = vreg_decode_value<T>(lhs.value);
            const T y = vreg_decode_value<T>(rhs.value);
            if (op == lexicon.ti_lt) {
              return vreg_encode_value<bool>(x < y);
            }
            if (op == lexicon.ti_gt) {
              return vreg_encode_value<bool>(x > y);
            }
            if (op == lexicon.ti_le) {
              return vreg_encode_value<bool>(x <= y);
            }
            if (op == lexicon.ti_ge) {
              return vreg_encode_value<bool>(x >= y);
            }
            if (op == lexicon.ti_eq) {
              return vreg_encode_value<bool>(x == y);
            }
            if (op == lexicon.ti_ne) {
              return vreg_encode_value<bool>(x != y);
            }
            if constexpr (std::is_integral_v<T>) {
              if (op == lexicon.ti_and) {
                return vreg_encode_value<T>(static_cast<T>(x & y));
              }
              if (op == lexicon.ti_or) {
                return vreg_encode_value<T>(static_cast<T>(x | y));
              }
              if (op == lexicon.ti_xor) {
                return vreg_encode_value<T>(static_cast<T>(x ^ y));
              }
            }
            if constexpr (!std::is_same_v<T, bool>) {
              if (op == lexicon.ti_add) {
                return vreg_encode_value<T>(check_int_wrap_around(x, y, std::plus<>{}));
              }
              if (op == lexicon.ti_sub) {
                return vreg_encode_value<T>(check_int_wrap_around(x, y, std::minus<>{}));
              }
              if (op == lexicon.ti_mul) {
                return vreg_encode_value<T>(check_int_wrap_around(x, y, std::multiplies<>{}));
              }
              if (op == lexicon.ti_div) {
                if constexpr (std::is_integral_v<T>) {
                  SILVA_EXPECT_FWD(check_division(pts, x, y));
                }
                return vreg_encode_value<T>(static_cast<T>(x / y));
              }
              if constexpr (std::is_integral_v<T>) {
                if (op == lexicon.ti_mod) {
                  SILVA_EXPECT_FWD(check_division(pts, x, y));
                  return vreg_encode_value<T>(static_cast<T>(x % y));
                }
                if (op == lexicon.ti_shl) {
                  SILVA_EXPECT_FWD(check_shift(pts, y));
                  return vreg_encode_value<T>(static_cast<T>(x << y));
                }
                if (op == lexicon.ti_shr) {
                  SILVA_EXPECT_FWD(check_shift(pts, y));
                  return vreg_encode_value<T>(static_cast<T>(x >> y));
                }
              }
            }
            SILVA_EXPECT(false,
                         MINOR,
                         "{} unsupported operator '{}' for this type",
                         pts,
                         token_str(op));
            return vreg_value_t{};
          }));
      return vreg_t{result_type, value};
    }

    expected_t<vreg_t> eval_unary(const parse_tree_span_t& pts)
    {
      const auto [pts_op, pts_vreg] = SILVA_EXPECT_FWD(pts.get_children<2>());
      SILVA_EXPECT(pts_op.rule_name() == lexicon.ni_unary_op, MINOR);
      const vreg_t src    = SILVA_EXPECT_FWD(get_vreg(pts_vreg));
      const token_id_t op = SILVA_EXPECT_FWD(pts_op.token());
      SILVA_EXPECT(src.type != vreg_type_t::ptr_t, MINOR, "{} unsupported pointer arithmetic", pts);
      const auto value = SILVA_EXPECT_FWD(
          visit_type(src.type, [&]<typename T>(type_t<T>) -> expected_t<vreg_value_t> {
            const T x = vreg_decode_value<T>(src.value);
            if constexpr (std::is_same_v<T, bool>) {
              if (op == lexicon.ti_not) {
                return vreg_encode_value<bool>(!x);
              }
            }
            else {
              if (op == lexicon.ti_sub) {
                if constexpr (std::is_integral_v<T>) {
                  return vreg_encode_value<T>(check_int_wrap_around(T{0}, x, std::minus<>{}));
                }
                else {
                  return vreg_encode_value<T>(-x);
                }
              }
              if constexpr (std::is_integral_v<T>) {
                if (op == lexicon.ti_inv) {
                  return vreg_encode_value<T>(static_cast<T>(~x));
                }
              }
            }
            SILVA_EXPECT(false,
                         MINOR,
                         "{} unsupported operator '{}' for this type",
                         pts,
                         token_str(op));
            return vreg_value_t{};
          }));
      return vreg_t{src.type, value};
    }

    expected_t<vreg_t> eval_src(const parse_tree_span_t& pts)
    {
      const name_id_t rn = pts.rule_name();
      if (rn == lexicon.ni_cast) {
        return eval_cast(pts);
      }
      if (rn == lexicon.ni_load) {
        return eval_load(pts);
      }
      if (rn == lexicon.ni_binary) {
        return eval_binary(pts);
      }
      if (rn == lexicon.ni_unary) {
        return eval_unary(pts);
      }
      SILVA_EXPECT(false, MINOR, "{} unknown instruction", pts);
      return vreg_t{};
    }

    expected_t<void> set_target(const parse_tree_span_t& pts_target, const vreg_t tv)
    {
      SILVA_EXPECT(pts_target.rule_name() == lexicon.ni_target, MINOR);
      const auto pts_children = SILVA_EXPECT_FWD(pts_target.get_children_up_to<2>());
      SILVA_EXPECT(pts_children.size >= 1, MINOR);
      if (pts_children.size == 2) {
        const vreg_type_t declared = SILVA_EXPECT_FWD(get_type(pts_children[1]));
        SILVA_EXPECT(declared == tv.type, MINOR, "{} type mismatch", pts_target);
      }
      return set_vreg(pts_children[0], tv);
    }

    expected_t<array_t<vreg_t>> eval_arguments(const parse_tree_span_t& pts) const
    {
      SILVA_EXPECT(pts.rule_name() == lexicon.ni_arguments, MINOR, "{} expected arguments", pts);
      array_t<vreg_t> retval;
      for (const auto pts_arg: pts.children_range()) {
        retval.push_back(SILVA_EXPECT_FWD(get_vreg(pts_arg)));
      }
      return retval;
    }

    expected_t<void> exec_call(const parse_tree_span_t& pts)
    {
      const auto [pts_name, pts_args, pts_targets] = SILVA_EXPECT_FWD(pts.get_children<3>());
      SILVA_EXPECT(pts_name.rule_name() == lexicon.ni_symbol_name, MINOR);
      SILVA_EXPECT(pts_targets.rule_name() == lexicon.ni_targets, MINOR);
      const name_id_t scope_name = sfp->get(func_def.full_name).parent_name;
      const name_id_t name =
          SILVA_EXPECT_FWD(name_id_lookup(lexicon, scope_name, pts_name, interpreter.definitions),
                           "{} invalid call",
                           pts);
      const auto* callee = SILVA_EXPECT_FWD(interpreter.get_func(name), "{} invalid call", pts);
      const array_t<vreg_t> args = SILVA_EXPECT_FWD(eval_arguments(pts_args));
      SILVA_EXPECT(pts_targets.count_num_children() == callee->out_params.size(),
                   MINOR,
                   "{} expected {} targets, got {}",
                   pts,
                   callee->out_params.size(),
                   pts_targets.count_num_children());
      executor_t executor(interpreter, *callee);
      const array_t<vreg_t> results = SILVA_EXPECT_FWD(executor.run(args), "{} call failed", pts);
      SILVA_EXPECT(results.size() == pts_targets.count_num_children(), ASSERT);
      for (const auto [pts_target, idx]: pts_targets.children_range_idx()) {
        SILVA_EXPECT_FWD(set_target(pts_target, results[idx]));
      }
      return {};
    }

    expected_t<void> exec_inst(const parse_tree_span_t& pts)
    {
      SILVA_EXPECT(pts.rule_name() == lexicon.ni_inst, MINOR, "{} expected instruction", pts);
      const auto [pts_inst] = SILVA_EXPECT_FWD(pts.get_children<1>());
      if (pts_inst.rule_name() == lexicon.ni_store) {
        return exec_store(pts_inst);
      }
      if (pts_inst.rule_name() == lexicon.ni_call) {
        return exec_call(pts_inst);
      }
      SILVA_EXPECT(pts_inst.rule_name() == lexicon.ni_assign, MINOR);
      const auto [pts_src, pts_target] = SILVA_EXPECT_FWD(pts_inst.get_children<2>());
      const vreg_t tv                  = SILVA_EXPECT_FWD(eval_src(pts_src));
      return set_target(pts_target, tv);
    }

    expected_t<jump_t> eval_terminator(const parse_tree_span_t& pts)
    {
      SILVA_EXPECT(pts.rule_name() == lexicon.ni_term, MINOR, "{} expected terminator", pts);
      const auto [pts_term] = SILVA_EXPECT_FWD(pts.get_children<1>());
      if (pts_term.rule_name() == lexicon.ni_return) {
        return jump_t{};
      }
      SILVA_EXPECT(pts_term.rule_name() == lexicon.ni_jump, MINOR);
      const auto pts_jump_children = SILVA_EXPECT_FWD(pts_term.get_children_up_to<3>());
      parse_tree_span_t pts_dest;
      if (pts_jump_children.size == 3) {
        const vreg_t cond = SILVA_EXPECT_FWD(get_vreg(pts_jump_children[1]));
        SILVA_EXPECT(cond.type == vreg_type_t::bool_t, MINOR, "{} condition not bool_t", pts_term);
        if (!vreg_decode_value<bool>(cond.value)) {
          pts_dest = pts_jump_children[2];
        }
        else {
          pts_dest = pts_jump_children[0];
        }
      }
      else {
        SILVA_EXPECT(pts_jump_children.size == 1, MINOR);
        pts_dest = pts_jump_children[0];
      }

      SILVA_EXPECT(pts_dest.rule_name() == lexicon.ni_dest, MINOR);
      jump_t retval;
      for (const auto pts_child: pts_dest.children_range()) {
        if (pts_child.rule_name() == lexicon.ni_bb_name) {
          retval.target = SILVA_EXPECT_FWD(pts_child.token());
        }
        else {
          retval.args = SILVA_EXPECT_FWD(eval_arguments(pts_child));
        }
      }
      return retval;
    }

    expected_t<jump_t> run_block(const parse_tree_span_t& pts_bb)
    {
      const auto pts_instructions = SILVA_EXPECT_FWD(pts_bb.iterate_to_child(-1));
      SILVA_EXPECT(pts_instructions.rule_name() == lexicon.ni_instructions, MINOR);
      const auto [pts_insts, pts_term] = SILVA_EXPECT_FWD(pts_instructions.get_children<2>());
      SILVA_EXPECT(pts_insts.rule_name() == lexicon.ni_insts, MINOR);
      for (const auto pts_inst: pts_insts.children_range()) {
        SILVA_EXPECT_FWD(exec_inst(pts_inst));
      }
      return eval_terminator(pts_term);
    }

    expected_t<void> bind_params(const parse_tree_span_t& pts_params,
                                 const span_t<const vreg_t> values)
    {
      SILVA_EXPECT(pts_params.rule_name() == lexicon.ni_params, MINOR);
      SILVA_EXPECT(pts_params.count_num_children() == values.size(),
                   MINOR,
                   "{} expected {} arguments, got {}",
                   pts_params,
                   pts_params.count_num_children(),
                   values.size());
      for (const auto [pts_param, idx]: pts_params.children_range_idx()) {
        const auto [pts_vreg, pts_type] = SILVA_EXPECT_FWD(pts_param.get_children<2>());
        const vreg_type_t type          = SILVA_EXPECT_FWD(get_type(pts_type));
        SILVA_EXPECT(values[idx].type == type, MINOR, "{} argument type mismatch", pts_param);
        SILVA_EXPECT_FWD(set_vreg(pts_vreg, values[idx]));
      }
      return {};
    }

    expected_t<array_t<vreg_t>> run(const span_t<const vreg_t> inputs)
    {
      const auto [pts_name, pts_in, pts_out, pts_body] =
          SILVA_EXPECT_FWD(func_def.pts.get_children<4>());
      SILVA_EXPECT_FWD(bind_params(pts_in, inputs));

      const auto it_entry = func_def.basic_blocks.find(lexicon.ti_entry);
      SILVA_EXPECT(it_entry != func_def.basic_blocks.end(),
                   MINOR,
                   "{} function without basic blocks",
                   pts_body);

      parse_tree_span_t pts_curr = it_entry->second;
      while (true) {
        const jump_t jump = SILVA_EXPECT_FWD(run_block(pts_curr));
        if (jump.target == token_id_invalid) {
          break;
        }
        const auto it = func_def.basic_blocks.find(jump.target);
        SILVA_EXPECT(it != func_def.basic_blocks.end(),
                     MINOR,
                     "{} unknown basic block {}",
                     pts_curr,
                     token_str(jump.target));
        pts_curr                = it->second;
        const auto pts_bb_param = SILVA_EXPECT_FWD(pts_curr.iterate_to_child(1));
        if (pts_bb_param.rule_name() == lexicon.ni_params) {
          SILVA_EXPECT_FWD(bind_params(pts_bb_param, jump.args));
        }
        else {
          SILVA_EXPECT(jump.args.empty(), MINOR, "{} block takes no arguments", pts_curr);
        }
      }

      array_t<vreg_t> outputs;
      for (const auto pts_param: pts_out.children_range()) {
        const auto [pts_vreg, pts_type] = SILVA_EXPECT_FWD(pts_param.get_children<2>());
        const vreg_type_t type          = SILVA_EXPECT_FWD(get_type(pts_type));
        const vreg_t tv                 = SILVA_EXPECT_FWD(get_vreg(pts_vreg));
        SILVA_EXPECT(tv.type == type, MINOR, "{} return type mismatch", pts_param);
        outputs.push_back(tv);
      }
      return outputs;
    }
  };
}

namespace silva::fir {
  namespace impl {
    expected_t<array_t<vreg_param_t>> get_params(const syntax_farm_ptr_t& sfp,
                                                 const lexicon_t& lexicon,
                                                 const parse_tree_span_t& pts_params)
    {
      SILVA_EXPECT(pts_params.rule_name() == lexicon.ni_params,
                   MINOR,
                   "{} expected params",
                   pts_params);
      array_t<vreg_param_t> retval;
      for (const auto pts_param: pts_params.children_range()) {
        const auto [pts_vreg, pts_type] = SILVA_EXPECT_FWD(pts_param.get_children<2>());
        SILVA_EXPECT(pts_vreg.rule_name() == lexicon.ni_vreg_name,
                     MINOR,
                     "{} expected vreg",
                     pts_vreg);
        retval.push_back(vreg_param_t{
            .vreg_type = SILVA_EXPECT_FWD(get_type(sfp, lexicon, pts_type)),
            .name      = SILVA_EXPECT_FWD(pts_vreg.token()),
        });
      }
      return retval;
    }

    expected_t<void> add_consts(const syntax_farm_ptr_t& sfp,
                                const lexicon_t& lexicon,
                                interpreter_t::func_def_t& func_def,
                                const parse_tree_span_t& pts_consts)
    {
      SILVA_EXPECT(pts_consts.rule_name() == lexicon.ni_consts, MINOR);
      for (const auto pts_const: pts_consts.children_range()) {
        SILVA_EXPECT(pts_const.rule_name() == lexicon.ni_const, MINOR);
        const auto [pts_type, pts_vreg, pts_value] = SILVA_EXPECT_FWD(pts_const.get_children<3>());
        const vreg_type_t type    = SILVA_EXPECT_FWD(get_type(sfp, lexicon, pts_type));
        const token_id_t name     = SILVA_EXPECT_FWD(pts_vreg.token());
        const vreg_value_t value  = SILVA_EXPECT_FWD(eval_value(lexicon, type, pts_value));
        const auto [it, inserted] = func_def.consts.emplace(name, vreg_t{type, value});
        SILVA_EXPECT(inserted, MINOR, "{} const declared twice", pts_const);
      }
      return {};
    }

    expected_t<void> add_stack_slots(const syntax_farm_ptr_t& sfp,
                                     const lexicon_t& lexicon,
                                     interpreter_t::func_def_t& func_def,
                                     const parse_tree_span_t& pts_stack_slots)
    {
      SILVA_EXPECT(pts_stack_slots.rule_name() == lexicon.ni_stack_slots, MINOR);
      for (const auto pts_stack_slot: pts_stack_slots.children_range()) {
        SILVA_EXPECT(pts_stack_slot.rule_name() == lexicon.ni_stack_slot, MINOR);
        const auto [pts_type, pts_vreg] = SILVA_EXPECT_FWD(pts_stack_slot.get_children<2>());
        const vreg_type_t type          = SILVA_EXPECT_FWD(get_type(sfp, lexicon, pts_type));
        const token_id_t name           = SILVA_EXPECT_FWD(pts_vreg.token());
        SILVA_EXPECT(!func_def.consts.contains(name),
                     MINOR,
                     "{} stack slot also declared const",
                     pts_stack_slot);
        const auto [it, inserted] = func_def.stack_slots.emplace(name, type);
        SILVA_EXPECT(inserted, MINOR, "{} stack slot declared twice", pts_stack_slot);
      }
      return {};
    }

    expected_t<void> check_ssa(const lexicon_t& lexicon,
                               const interpreter_t::func_def_t& func_def,
                               const parse_tree_span_t& pts_in,
                               const parse_tree_span_t& pts_bbs)
    {
      hash_set_t<token_id_t> defined;
      const auto define_params = [&](const parse_tree_span_t& pts_params) -> expected_t<void> {
        for (const auto pts_param: pts_params.children_range()) {
          const auto [pts_vreg, pts_type] = SILVA_EXPECT_FWD(pts_param.get_children<2>());
          const token_id_t name           = SILVA_EXPECT_FWD(pts_vreg.token());
          SILVA_EXPECT(!func_def.stack_slots.contains(name),
                       MINOR,
                       "{} parameter also declared stack slot",
                       pts_param);
          SILVA_EXPECT(!func_def.consts.contains(name),
                       MINOR,
                       "{} parameter also declared const",
                       pts_param);
          SILVA_EXPECT(defined.insert(name).second, MINOR, "{} vreg defined twice", pts_param);
        }
        return {};
      };
      const auto define_target = [&](const parse_tree_span_t& pts_target) -> expected_t<void> {
        const auto pts_children = SILVA_EXPECT_FWD(pts_target.get_children_up_to<2>());
        SILVA_EXPECT(pts_children.size >= 1, MINOR);
        const token_id_t name = SILVA_EXPECT_FWD(pts_children[0].token());
        SILVA_EXPECT(!func_def.consts.contains(name), MINOR, "{} assignment to const", pts_target);
        SILVA_EXPECT(!func_def.stack_slots.contains(name),
                     MINOR,
                     "{} assignment to stack slot",
                     pts_target);
        SILVA_EXPECT(defined.insert(name).second,
                     MINOR,
                     "{} vreg assigned more than once",
                     pts_target);
        return {};
      };
      SILVA_EXPECT_FWD(define_params(pts_in));
      for (const auto pts_bb: pts_bbs.children_range()) {
        for (const auto pts_child: pts_bb.children_range()) {
          if (pts_child.rule_name() == lexicon.ni_params) {
            SILVA_EXPECT_FWD(define_params(pts_child));
          }
          else if (pts_child.rule_name() == lexicon.ni_instructions) {
            const auto [pts_insts, pts_term] = SILVA_EXPECT_FWD(pts_child.get_children<2>());
            for (const auto pts_inst: pts_insts.children_range()) {
              const auto [pts_child_inst] = SILVA_EXPECT_FWD(pts_inst.get_children<1>());
              if (pts_child_inst.rule_name() == lexicon.ni_assign) {
                const auto [pts_src, pts_target] =
                    SILVA_EXPECT_FWD(pts_child_inst.get_children<2>());
                SILVA_EXPECT_FWD(define_target(pts_target));
              }
              else if (pts_child_inst.rule_name() == lexicon.ni_call) {
                const auto [pts_name, pts_args, pts_targets] =
                    SILVA_EXPECT_FWD(pts_child_inst.get_children<3>());
                for (const auto pts_target: pts_targets.children_range()) {
                  SILVA_EXPECT_FWD(define_target(pts_target));
                }
              }
            }
          }
        }
      }
      return {};
    }

    expected_t<void> check_stack_slots_assigned(const syntax_farm_ptr_t& sfp,
                                                const lexicon_t& lexicon,
                                                const interpreter_t::func_def_t& func_def,
                                                const parse_tree_span_t& pts_entry)
    {
      hash_set_t<token_id_t> assigned;
      const auto pts_instructions = SILVA_EXPECT_FWD(pts_entry.iterate_to_child(-1));
      SILVA_EXPECT(pts_instructions.rule_name() == lexicon.ni_instructions, MINOR);
      const auto [pts_insts, pts_term] = SILVA_EXPECT_FWD(pts_instructions.get_children<2>());
      for (const auto pts_inst: pts_insts.children_range()) {
        const auto [pts_child] = SILVA_EXPECT_FWD(pts_inst.get_children<1>());
        if (pts_child.rule_name() == lexicon.ni_store) {
          const auto [pts_src, pts_ptr] = SILVA_EXPECT_FWD(pts_child.get_children<2>());
          assigned.insert(SILVA_EXPECT_FWD(pts_ptr.token()));
        }
      }
      for (const auto& [name, type]: func_def.stack_slots) {
        SILVA_EXPECT(assigned.contains(name),
                     MINOR,
                     "{} stack slot '{}' not assigned in basic block 'Entry'",
                     pts_entry,
                     sfp->get(name).str);
      }
      return {};
    }

    static bool is_scope(const interpreter_t::definition_t& def)
    {
      return std::holds_alternative<interpreter_t::scope_def_t>(def);
    }

    expected_t<void>
    register_scope(interpreter_t& interpreter, const lexicon_t& lexicon, const name_id_t scope_name)
    {
      return symbol_register_scope<interpreter_t::scope_def_t>(lexicon,
                                                               interpreter.definitions,
                                                               scope_name,
                                                               lexicon.ti_at,
                                                               is_scope);
    }

    expected_t<void> add_function(interpreter_t& interpreter,
                                  const lexicon_t& lexicon,
                                  const name_id_t scope_name,
                                  const parse_tree_span_t& pts_func)
    {
      const syntax_farm_ptr_t& sfp = interpreter.sfp;
      SILVA_EXPECT(pts_func.rule_name() == lexicon.ni_func, MINOR);
      const auto [pts_name, pts_in, pts_out, pts_body] =
          SILVA_EXPECT_FWD(pts_func.get_children<4>());
      SILVA_EXPECT(pts_name.rule_name() == lexicon.ni_symbol_name, MINOR);
      const name_id_t full_name =
          SILVA_EXPECT_FWD(name_id_definition(lexicon, scope_name, pts_name));
      const name_info_t ni = sfp->get(full_name);
      SILVA_EXPECT(ni.base_name != lexicon.ti_at ||
                       (ni.parent_name.is_valid() && ni.parent_name != lexicon.ni_root),
                   MINOR,
                   "{} '@' function must be inside a scope",
                   pts_name);
      SILVA_EXPECT_FWD(register_scope(interpreter, lexicon, ni.parent_name),
                       "{} when defining function",
                       pts_name);
      SILVA_EXPECT(pts_body.rule_name() == lexicon.ni_body, MINOR);
      interpreter_t::func_def_t func_def{
          .full_name  = full_name,
          .pts        = pts_func,
          .in_params  = SILVA_EXPECT_FWD(get_params(sfp, lexicon, pts_in)),
          .out_params = SILVA_EXPECT_FWD(get_params(sfp, lexicon, pts_out)),
      };
      const auto [pts_consts, pts_stack_slots, pts_bbs] =
          SILVA_EXPECT_FWD(pts_body.get_children<3>());
      SILVA_EXPECT(pts_bbs.rule_name() == lexicon.ni_bbs, MINOR);
      SILVA_EXPECT_FWD(add_consts(sfp, lexicon, func_def, pts_consts));
      SILVA_EXPECT_FWD(add_stack_slots(sfp, lexicon, func_def, pts_stack_slots));
      SILVA_EXPECT_FWD(check_ssa(lexicon, func_def, pts_in, pts_bbs));
      for (const auto pts_child: pts_bbs.children_range()) {
        SILVA_EXPECT(pts_child.rule_name() == lexicon.ni_bb, MINOR);
        const token_id_t bb_name = SILVA_EXPECT_FWD(pts_child.subspan_at(1).token());
        SILVA_EXPECT(!func_def.basic_blocks.empty() || bb_name == lexicon.ti_entry,
                     MINOR,
                     "{} first basic block must be named 'Entry'",
                     pts_child);
        SILVA_EXPECT(bb_name != lexicon.ti_entry ||
                         pts_child.count_children_with(lexicon.ni_params) == 0,
                     MINOR,
                     "{} basic block 'Entry' must not have parameters",
                     pts_child);
        const auto [it, inserted] = func_def.basic_blocks.emplace(bb_name, pts_child);
        SILVA_EXPECT(inserted, MINOR, "{} basic block defined twice", pts_child);
      }
      SILVA_EXPECT_FWD(check_stack_slots_assigned(sfp,
                                                  lexicon,
                                                  func_def,
                                                  func_def.basic_blocks.at(lexicon.ti_entry)));
      const auto [it, inserted] = interpreter.definitions.emplace(full_name, std::move(func_def));
      const string_view_t kind  = is_scope(it->second) ? "scope" : "function";
      SILVA_EXPECT(inserted,
                   MINOR,
                   "{} {} already defined as {}",
                   pts_name,
                   lexicon.name_id_wrap(full_name),
                   kind);
      return {};
    }

    expected_t<void> add_definition(interpreter_t& interpreter,
                                    const lexicon_t& lexicon,
                                    const name_id_t scope_name,
                                    const parse_tree_span_t& pts)
    {
      SILVA_EXPECT(pts.rule_name() == lexicon.ni_definition, MINOR, "{} expected definition", pts);
      const auto [pts_def] = SILVA_EXPECT_FWD(pts.get_children<1>());
      if (pts_def.rule_name() == lexicon.ni_func) {
        return add_function(interpreter, lexicon, scope_name, pts_def);
      }
      SILVA_EXPECT(pts_def.rule_name() == lexicon.ni_scope, MINOR, "{} expected scope", pts_def);
      auto [it, end] = pts_def.children_range();
      SILVA_EXPECT(it != end, MINOR);
      const auto pts_name = *it;
      SILVA_EXPECT(pts_name.rule_name() == lexicon.ni_symbol_name, MINOR);
      const name_id_t name = SILVA_EXPECT_FWD(name_id_definition(lexicon, scope_name, pts_name));
      SILVA_EXPECT_FWD(register_scope(interpreter, lexicon, name),
                       "{} when defining scope",
                       pts_name);
      for (++it; it != end; ++it) {
        SILVA_EXPECT_FWD(add_definition(interpreter, lexicon, name, *it));
      }
      return {};
    }
  }

  interpreter_t::interpreter_t(syntax_farm_ptr_t sfp) : sfp(sfp) {}

  expected_t<void> interpreter_t::add_fir(const parse_tree_span_t pts)
  {
    const auto& lexicon = sfp->get_lexicon<lexicon_t>();
    SILVA_EXPECT(pts.rule_name() == lexicon.ni_fir, MINOR, "{} expected Fir", pts);
    for (const auto pts_def: pts.children_range()) {
      SILVA_EXPECT_FWD(impl::add_definition(*this, lexicon, lexicon.ni_root, pts_def));
    }
    return {};
  }

  expected_t<void> interpreter_t::add_fir_copy(const parse_tree_span_t& pts_ref)
  {
    parse_tree_ptr_t ptp = sfp->add(std::make_unique<parse_tree_t>(pts_ref.copy()));
    return add_fir(ptp->span());
  }

  expected_t<const interpreter_t::func_def_t*> interpreter_t::get_func(const name_id_t name) const
  {
    const auto& lexicon = sfp->get_lexicon<lexicon_t>();
    const auto* def =
        SILVA_EXPECT_FWD(symbol_lookup(lexicon, definitions, name, lexicon.ti_at, impl::is_scope),
                         "unable to find function {}",
                         lexicon.name_id_wrap(name));
    const auto* func_def = std::get_if<func_def_t>(def);
    SILVA_EXPECT(func_def != nullptr, ASSERT);
    return func_def;
  }

  expected_t<array_t<vreg_t>> interpreter_t::apply(const name_id_t name,
                                                   const span_t<const vreg_t> inputs) const
  {
    const auto* func_def = SILVA_EXPECT_FWD(get_func(name));
    impl::executor_t executor(*this, *func_def);
    return executor.run(inputs);
  }
}
