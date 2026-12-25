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
