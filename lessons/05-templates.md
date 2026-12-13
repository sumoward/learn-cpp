# 5. Templates, concepts and constexpr

Run `./build/examples/templates` and open [templates.cpp](../examples/templates.cpp).
`Stack<int, 3>` refuses the fourth push. Where is its storage, and how
does the compiler know its size?

A **template** is a recipe the compiler fills in for each type you use.
`largest(3, 7)` and `largest(std::string, std::string)` become two
separate functions, each compiled for its own type. Java generics work
differently: they erase `T` to `Object`, so a `List<Integer>` holds
boxed pointers. A C++ `std::vector<int>` holds real `int`s. Python and
Ruby check types at run time as each call happens; C++ checks every
instantiation at compile time. C has no equivalent except macros and
`void*`.

- **Value parameters.** `Stack<T, Capacity>` takes a number as well as a
  type. The array lives inside the object, so a `Stack<int, 3>` on the
  stack never touches the heap. `std::array` works the same way.
- **Concepts** (`template <Ordered T>`) state what a template needs.
  Without one, a bad argument produces an error from deep inside the
  function body. With one, the error says the argument doesn't satisfy
  `Ordered`.
- **`if constexpr`** picks a branch at compile time, so `describe<int>`
  contains only the integer code.
- **`constexpr` functions** run in the compiler when their inputs are
  known, so `factorial(20)` is a constant baked into the binary.
- **Variadic templates** take any number of types. The fold expression
  `(values + ... + 0)` expands to `v1 + (v2 + (v3 + 0))`.

The ECS is built from these.
[`registry.view<Position, Velocity>()`](../include/ecs/registry.hpp) is a
variadic template; the `Component` concept rejects types that can't be
stored (try `registry.emplace<const int>`); `View::smallest` uses a fold
expression over every requested pool.

**Try it:** Uncomment `largest(std::cout, std::cout);` and read the
error. Then add `static_assert(factorial(5) == 121);` and rebuild:
the program never runs, because the compiler executed `factorial` and
caught the mistake.
