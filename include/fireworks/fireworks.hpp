#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "ecs/registry.hpp"
#include "fireworks/random.hpp"
#include "fireworks/vec2.hpp"

namespace fireworks {

// Components are plain structs: data only, no behaviour.
struct Position {
    Vec2 value;
};

struct Velocity {
    Vec2 value;
};

// Tag-like component: only entities that have it fall.
struct Gravity {
    float strength = 9.0F;
};

struct Lifetime {
    int ticks_left = 0;
};

// A rocket bursts into sparks when its lifetime runs out.
struct Rocket {
    int sparks = 24;
    int colour = 0;
};

struct Appearance {
    char glyph = '*';
    int colour = 0;
};

struct Config {
    int width = 60;
    int height = 20;
    int launch_every = 6;
    float dt = 0.1F;
    std::uint64_t seed = 2026;
};

struct Stats {
    std::size_t rockets_launched = 0;
    std::size_t sparks_created = 0;
    std::size_t entities_destroyed = 0;
};

// Systems are free functions over the registry. Each one asks for exactly
// the components it needs through a view.
void launch_system(ecs::Registry& registry, Rng& rng, const Config& config, Stats& stats);
void physics_system(ecs::Registry& registry, float dt);
void lifetime_system(ecs::Registry& registry, Rng& rng, Stats& stats);
void cull_system(ecs::Registry& registry, const Config& config, Stats& stats);

// Draws every entity with a Position and an Appearance into a text frame.
// With colour on, each glyph is wrapped in an ANSI escape sequence.
[[nodiscard]] std::string render(ecs::Registry& registry, const Config& config, bool colour);

class Show {
public:
    explicit Show(Config config);

    void step();
    [[nodiscard]] std::string frame(bool colour) { return render(registry_, config_, colour); }

    [[nodiscard]] long tick() const noexcept { return tick_; }
    [[nodiscard]] const Stats& stats() const noexcept { return stats_; }
    [[nodiscard]] ecs::Registry& registry() noexcept { return registry_; }
    [[nodiscard]] const Config& config() const noexcept { return config_; }

private:
    Config config_;
    ecs::Registry registry_;
    Rng rng_;
    Stats stats_;
    long tick_ = 0;
};

}  // namespace fireworks
