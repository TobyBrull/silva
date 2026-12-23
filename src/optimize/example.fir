# double average(const float *array, size_t count)
# {
#     double sum = 0;
#     for (size_t i = 0; i < count; i++) {
#         sum += array[i];
#     }
#     return sum / count;
# }

average_normal = func ( array: ptr_t, count: u64_t ) -> ( avg: f64_t ):
  [mutable]

  Entry:
    0 :: f64_t    -> sum: mutable f64_t
    0 :: u64_t    -> i: mutable
    0 :: u64_t    -> c_0
    count > c_0   -> count_pos: bool_t
    jump Loop if count_pos else Exit

  Loop:
    4 :: u64_t                -> c_4
    i * c_4                   -> i_0
    i_0 cast_to ptrdiff_t     -> pd_0
    array + pd_0              -> array_0: ptr_t
    load f32_t *array_0       -> array_val_0
    array_val_0 cast_to f64_t -> rhs
    sum + rhs                 -> sum: f64_t
    1 :: u64_t                -> c_1
    i + c_1                   -> i
    i < count                 -> i_true
    jump Loop if i_true else Exit

  Exit:
    count cast_to f64_t -> count_f
    sum / count_f       -> avg
    return

average_llvm = func ( array: ptr_t, count: u64_t ) -> ( avg: f64_t ):
  stack_slot ptr_t -> ss_array
  stack_slot u64_t -> ss_count
  stack_slot f64_t -> ss_sum
  stack_slot u64_t -> ss_i

  Entry:
    store array   -> *ss_array
    store count   -> *ss_count
    0 :: f64_t    -> c_0
    store c_0     -> *ss_sum
    0 :: u64_t    -> c_1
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
    4 :: u64_t                -> c_4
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
    1 :: u64_t            -> c_5
    i_4 + c_5             -> i_5
    store i_5             -> *ss_i
    jump LoopCond

  Exit:
    load f64_t *ss_sum    -> sum_2
    load u64_t *ss_count  -> count_1
    count_1 cast_to f64_t -> count_2
    sum_2 / count_2       -> avg
    return

average_llvm_mem2reg = func ( array: ptr_t, count: u64_t ) -> ( avg: f64_t ):
  [phi]

  Entry:
    0 :: f64_t                      -> c_0
    0 :: u64_t                      -> c_1
    1 :: u64_t                      -> c_2
    4 :: u64_t                      -> c_3
    jump LoopCond

  LoopCond:
    phi (c_0)Entry (add)LoopInc     -> sum_0
    phi (c_1)Entry (inc)LoopInc     -> i_0
    i_0 < count                     -> cmp
    jump LoopBody if cmp else Exit

  LoopBody:
    i_0 * c_3                 -> i_1
    array + i_1               -> array_0
    load f32_t *array_0       -> array_val_0
    array_val_0 cast_to f64_t -> array_val_1
    sum_0 + array_val_1       -> add
    jump LoopInc

  LoopInc:
    i_0 + c_2             -> inc
    jump LoopCond

  Exit:
    count cast_to f64_t   -> count_1
    sum_0 / count_1       -> avg
    return

average_cranelift = func ( array: ptr_t, count: u64_t ) -> ( avg: f64_t ):
  [bb_params]

  stack_slot f64_t      -> ss_sum

  Entry:
    0 :: f64_t      -> c_0
    0 :: u64_t      -> c_1
    store c_0       -> *ss_sum
    count > c_1     -> count_pos_0
    jump Loop(c_1) if count_pos_0 else Shortcut

  Shortcut:
    nan :: f64_t    -> c_2
    jump Exit(c_2)

  Loop( i: u64_t ):
    4 :: u64_t                -> c_3
    1 :: u64_t                -> c_4
    i * c_3                   -> i_1
    array + i_1               -> array_0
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
