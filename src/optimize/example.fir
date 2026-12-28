# double average(const float *array, size_t count)
# {
#     double sum = 0;
#     for (size_t i = 0; i < count; i++) {
#         sum += array[i];
#     }
#     return sum / count;
# }

Test.Average:
  Impl:
    sum_up_value = func ( x0: f64_t, offset: u64_t, array: ptr_t ) -> ( x1: f64_t ):
      const u64_t c_4 = 4

      Entry:
        offset * c_4              -> i_0
        i_0 cast_to ptrdiff_t     -> pd_0
        array + pd_0              -> array_0 : ptr_t
        load f32_t *array_0       -> array_val_0
        array_val_0 cast_to f64_t -> rhs
        x0 + rhs                 -> x1
        return

  normal = func ( array: ptr_t, count: u64_t ) -> ( avg: f64_t ):
    const f64_t c_0 = 0
    const u64_t c_1 = 0
    const u64_t c_2 = 1

    stack_slot f64_t ss_sum
    stack_slot u64_t ss_i

    Entry:
      store c_0     -> *ss_sum
      store c_1     -> *ss_i
      count > c_1   -> count_pos : bool_t
      jump Loop if count_pos else Exit

    Loop:
      load f64_t *ss_sum  -> sum_0
      load u64_t *ss_i    -> i_0
      call Impl.sum_up_value( sum_0, i_0, array ) -> ( sum_1 )
      store sum_1         -> *ss_sum
      i_0 + c_2           -> i_1
      store i_1           -> *ss_i
      i_1 < count         -> i_true
      jump Loop if i_true else Exit

    Exit:
      load f64_t *ss_sum  -> sum_2
      count cast_to f64_t -> count_f
      sum_2 / count_f     -> avg
      return

  llvm = func ( array: ptr_t, count: u64_t ) -> ( avg: f64_t ):
    const f64_t c_0 = 0
    const u64_t c_1 = 0
    const u64_t c_4 = 4
    const u64_t c_5 = 1

    stack_slot ptr_t ss_array
    stack_slot u64_t ss_count
    stack_slot f64_t ss_sum
    stack_slot u64_t ss_i

    Entry:
      store array   -> *ss_array
      store count   -> *ss_count
      store c_0     -> *ss_sum
      store c_1     -> *ss_i
      jump LoopCond

    LoopCond:
      load u64_t *ss_count  -> count_0
      load u64_t *ss_i      -> i_0
      i_0 < count_0         -> cmp
      jump LoopBody if cmp else Exit

    LoopBody:
      load ptr_t *ss_array      -> array_0
      load u64_t *ss_i          -> i_1
      i_1 * c_4                 -> i_2
      i_2 cast_to ptrdiff_t     -> i_3
      array_0 + i_3             -> array_1
      load f32_t *array_1       -> array_val_0
      array_val_0 cast_to f64_t -> array_val_1
      load f64_t *ss_sum        -> sum_0
      sum_0 + array_val_1       -> sum_1
      store sum_1               -> *ss_sum
      jump LoopInc

    LoopInc:
      load u64_t *ss_i      -> i_4
      i_4 + c_5             -> i_5
      store i_5             -> *ss_i
      jump LoopCond

    Exit:
      load f64_t *ss_sum    -> sum_2
      load u64_t *ss_count  -> count_1
      count_1 cast_to f64_t -> count_2
      sum_2 / count_2       -> avg
      return

  llvm_mem2reg = func ( array: ptr_t, count: u64_t ) -> ( avg: f64_t ):
    const f64_t c_0 = 0
    const u64_t c_1 = 0
    const u64_t c_2 = 1
    const u64_t c_3 = 4

    Entry:
      jump LoopCond(c_0, c_1)

    LoopCond( sum_0: f64_t, i_0: u64_t ):
      i_0 < count               -> cmp
      jump LoopBody if cmp else Exit

    LoopBody:
      i_0 * c_3                 -> i_1
      i_1 cast_to ptrdiff_t     -> pd_0
      array + pd_0              -> array_0
      load f32_t *array_0       -> array_val_0
      array_val_0 cast_to f64_t -> array_val_1
      sum_0 + array_val_1       -> add
      jump LoopInc

    LoopInc:
      i_0 + c_2             -> inc
      jump LoopCond(add, inc)

    Exit:
      count cast_to f64_t   -> count_1
      sum_0 / count_1       -> avg
      return

  cranelift = func ( array: ptr_t, count: u64_t ) -> ( avg: f64_t ):
    const f64_t c_0 = 0
    const u64_t c_1 = 0
    const f64_t c_2 = nan
    const u64_t c_3 = 4
    const u64_t c_4 = 1

    stack_slot f64_t ss_sum

    Entry:
      store c_0       -> *ss_sum
      count > c_1     -> count_pos_0
      jump Loop(c_1) if count_pos_0 else Shortcut

    Shortcut:
      jump Exit(c_2)

    Loop( i: u64_t ):
      i * c_3                   -> i_1
      i_1 cast_to ptrdiff_t     -> pd_0
      array + pd_0              -> array_0
      load f32_t *array_0       -> array_val_0
      array_val_0 cast_to f64_t -> array_val_1
      load f64_t *ss_sum        -> sum_0
      sum_0 + array_val_1       -> sum_1
      store sum_1               -> *ss_sum
      i + c_4                   -> inc
      inc < count               -> cmp
      jump Loop(inc) if cmp else Exit1

    Exit1:
      load f64_t *ss_sum    -> sum_2
      count cast_to f64_t   -> count_1
      sum_2 / count_1       -> avg_1
      jump Exit(avg_1)

    Exit( avg: f64_t ):
      return

Test:
  @ = func ( n: u64_t ) -> ( r: u64_t ):
    const u64_t c_1 = 1

    stack_slot u64_t ss_r

    Entry:
      store c_1 -> *ss_r
      n > c_1 -> cond
      jump Recurse if cond else Exit

    Recurse:
      n - c_1 -> n_1
      call Test(n_1) -> (r_1)
      n * r_1 -> r_2
      store r_2 -> *ss_r
      jump Exit

    Exit:
      load u64_t *ss_r -> r
      return

# Figure 5 of Cytron et al., "Efficiently Computing Static Single Assignment Form and the Control
# Dependence Graph". The numbers are the basic blocks. The values of the conditions P, Q, R, S, T are
# read one after the other from "conds", and "print" appends to "out".
#
# I = 1                 (1)
# J = 1                 (1)
# K = 1                 (1)
# L = 1                 (1)
# repeat                (2)
#   if (P)              (2)
#     then do           (3)
#       J = I           (3)
#       if (Q)          (3)
#         then L = 2    (4)
#         else L = 3    (5)
#       K = K + 1       (6)
#     end               (6)
#     else K = K + 2    (7)
#   print(I,J,K,L)      (8)
#   repeat              (9)
#     if (R)            (9)
#       then L = L + 4  (10)
#   until (S)           (11)
#   I = I + 6           (12)
# until (T)             (12)

Test.Cytron:
  Impl:
    next_cond = func ( ss_conds: ptr_t ) -> ( cond: bool_t ):
      const ptrdiff_t c_1 = 1

      Entry:
        load ptr_t *ss_conds  -> conds_0
        load bool_t *conds_0  -> cond
        conds_0 + c_1         -> conds_1
        store conds_1         -> *ss_conds
        return

    print = func ( ss_out: ptr_t, i: u64_t, j: u64_t, k: u64_t, l: u64_t ) -> ():
      const ptrdiff_t c_8 = 8

      Entry:
        load ptr_t *ss_out  -> out_0
        store i             -> *out_0
        out_0 + c_8         -> out_1
        store j             -> *out_1
        out_1 + c_8         -> out_2
        store k             -> *out_2
        out_2 + c_8         -> out_3
        store l             -> *out_3
        out_3 + c_8         -> out_4
        store out_4         -> *ss_out
        return

  fig_5 = func ( conds: ptr_t, out: ptr_t ) -> ():
    const u64_t c_1 = 1
    const u64_t c_2 = 2
    const u64_t c_3 = 3
    const u64_t c_4 = 4
    const u64_t c_6 = 6

    stack_slot ptr_t ss_conds
    stack_slot ptr_t ss_out
    stack_slot u64_t ss_i
    stack_slot u64_t ss_j
    stack_slot u64_t ss_k
    stack_slot u64_t ss_l

    Entry:
      store conds -> *ss_conds
      store out   -> *ss_out
      jump B1

    B1:
      store c_1 -> *ss_i
      store c_1 -> *ss_j
      store c_1 -> *ss_k
      store c_1 -> *ss_l
      jump B2

    B2:
      call Impl.next_cond(ss_conds) -> (p)
      jump B3 if p else B7

    B3:
      load u64_t *ss_i -> i_0
      store i_0        -> *ss_j
      call Impl.next_cond(ss_conds) -> (q)
      jump B4 if q else B5

    B4:
      store c_2 -> *ss_l
      jump B6

    B5:
      store c_3 -> *ss_l
      jump B6

    B6:
      load u64_t *ss_k -> k_0
      k_0 + c_1        -> k_1
      store k_1        -> *ss_k
      jump B8

    B7:
      load u64_t *ss_k -> k_2
      k_2 + c_2        -> k_3
      store k_3        -> *ss_k
      jump B8

    B8:
      load u64_t *ss_i -> i_1
      load u64_t *ss_j -> j_0
      load u64_t *ss_k -> k_4
      load u64_t *ss_l -> l_0
      call Impl.print(ss_out, i_1, j_0, k_4, l_0) -> ()
      jump B9

    B9:
      call Impl.next_cond(ss_conds) -> (r)
      jump B10 if r else B11

    B10:
      load u64_t *ss_l -> l_1
      l_1 + c_4        -> l_2
      store l_2        -> *ss_l
      jump B11

    B11:
      call Impl.next_cond(ss_conds) -> (s)
      jump B12 if s else B9

    B12:
      load u64_t *ss_i -> i_2
      i_2 + c_6        -> i_3
      store i_3        -> *ss_i
      call Impl.next_cond(ss_conds) -> (t)
      jump Exit if t else B2

    Exit:
      return
