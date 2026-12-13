# 1. Values, references and const

Run `./build/examples/values` and open [values.cpp](../examples/values.cpp).
After `Point b = a;` and `b.x = 50;`, why does `a.x` still print 1?

In C++ a variable *is* the object, not a reference to one. Assigning a
`Point`, a `std::string` or a `std::vector` copies it, field by field or
element by element. That is the opposite of Java, JavaScript, Python and
Ruby, where `b = a` makes two names for one object on the heap. It is
the same rule C uses for structs, extended to every type, including
strings and containers that own heap memory.

When you want to share instead of copy, say so in the type:

- `Point&` is a **reference**: another name for an existing object. It
  must be bound when it is declared, can't be null, and can't be pointed
  at something else later. `nudge_ref` changes the caller's `a`;
  `nudge_copy` changes only its own copy.
- `const std::vector<int>&` is the everyday way to pass something big
  without copying it. The `const` is enforced by the compiler, so `sum`
  cannot modify `numbers` even by accident.
- `Point*` is the C pointer, still available for when "no object" (null)
  is a real answer.

Copying by default sounds slow, but it is what lets the compiler keep a
`Vec2` in two registers ([vec2.hpp](../include/fireworks/vec2.hpp)) and
lets a `std::vector<Position>` hold its positions side by side in
memory instead of as a list of pointers. Lesson 8 depends on it.

**Try it:** Change `nudge_copy(Point p)` to `nudge_copy(const Point& p)`
and rebuild. Read the compiler error. Then add `numbers.push_back(5);`
to `main` after `numbers` is declared. Why doesn't that compile either,
and what would you change to allow it?
