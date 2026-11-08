const pi = 3.14159

type point = ( x : f32_t , y : f32_t )

func in_ssa_form = ( x : usize_t , y : isize_t ) -> ( i32_t , bool_t )
  preamble
    sum1 = x + y
    v00 = i64_t :: arg.0
    v01 = i64_t :: arg.1
    sum2 = v00 + v01
    v02 = x * y
    cnd = sum2 < prod
    jmp Block1(sum2, prod) if cnd else Block2(prod)

  Block1 ( a: i32_t, b: i32_t )
    rv = a < b
    ret (a, c)

  Block2 ( i32_t )
    res = arg + 100
    ret (res, 1)

func not_in_ssa_form = ( i32_t , i32_t , i32_t ) -> i32_t
  entry_node
    mut sum = i32_t :: 0
    sum = sum + arg.0
    sum = sum + arg.1
    sum = sum + arg.2
    jmp Block0(sum, arg.0)

  Block0 ( i32_t, i32_t )
    c = b
    d = a
    ret sum

func phi_function_allowed = i32_t -> i32_t
  preamble
    cnd = arg < 0
    i32_t x = arg
    jmp Block1 x if cnd else Block2 arg

  B_1 i32_t
    x1 = x
    jmp B_3

  B_2 i32_t
    x2 = neg x
    jmp B_3

  B_3
    x = phi (x1)B_1 (x2)B_2
    ret (x, 3)

func pythonic = ( x : i4_t , p : ptr_t , o : obj_t )
  preamble
    *p = x

    p1 = stack_alloc i32_t
    p2 = stack_alloc_dyn 5

# heap
# context
# errors
