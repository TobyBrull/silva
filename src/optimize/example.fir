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
      Entry:
        4 :: u64_t                -> c_4
        offset * c_4              -> i_0
        i_0 cast_to ptrdiff_t     -> pd_0
        array + pd_0              -> array_0 : ptr_t
        load f32_t *array_0       -> array_val_0
        array_val_0 cast_to f64_t -> rhs
        x0 + rhs                 -> x1
        return

  normal = func ( array: ptr_t, count: u64_t ) -> ( avg: f64_t ):
    mutable f64_t sum
    mutable u64_t i

    Entry:
      0 :: f64_t    -> sum
      0 :: u64_t    -> i
      0 :: u64_t    -> c_0
      count > c_0   -> count_pos : bool_t
      jump Loop if count_pos else Exit

    Loop:
      call Impl.sum_up_value( sum, i, array ) -> ( sum )
      1 :: u64_t      -> c_1
      i + c_1         -> i
      i < count       -> i_true
      jump Loop if i_true else Exit

    Exit:
      count cast_to f64_t -> count_f
      sum / count_f       -> avg
      return

  llvm = func ( array: ptr_t, count: u64_t ) -> ( avg: f64_t ):
    mutable ptr_t mut_array
    mutable u64_t mut_count
    mutable f64_t mut_sum
    mutable u64_t mut_i

    Entry:
      array         -> mut_array
      count         -> mut_count
      0 :: f64_t    -> c_0
      c_0           -> mut_sum
      0 :: u64_t    -> c_1
      c_1           -> mut_i
      jump LoopCond

    LoopCond:
      mut_count         -> count_0
      mut_i             -> i_0
      i_0 < count_0     -> cmp
      jump LoopBody if cmp else Exit

    LoopBody:
      mut_array                 -> array_0
      mut_i                     -> i_1
      4 :: u64_t                -> c_4
      i_1 * c_4                 -> i_2
      i_2 cast_to ptrdiff_t     -> i_3
      array_0 + i_3             -> array_1
      load f32_t *array_1       -> array_val_0
      array_val_0 cast_to f64_t -> array_val_1
      mut_sum                   -> sum_0
      sum_0 + array_val_1       -> sum_1
      sum_1                     -> mut_sum
      jump LoopInc

    LoopInc:
      mut_i                 -> i_4
      1 :: u64_t            -> c_5
      i_4 + c_5             -> i_5
      i_5                   -> mut_i
      jump LoopCond

    Exit:
      mut_sum               -> sum_2
      mut_count             -> count_1
      count_1 cast_to f64_t -> count_2
      sum_2 / count_2       -> avg
      return

  llvm_mem2reg = func ( array: ptr_t, count: u64_t ) -> ( avg: f64_t ):
    Entry:
      0 :: f64_t  -> c_0
      0 :: u64_t  -> c_1
      1 :: u64_t  -> c_2
      4 :: u64_t  -> c_3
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
    mutable f64_t mut_sum

    Entry:
      0 :: f64_t      -> mut_sum
      0 :: u64_t      -> c_1
      count > c_1     -> count_pos_0
      jump Loop(c_1) if count_pos_0 else Shortcut

    Shortcut:
      nan :: f64_t    -> c_2
      jump Exit(c_2)

    Loop( i: u64_t ):
      4 :: u64_t                -> c_3
      1 :: u64_t                -> c_4
      i * c_3                   -> i_1
      i_1 cast_to ptrdiff_t     -> pd_0
      array + pd_0              -> array_0
      load f32_t *array_0       -> array_val_0
      array_val_0 cast_to f64_t -> array_val_1
      mut_sum                   -> sum_0
      sum_0 + array_val_1       -> sum_1
      sum_1                     -> mut_sum
      i + c_4                   -> inc
      inc < count               -> cmp
      jump Loop(inc) if cmp else Exit1

    Exit1:
      mut_sum               -> sum_2
      count cast_to f64_t   -> count_1
      sum_2 / count_1       -> avg_1
      jump Exit(avg_1)

    Exit( avg: f64_t ):
      return

Test:
  @ = func ( n: u64_t ) -> ( r: u64_t ):
    mutable u64_t r

    Entry:
      1 :: u64_t -> r
      1 :: u64_t -> c_1
      n > c_1 -> cond
      jump Recurse if cond else Exit

    Recurse:
      n - c_1 -> n_1
      call Test(n_1) -> (r_1)
      n * r_1 -> r
      jump Exit

    Exit:
      return
