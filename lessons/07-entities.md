# 7. Entities as handles

Run `./build/examples/entities` and open [entities.cpp](../examples/entities.cpp)
and [entity.hpp](../include/ecs/entity.hpp). After the rocket is
destroyed, the next `create()` returns the same index. Why doesn't the
old handle see the new entity's components?

From here on the lessons read the ECS itself. In an ECS an **entity** is
not an object with fields and methods. It is a number that the
components of one "thing" share. Ours is eight bytes:

```cpp
struct Entity {
    std::uint32_t index;       // which slot
    std::uint32_t generation;  // which occupant of that slot
};
```

[`Registry::create`](../include/ecs/registry.hpp) reuses freed slots
(from `free_`) so the arrays don't grow forever. `destroy` removes the
entity's components and bumps `generations_[index]`. A handle is alive
only while its generation matches the slot's, so the stale `rocket`
handle (generation 0) can't reach the new occupant (generation 1):
`alive()` says false, `try_get` returns `nullptr`, and `emplace` throws.

This is the C++ answer to the dangling pointer from day 2. A raw
`Rocket*` kept after `free` points at whatever reuses that memory, and
C can't tell. A Java or Python reference keeps the dead object alive
instead, which is safe but means "destroyed" objects linger as long as
anything refers to them. A generational handle is cheap to copy (two
integers, compared with a defaulted `operator<=>`), can't keep anything
alive, and can always be checked.

The fireworks systems pass `Entity` values around freely. `lifetime_system`
in [fireworks.cpp](../src/fireworks.cpp) stores expired entities in a
`std::vector<ecs::Entity>` and destroys them after the loop.

**Try it:** Destroy and re-create the same slot three times in a loop
and print each handle. Then call `registry.destroy(rocket)` a second
time and print the return value. Look at `destroy` to see why the
double destroy is harmless here, unlike a double `free` in C.
