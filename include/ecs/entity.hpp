#pragma once

#include <compare>
#include <cstdint>
#include <limits>

namespace ecs {

// An entity is only a name: a slot index plus a generation counter.
// When a slot is reused its generation goes up, so an old handle to the
// same slot no longer compares equal to the live one.
struct Entity {
    std::uint32_t index = std::numeric_limits<std::uint32_t>::max();
    std::uint32_t generation = 0;

    friend constexpr auto operator<=>(const Entity&, const Entity&) = default;
};

inline constexpr Entity null_entity{};

}  // namespace ecs
