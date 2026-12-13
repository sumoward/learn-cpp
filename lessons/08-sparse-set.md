# 8. Sparse sets: packed components

Run `./build/examples/sparse-set` and open [sparse-set.cpp](../examples/sparse-set.cpp)
and [sparse_set.hpp](../include/ecs/sparse_set.hpp). After removing 2,
why is "four" now second in the data array?

Each component type lives in its own `SparseSet<T>`, three vectors:

```text
sparse_  index → position     [-, -, 1, -, 3, -, -, 0, -, 2]
dense_   position → entity    [e7, e2, e9, e4]
data_    position → T         ["seven", "two", "nine", "four"]
```

- **Lookup** is two array reads: `sparse_[e.index]` gives a position,
  and `dense_[pos] == e` confirms the generation matches. No hashing.
- **Insert** appends to `dense_` and `data_` and records the position.
- **Remove** moves the last element into the hole and pops the back
  (swap-and-pop), so `data_` never has gaps. That is why "four" moved.
  Order isn't preserved, which an ECS doesn't need.

The point is `data_`: every `Position` in the show sits next to the
next one in memory, so a system that reads positions streams through
one contiguous block. The CPU's cache and prefetcher love that. In Java,
an `ArrayList<Position>` is an array of pointers to objects scattered
across the heap; Python and Ruby lists are the same. C++ stores the
values themselves because of lesson 1.

C++ features doing the work here:

- `std::span<const T>` (from `components()`) is a pointer and a length
  with bounds-aware iteration, the safe version of C's `(T*, size_t)`.
- `emplace` forwards its arguments (`std::forward<Args>(args)...`) so a
  component is built in place, and `make` uses `if constexpr` to call
  a constructor or brace-initialise a plain struct, whichever fits.
- `remove` uses `std::move` so moving a `std::string` or `unique_ptr`
  component is a pointer swap, not a copy. The tests store a move-only
  component to prove it.

**Try it:** Insert entity index 1000 and print `names.size()`. Which of
the three vectors grew to 1001 entries? Then remove "seven" (the first
element) and predict the new order before you run it.
