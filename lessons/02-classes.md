# 2. Classes, invariants and operators

Run `./build/examples/classes` and open [classes.cpp](../examples/classes.cpp).
Why does `Fraction(6, 8)` print as `3/4`, and why can `==` be defaulted?

A class bundles data with the rules that keep it valid. `Fraction` keeps
its fields `private` and normalises them in the constructor: lowest
terms, positive denominator. Every operator builds a new `Fraction`
through that constructor, so no `Fraction` in the program can break the
rule. Because equal fractions are stored identically, the compiler can
write `operator==` for you (`= default`), comparing field by field.

Things to notice, by contrast with languages you know:

- **Operators are ordinary functions.** `a + b` calls
  `operator+(a, b)`. Ruby lets you define `+` too; Java and C don't.
  `operator<=>` (the "spaceship") gives you `<`, `<=`, `>` and `>=` in one
  definition, like Java's `compareTo` or Ruby's `<=>`.
- **`constexpr` constructors and operators** mean the compiler can run
  them. The two `static_assert` lines are tests that execute while the
  program compiles; a wrong answer is a build error.
- **Constructors convert.** `half + 1` works because a `long` silently
  becomes `Fraction(1)`. Mark a constructor `explicit` when that is not
  what you want; `Noisy` in lesson 3 does.
- **Errors are exceptions,** as in Java, Python and Ruby, not return
  codes as in C. `std::invalid_argument` is a standard exception type.

The fireworks code uses the same tools with less ceremony:
[`Vec2`](../include/fireworks/vec2.hpp) is a struct with `+=`, `+`, `*`
and a defaulted `==`, checked by `static_assert`, and
[`Entity`](../include/ecs/entity.hpp) defaults `<=>`.

**Try it:** Add `explicit` before the `Fraction` constructor and
rebuild. Which line in `main` stops compiling? Then add a
`friend constexpr Fraction operator-(Fraction a, Fraction b)` and a
`static_assert` that proves `Fraction(1, 2) - Fraction(1, 3) == Fraction(1, 6)`.
