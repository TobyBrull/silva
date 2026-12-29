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
    sum_up_value = func ( sum_0: f64_t, i: u64_t, p_array: ptr_t ) -> ( sum_1: f64_t ):
      const u64_t c_4 = 4

      Entry:
        i * c_4                  -> offset
        offset cast_to ptrdiff_t -> offset_pd
        p_array + offset_pd      -> p_elem : ptr_t
        load f32_t *p_elem       -> elem
        elem cast_to f64_t       -> elem_f64
        sum_0 + elem_f64         -> sum_1
        return

  normal = func ( p_array: ptr_t, count: u64_t ) -> ( avg: f64_t ):
    const f64_t c_0_f64 = 0
    const u64_t c_0 = 0
    const u64_t c_1 = 1

    stack_slot f64_t sp_sum
    stack_slot u64_t sp_i

    Entry:
      store c_0_f64 -> *sp_sum
      store c_0     -> *sp_i
      count > c_0   -> cond_0 : bool_t
      jump Loop if cond_0 else Exit

    Loop:
      load f64_t *sp_sum -> sum_0
      load u64_t *sp_i   -> i_0
      call Impl.sum_up_value(sum_0, i_0, p_array) -> (sum_1)
      store sum_1        -> *sp_sum
      i_0 + c_1          -> i_1
      store i_1          -> *sp_i
      i_1 < count        -> cond_1
      jump Loop if cond_1 else Exit

    Exit:
      load f64_t *sp_sum  -> sum_2
      count cast_to f64_t -> count_f64
      sum_2 / count_f64   -> avg
      return

  llvm = func ( p_array: ptr_t, count: u64_t ) -> ( avg: f64_t ):
    const f64_t c_0_f64 = 0
    const u64_t c_0 = 0
    const u64_t c_1 = 1
    const u64_t c_4 = 4

    stack_slot ptr_t sp_p_array
    stack_slot u64_t sp_count
    stack_slot f64_t sp_sum
    stack_slot u64_t sp_i

    Entry:
      store p_array -> *sp_p_array
      store count   -> *sp_count
      store c_0_f64 -> *sp_sum
      store c_0     -> *sp_i
      jump LoopCond

    LoopCond:
      load u64_t *sp_count -> count_0
      load u64_t *sp_i     -> i_0
      i_0 < count_0        -> cond
      jump LoopBody if cond else Exit

    LoopBody:
      load ptr_t *sp_p_array   -> p_array_0
      load u64_t *sp_i         -> i_1
      i_1 * c_4                -> offset
      offset cast_to ptrdiff_t -> offset_pd
      p_array_0 + offset_pd    -> p_elem
      load f32_t *p_elem       -> elem
      elem cast_to f64_t       -> elem_f64
      load f64_t *sp_sum       -> sum_0
      sum_0 + elem_f64         -> sum_1
      store sum_1              -> *sp_sum
      jump LoopInc

    LoopInc:
      load u64_t *sp_i -> i_2
      i_2 + c_1        -> i_3
      store i_3        -> *sp_i
      jump LoopCond

    Exit:
      load f64_t *sp_sum    -> sum_2
      load u64_t *sp_count  -> count_1
      count_1 cast_to f64_t -> count_f64
      sum_2 / count_f64     -> avg
      return

  llvm_mem2reg = func ( p_array: ptr_t, count: u64_t ) -> ( avg: f64_t ):
    const f64_t c_0_f64 = 0
    const u64_t c_0 = 0
    const u64_t c_1 = 1
    const u64_t c_4 = 4

    Entry:
      jump LoopCond(c_0_f64, c_0)

    LoopCond( sum_0: f64_t, i_0: u64_t ):
      i_0 < count -> cond
      jump LoopBody if cond else Exit

    LoopBody:
      i_0 * c_4                -> offset
      offset cast_to ptrdiff_t -> offset_pd
      p_array + offset_pd      -> p_elem
      load f32_t *p_elem       -> elem
      elem cast_to f64_t       -> elem_f64
      sum_0 + elem_f64         -> sum_1
      jump LoopInc

    LoopInc:
      i_0 + c_1 -> i_1
      jump LoopCond(sum_1, i_1)

    Exit:
      count cast_to f64_t -> count_f64
      sum_0 / count_f64   -> avg
      return

  cranelift = func ( p_array: ptr_t, count: u64_t ) -> ( avg: f64_t ):
    const f64_t c_0_f64 = 0
    const f64_t c_nan_f64 = nan
    const u64_t c_0 = 0
    const u64_t c_1 = 1
    const u64_t c_4 = 4

    stack_slot f64_t sp_sum

    Entry:
      store c_0_f64 -> *sp_sum
      count > c_0   -> cond_0
      jump Loop(c_0) if cond_0 else Shortcut

    Shortcut:
      jump Exit(c_nan_f64)

    Loop( i_0: u64_t ):
      i_0 * c_4                -> offset
      offset cast_to ptrdiff_t -> offset_pd
      p_array + offset_pd      -> p_elem
      load f32_t *p_elem       -> elem
      elem cast_to f64_t       -> elem_f64
      load f64_t *sp_sum       -> sum_0
      sum_0 + elem_f64         -> sum_1
      store sum_1              -> *sp_sum
      i_0 + c_1                -> i_1
      i_1 < count              -> cond_1
      jump Loop(i_1) if cond_1 else Exit1

    Exit1:
      load f64_t *sp_sum  -> sum_2
      count cast_to f64_t -> count_f64
      sum_2 / count_f64   -> avg_0
      jump Exit(avg_0)

    Exit( avg: f64_t ):
      return

Test:
  @ = func ( n: u64_t ) -> ( r: u64_t ):
    const u64_t c_1 = 1

    stack_slot u64_t sp_r

    Entry:
      store c_1 -> *sp_r
      n > c_1   -> cond
      jump Recurse if cond else Exit

    Recurse:
      n - c_1   -> n_0
      call Test(n_0) -> (r_0)
      n * r_0   -> r_1
      store r_1 -> *sp_r
      jump Exit

    Exit:
      load u64_t *sp_r -> r
      return

# Figure 5 of Cytron et al., "Efficiently Computing Static Single Assignment Form and the Control
# Dependence Graph". The numbers are the basic blocks, where (1) is "Entry". The values of the
# conditions P, Q, R, S, T are read one after the other from "conds", and "print" appends to "out".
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
    next_cond = func ( pp_conds: ptr_t ) -> ( cond: bool_t ):
      const ptrdiff_t c_1_pd = 1

      Entry:
        load ptr_t *pp_conds   -> p_conds_0
        load bool_t *p_conds_0 -> cond
        p_conds_0 + c_1_pd     -> p_conds_1
        store p_conds_1        -> *pp_conds
        return

    print = func ( pp_out: ptr_t, i: u64_t, j: u64_t, k: u64_t, l: u64_t ) -> ():
      const ptrdiff_t c_8_pd = 8

      Entry:
        load ptr_t *pp_out -> p_out_0
        store i            -> *p_out_0
        p_out_0 + c_8_pd   -> p_out_1
        store j            -> *p_out_1
        p_out_1 + c_8_pd   -> p_out_2
        store k            -> *p_out_2
        p_out_2 + c_8_pd   -> p_out_3
        store l            -> *p_out_3
        p_out_3 + c_8_pd   -> p_out_4
        store p_out_4      -> *pp_out
        return

  fig_5 = func ( p_conds: ptr_t, p_out: ptr_t ) -> ():
    const u64_t c_1 = 1
    const u64_t c_2 = 2
    const u64_t c_3 = 3
    const u64_t c_4 = 4
    const u64_t c_6 = 6

    stack_slot ptr_t sp_p_conds
    stack_slot ptr_t sp_p_out
    stack_slot u64_t sp_i
    stack_slot u64_t sp_j
    stack_slot u64_t sp_k
    stack_slot u64_t sp_l

    Entry:
      store p_conds -> *sp_p_conds
      store p_out   -> *sp_p_out
      store c_1     -> *sp_i
      store c_1     -> *sp_j
      store c_1     -> *sp_k
      store c_1     -> *sp_l
      jump B2

    B2:
      call Impl.next_cond(sp_p_conds) -> (p)
      jump B3 if p else B7

    B3:
      load u64_t *sp_i -> i_0
      store i_0        -> *sp_j
      call Impl.next_cond(sp_p_conds) -> (q)
      jump B4 if q else B5

    B4:
      store c_2 -> *sp_l
      jump B6

    B5:
      store c_3 -> *sp_l
      jump B6

    B6:
      load u64_t *sp_k -> k_0
      k_0 + c_1        -> k_1
      store k_1        -> *sp_k
      jump B8

    B7:
      load u64_t *sp_k -> k_2
      k_2 + c_2        -> k_3
      store k_3        -> *sp_k
      jump B8

    B8:
      load u64_t *sp_i -> i_1
      load u64_t *sp_j -> j_0
      load u64_t *sp_k -> k_4
      load u64_t *sp_l -> l_0
      call Impl.print(sp_p_out, i_1, j_0, k_4, l_0) -> ()
      jump B9

    B9:
      call Impl.next_cond(sp_p_conds) -> (r)
      jump B10 if r else B11

    B10:
      load u64_t *sp_l -> l_1
      l_1 + c_4        -> l_2
      store l_2        -> *sp_l
      jump B11

    B11:
      call Impl.next_cond(sp_p_conds) -> (s)
      jump B12 if s else B9

    B12:
      load u64_t *sp_i -> i_2
      i_2 + c_6        -> i_3
      store i_3        -> *sp_i
      call Impl.next_cond(sp_p_conds) -> (t)
      jump Exit if t else B2

    Exit:
      return
