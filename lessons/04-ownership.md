# 4. Move semantics and smart pointers

Run `./build/examples/ownership` and open [ownership.cpp](../examples/ownership.cpp).
Part 1 copies a million-element vector and then moves it. Which one
allocated new memory?

Copying by value (lesson 1) would be expensive if every hand-off copied
a buffer. C++11 added **moves**: `std::move(big)` says "I'm finished
with `big`, take its insides". The vector's move constructor copies
three pointers and leaves `big` empty. Returning a local from a function
moves (or elides the copy entirely), so `load()` returning a
`std::unique_ptr` costs nothing.

**Smart pointers** are RAII for heap objects, and their types say who
owns what:

- `std::unique_ptr<T>` has exactly one owner. Copying it does not
  compile; you move it to transfer ownership. It is the same size as a
  raw pointer and frees the object in its destructor. This replaces
  C's `malloc`/`free` pairs.
- `std::shared_ptr<T>` counts its owners and frees the object when the
  last one goes. It is the closest thing to a Java, Python or Ruby
  reference, but the count is exact and the destructor runs immediately,
  not when a collector gets round to it.
- `std::weak_ptr<T>` observes a shared object without keeping it alive,
  which is how you break reference cycles a counting scheme can't free.

Prefer values first, `unique_ptr` second and `shared_ptr` only when
ownership really is shared. The ECS follows that rule:
[`Registry`](../include/ecs/registry.hpp) stores its pools as
`std::vector<std::unique_ptr<PoolBase>>`, so destroying the registry
destroys every pool and every component in it. Moving a `Registry` moves
the vectors, which is why the tests can move one without copying a
single component.

**Try it:** Uncomment `std::unique_ptr<Texture> second = owner;` and
read the error: it names the deleted copy constructor. Then, in part 3,
change `auto another = shared;` to `auto another = std::move(shared);`.
What is `use_count()` now, and is the texture freed any sooner?
