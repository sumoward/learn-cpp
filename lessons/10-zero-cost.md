# 10. Zero cost, undefined behaviour and sanitizers

Run `./build/examples/zero-cost` and open [zero-cost.cpp](../examples/zero-cost.cpp).
Three ways to sum 200,000 positions: a C-style loop over `float*`, an
ECS view with structured bindings, and `std::accumulate` with a lambda.
How far apart are the timings in the optimised (default) build?

**Zero-cost abstraction** means the abstraction costs nothing you
couldn't avoid by hand. The `static_assert`s show part of it: a
`Position` is exactly two floats and an `Entity` is two integers, with
no object header, vtable or boxing. The rest is the optimiser: the view's
iterator, the tuple and the lambda are all templates, so the compiler
sees through them and inlines them into a plain loop. A Java stream or
a Python generator would allocate and dispatch for each element. The
`constexpr Vec2` at the end isn't computed at run time at all.

Timings are noisy, so run it a few times. The view loop does a little
more work (it checks each entity is in the pool), but it's in the same
league as the raw loop, not a multiple of it. Compare with
`./build/debug/examples/zero-cost` after `cmake --preset debug &&
cmake --build --preset debug` to see what the optimiser removes.

The other half of C++'s bargain is that the language trusts you, as C
did. Reading freed memory isn't an exception; it's **undefined
behaviour**, and the program may print garbage, crash, or seem fine.
Open [dangling.cpp](../examples/dangling.cpp): `const int& first =
scores[0]` refers into the vector's buffer, `push_back` grows past the
capacity and frees that buffer, and `first` now dangles. That's the same
bug `lifetime_system` avoids by copying the `Rocket` before `burst()`
adds components.

```sh
./build/examples/dangling --bug         # may print a stale value
cmake --preset asan && cmake --build --preset asan
./build/asan/examples/dangling --bug    # AddressSanitizer: heap-use-after-free
```

AddressSanitizer instruments every memory access in a debug build and
stops at the first bad one with a stack trace; UndefinedBehaviorSanitizer
catches things such as signed overflow. CI runs the whole test suite
under both, then checks that `dangling --bug` is caught. Smart pointers,
RAII, generational handles and spans remove most of these bugs by
design. The sanitizers catch the rest.

**Try it:** In `dangling.cpp`, call `scores.reserve(8)` before taking
the reference and rerun under ASan. Why is it silent now, and why is
that still fragile? Then add `int big = std::numeric_limits<int>::max();
big += 1;` to any example and run it under the asan preset.
