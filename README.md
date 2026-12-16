# Learn C++: a fireworks show on a tiny ECS

[![CI](https://github.com/sumoward/learn-cpp/actions/workflows/ci.yml/badge.svg)](https://github.com/sumoward/learn-cpp/actions/workflows/ci.yml) [![C++20](https://img.shields.io/badge/C%2B%2B-20-00599c.svg)](CMakeLists.txt) [![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

Day 3 of the language-a-day series. This C++20 project builds a small
**entity component system** (ECS), the data layout many game engines use,
and drives a terminal fireworks show with it. Rockets rise, burst into
sparks, fall under gravity and fade out, and every one of them is an
entity in packed, cache-friendly arrays.

Day 2 was C: you managed every byte yourself. C++ keeps that control and
that speed but lets types do the bookkeeping. Destructors release
resources (RAII), templates generate code for each type at compile time,
and the standard library gives you containers and algorithms. You get
the convenience of Java, Python or Ruby without a garbage collector or a
runtime type check in the hot loop. That is what "zero-cost abstraction"
means, and this project shows it in practice.

## Clone and run

You'll need CMake 3.21 or newer and a C++20 compiler: GCC 11+, Clang 16+
or Apple Clang from Xcode 16. There are no third-party libraries. On
Ubuntu, install `build-essential cmake`; on macOS, install the command
line tools with `xcode-select --install` and CMake with
`brew install cmake`.

```sh
git clone https://github.com/sumoward/learn-cpp.git
cd learn-cpp
cmake --preset default
cmake --build --preset default
ctest --preset default
./build/fireworks
```

In a terminal the show animates in colour for 120 ticks; press Ctrl-C to
stop early. Try `./build/fireworks --seed 7 --frames 400 --width 100`.
Use `--plain` to print only the last frame, which is what the tests and
CI do. The same seed always gives the same show, on every platform.

## Learning path

Each lesson has code to read, something to notice in the output, and an
experiment to try. Build once with the commands above; the examples land
in `build/examples/`.

| Lesson | Try it |
| --- | --- |
| 1. [Values, references and const](lessons/01-values.md) | `./build/examples/values` |
| 2. [Classes, invariants and operators](lessons/02-classes.md) | `./build/examples/classes` |
| 3. [RAII: destructors do the cleanup](lessons/03-raii.md) | `./build/examples/raii` |
| 4. [Move semantics and smart pointers](lessons/04-ownership.md) | `./build/examples/ownership` |
| 5. [Templates, concepts and constexpr](lessons/05-templates.md) | `./build/examples/templates` |
| 6. [The standard library and lambdas](lessons/06-stl.md) | `./build/examples/stl` |
| 7. [Entities as handles](lessons/07-entities.md) | `./build/examples/entities` |
| 8. [Sparse sets: packed components](lessons/08-sparse-set.md) | `./build/examples/sparse-set` |
| 9. [The registry: type erasure and views](lessons/09-registry.md) | `./build/examples/registry` |
| 10. [Zero cost, undefined behaviour and sanitizers](lessons/10-zero-cost.md) | `./build/examples/zero-cost`, `./build/examples/dangling` |

Lessons 1 to 6 teach the language with small standalone programs.
Lessons 7 to 10 walk through the ECS in [`include/ecs`](include/ecs) and
the show in [`src/fireworks.cpp`](src/fireworks.cpp).

## How the ECS works

An object-oriented game would give each rocket a class with fields and
methods, store pointers to them in a list, and call `update()` on each.
An ECS splits that apart:

- An **entity** is only an id: a slot index and a generation
  ([`entity.hpp`](include/ecs/entity.hpp)).
- A **component** is a plain struct of data, such as `Position`,
  `Velocity` or `Lifetime` ([`fireworks.hpp`](include/fireworks/fireworks.hpp)).
- A **system** is a function that loops over every entity with a given set
  of components, such as `physics_system` for `Position` and `Velocity`.

```text
Registry
 ├─ generations  [0, 1, 0, 0]          one per entity slot
 └─ pools (one SparseSet<T> per component type)
     ├─ Position  dense: [e0 e2 e3]  data: [p0 p2 p3]
     ├─ Velocity  dense: [e2 e0]     data: [v2 v0]
     └─ Rocket    dense: [e3]        data: [r3]

registry.view<Position, Velocity>()  →  walks Velocity (the smaller pool),
                                         skips entities without a Position
```

- [`sparse_set.hpp`](include/ecs/sparse_set.hpp) stores each component
  type in a contiguous `std::vector`, with O(1) add, lookup and remove.
- [`registry.hpp`](include/ecs/registry.hpp) owns the entities and one
  pool per type behind a small virtual interface, and builds views with a
  variadic template. A view yields `[entity, components&...]` tuples, so
  `for (auto [e, position, velocity] : registry.view<Position, Velocity>())`
  reads like Python tuple unpacking but compiles to a tight loop.
- [`fireworks.cpp`](src/fireworks.cpp) has four systems: launch, physics,
  lifetime (which bursts rockets into sparks) and cull, plus a renderer.
  [`main.cpp`](src/main.cpp) parses options and owns the terminal through
  an RAII guard.

This is a teaching ECS. It is single-threaded, and adding or removing a
component while a view over that component is running invalidates the
loop. The systems collect entities first and change them afterwards.

## Project layout

```text
include/ecs/        the header-only ECS (templates live in headers)
include/fireworks/  Vec2, the random generator and the show's components
src/                the systems and the command-line program
examples/           one runnable program per lesson
lessons/            the ten lessons
tests/              unit tests with an 80-line test harness, no dependencies
CMakeLists.txt      targets, warnings and the sanitizer option
CMakePresets.json   named configurations: default, debug, asan
```

CMake is to C++ roughly what Maven or Gradle is to Java, minus the
dependency download: it generates the real build files (Make or Ninja)
for your platform. A preset names a set of options, so
`cmake --preset asan` is a sanitizer build in `build/asan/`.

## Build checks

```sh
ctest --preset default                                        # 35 unit tests, the show and every example
cmake --preset asan && cmake --build --preset asan && ctest --preset asan
```

Every target compiles with `-Wall -Wextra -Wpedantic -Wshadow -Werror`.
The [tests](tests) cover the sparse set, the registry, views, the
systems, rendering, and a 2,000-tick run that checks no entity leaks.
[CI](.github/workflows/ci.yml) builds and tests with GCC and Clang on
Linux and Apple Clang on macOS. A separate job runs everything under
AddressSanitizer and UndefinedBehaviorSanitizer, then checks that the
deliberate bug in [`dangling.cpp`](examples/dangling.cpp) is caught.

## Documentation

- [Project wiki](https://github.com/sumoward/learn-cpp/wiki)
- [Contributing](CONTRIBUTING.md)
- [Security policy](SECURITY.md)
- [Code of Conduct](CODE_OF_CONDUCT.md)

## Licence

MIT — see [LICENSE](LICENSE).
