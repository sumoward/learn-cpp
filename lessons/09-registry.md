# 9. The registry: type erasure and views

Run `./build/examples/registry` and open [registry.cpp](../examples/registry.cpp)
and [registry.hpp](../include/ecs/registry.hpp). The view over
`Position, Velocity, Label` visits only things 0, 2 and 4. Which pool
did it walk to find them?

A registry has to hold a `SparseSet<Position>`, a `SparseSet<Velocity>`
and any other type a user invents, in one container. C++ can't put
different types in one `std::vector`, so the registry uses **type
erasure**: every pool derives from [`PoolBase`](../include/ecs/sparse_set.hpp),
a small interface with virtual `remove`, `contains` and `size`. The
registry keeps `std::vector<std::unique_ptr<PoolBase>>`. That is the
same thing Java does for every object, but here only `destroy()` pays
for virtual calls, because it must reach every pool without knowing
their types.

Everything else is static. `pool<T>()` finds the pool by
`type_id<T>()`, a function template with a `static` counter inside.
Each instantiation is a separate function, so `type_id<Position>()`
returns the same number every time and a different one from
`type_id<Velocity>()`. The registry then `static_cast`s the base pointer
back to `SparseSet<T>*`, which is safe because only `SparseSet<T>` is
ever stored at that id.

`registry.view<Ts...>()` builds a `View<Ts...>` that holds a typed
pointer to each pool. Its iterator:

1. Walks the **smallest** pool (`smallest` is a fold expression over
   every pool's size), here `Velocity` with 3 entries.
2. Skips entities missing any other component (`has_all`, another fold:
   `(pool->contains(e) && ...)`).
3. Returns `std::tuple<Entity, Position&, Velocity&, Label&>`, which
   structured bindings unpack into named references.

So `for (auto [entity, position, velocity, label] : ...)` looks like
Python's `for a, b in pairs:`, but `position` is a reference into the
packed array: writing it changes the stored component, and no tuple or
object is allocated. `each(lambda)` does the same with `std::apply`.

The four systems in [fireworks.cpp](../src/fireworks.cpp) are just views:
physics walks `Velocity, Gravity` then `Position, Velocity`; cull walks
`Position`; the renderer walks `Position, Appearance`.

**Try it:** Give every entity a `Velocity` and print the pool sizes:
which pool does the view drive from now? Then, inside the `for` loop,
add `registry.emplace<Velocity>(registry.create(), 0.0F, 0.0F);`. Build
with the asan preset and run `./build/asan/examples/registry`: growing
the pool the view is walking frees the array under it. That is why the
systems collect entities first and change them after the loop.
