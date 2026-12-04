# float average(const float *array, size_t count)
# {
#     double sum = 0;
#     for (size_t i = 0; i < count; i++) {
#         sum += array[i];
#     }
#     return sum / count;
# }

average_normal = func ( array: ptr_t, count: i32_t ) -> ( avg: f64_t ):
  [no_ss,no_phi,no_bb_param]

  Entry:
    0 as f64_t    -> sum
    0 as i32_t    -> i
    count > 0     -> count_pos: bool_t
    jump Loop if count_pos else Exit

  Loop:
    i * 4                   -> array_i_offset
    array + array_i_offset  -> array_i_ptr: ptr_t
    load f32_t array_i_ptr  -> array_i
    array_i as f64_t        -> rhs
    sum + rhs               -> sum: f64_t
    i + 1                   -> i
    i < count               -> i_true
    jump Loop if i_true else Exit

  Exit:
    count as f64_t  -> count_f
    sum / count_f   -> avg

average_llvm = func ( array: ptr_t, count: i32_t ) -> ( avg: f64_t ):
  [ssa,no_phi,no_bb_param]

  Entry:
    stack_slot ptr_t      -> ss_array
    stack_slot i32_t      -> ss_count
    stack_slot f64_t      -> ss_sum
    stack_slot i32_t      -> ss_i
    store ptr_t *ss_array = array
    store i32_t *ss_count = count
    store f64_t *ss_sum = 0
    store i32_t *ss_i = 0
    jump Loop_Cond

  Loop_Cond:
    load i32_t *ss_count  -> count_0
    load i32_t *ss_i      -> i_0
    count_0 < i_0         -> cmp
    jump Loop_Body if cmp else Exit

  Loop_Body:
    load ptr_t ss_array   -> array_0
    load i32_t ss_i       -> i_1
    i_1 * 4               -> i_2
    array_0 + i_2         -> array_1
    load f32_t array_1    -> array_val_0
    array_val_0 as f64_t  -> array_val_1
    load f64_t ss_sum     -> sum_0
    sum_0 + array_val_1   -> sum_1
    store f64_t *ss_sum = sum_1
    jump Loop_Inc

  Loop_Inc:
    load i32_t ss_i       -> i_3
    i_3 + 1               -> i_4
    store i32_t *ss_i = i_4
    jump Loop_Cond

  Exit:
    load f64_t ss_sum     -> sum_2
    load i32_t ss_count   -> count_1
    count_1 as f64_t      -> count_2
    sum_2 / count_2       -> avg

average_llvm_mem2reg = func ( array: ptr_t, count: i32_t ) -> ( avg: f64_t ):
  [no_ss,ssa,no_bb_param]

  Entry:
    jump Loop_Cond

  Loop_Cond:
    phi (0)Entry (add)Loop_Inc        -> sum_0
    phi i32_t (0)Entry (inc)Loop_Inc  -> i_0
    count < i_0                       -> cmp
    jump Loop_Body if cmp else Exit

  Loop_Body:
    i_0 * 4               -> i_1
    array + i_1           -> array_0
    load f32_t array_0    -> array_val_0
    array_val_0 as f64_t  -> array_val_1
    sum_0 + array_val_1   -> add
    jump Loop_Inc

  Loop_Inc:
    i_0 + 1               -> inc
    jump Loop_Cond

  Exit:
    count as f64_t        -> count_1
    sum_0 / count_1       -> avg

average_cranelift = func ( array: ptr_t, count: i32_t ) -> ( avg: f64_t ):
  [no_phi,ssa]

  Entry:
    stack_slot f64_t      -> ss_sum
    store f64_t *ss_sum = 0
    count > 0             -> count_pos_0
    jump Loop_Init if count_pos_0 else Shortcut

  Shortcut:
    nan                   -> avg
    jump Exit

  Loop_Init:
    jump Loop_Body(0)

  Loop( i: i32_t ):
    i * 4                 -> i_1
    array + i_1           -> array_0
    load f32_t array_0    -> array_val_0
    array_val_0 as f64_t  -> array_val_1
    load f64_t ss_sum     -> sum_0
    sum_0 + array_val_1   -> sum_1
    store f64_t *ss_sum = sum_1
    i_0 + 1               -> inc
    inc < count           -> cmp
    jump Loop(inc) if cmp else Exit_1

  Exit_1:
    load f64_t ss_sum     -> sum_2
    count as f64_t        -> count_1
    sum_2 / count_1       -> avg
    jump Exit

  Exit:
    return
