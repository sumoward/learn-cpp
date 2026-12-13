# 6. The standard library and lambdas

Run `./build/examples/stl` and open [stl.cpp](../examples/stl.cpp). How
many times does `std::views::transform` upper-case a word? Count the
words over three letters, then count the output.

The standard library (still often called the STL) separates three things
that Java and Python fold together: **containers** hold values,
**iterators** say where you are in one, and **algorithms** work on any
container through its iterators. `std::ranges::sort(by_length, ...)`
sorts a vector; the same call sorts a `std::array` or a `std::deque`.

| You know | C++ |
| --- | --- |
| Python `list`, Java `ArrayList`, JS array | `std::vector<T>` (contiguous) |
| Python `dict`, Java `HashMap`, JS object | `std::unordered_map<K, V>` |
| Java `TreeMap` | `std::map<K, V>` (sorted) |
| `sorted(xs, key=...)`, `Array.sort` | `std::ranges::sort(xs, comparator)` |
| `reduce`, `inject` | `std::accumulate` |
| Java streams, Python generators | `std::views::filter`, `transform`, `take` |

**Lambdas** are `[captures](params) { body }`. The capture list is the
part other languages don't have: `[&threshold]` borrows a local by
reference, `[=]` copies, `[]` captures nothing. That choice matters
because there is no garbage collector to keep a captured variable alive
for you. Each lambda has its own unique type, so an algorithm that takes
one is instantiated for it and the call is inlined, unlike a Java
`Comparator` interface call or a Python function object.

**Views are lazy.** The pipeline in the example does nothing until the
`for` loop pulls values through it, and `take(3)` stops it after three
words, so the remaining words are never upper-cased.

The fireworks systems use the same pieces:
[`fireworks.cpp`](../src/fireworks.cpp) collects expired entities into a
`std::vector`, `physics_system` hands a capturing lambda (`[dt]`) to
`view.each`, and [test_view.cpp](../tests/test_view.cpp) runs a
`std::views::transform | filter` pipeline over an ECS view.

**Try it:** Print `words.capacity()` after each `push_back`. How does a
vector grow? Then change `[&threshold]` to `[threshold]`, set
`threshold = 10;` after the lambda is created but before it is called
(move the lambda into a variable), and compare the results.
