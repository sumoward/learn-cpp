#include <algorithm>
#include <cstdint>
#include <string>

#include "check.hpp"
#include "fireworks/fireworks.hpp"

using namespace fireworks;

TEST(show_is_deterministic_for_a_seed) {
    Show a(Config{});
    Show b(Config{});
    for (int i = 0; i < 80; ++i) {
        a.step();
        b.step();
        CHECK_EQ(a.frame(false), b.frame(false));
    }
    Config other;
    other.seed = 7;
    Show c(other);
    bool differs = false;
    for (int i = 0; i < 80; ++i) {
        c.step();
        a.step();
        differs = differs || c.frame(false) != a.frame(false);
    }
    CHECK(differs);
}

// FNV-1a: a tiny, well-known string hash, so the test can pin a frame.
std::uint64_t fnv1a(const std::string& text) {
    std::uint64_t hash = 14695981039346656037ULL;
    for (const unsigned char c : text) {
        hash = (hash ^ c) * 1099511628211ULL;
    }
    return hash;
}

// The same seed must draw the same show with GCC, Clang and Apple Clang,
// on x86 and ARM. CI runs this on all three.
// Seed 7508782 rounds differently on its first tick if the compiler
// fuses multiply-adds, so it guards the -ffp-contract=off flag.
std::uint64_t frame_hash(std::uint64_t seed, int ticks) {
    Config config;
    config.seed = seed;
    Show show(config);
    for (int i = 0; i < ticks; ++i) {
        show.step();
    }
    return fnv1a(show.frame(false));
}

TEST(show_matches_on_every_platform) {
    CHECK_EQ(frame_hash(7508782, 1), 6669945179270854463ULL);
    CHECK_EQ(frame_hash(2026, 200), 2727198284651594716ULL);
}

TEST(rockets_launch_on_schedule) {
    Config config;
    config.launch_every = 5;
    Show show(config);
    for (int i = 0; i < 50; ++i) {
        show.step();
    }
    CHECK_EQ(show.stats().rockets_launched, 10U);
    CHECK_EQ(show.tick(), 50);
}

TEST(rocket_bursts_into_its_sparks) {
    ecs::Registry registry;
    Rng rng(1);
    Stats stats;
    const ecs::Entity rocket = registry.create();
    registry.emplace<Position>(rocket, Vec2{30, 10});
    registry.emplace<Lifetime>(rocket, 1);
    registry.emplace<Rocket>(rocket, 12, 2);
    registry.emplace<Appearance>(rocket, '^', 2);
    lifetime_system(registry, rng, stats);
    CHECK(!registry.alive(rocket));
    CHECK_EQ(stats.sparks_created, 12U);
    CHECK_EQ(registry.alive_count(), 12U);
    for (auto [spark, position, appearance] : registry.view<Position, Appearance>()) {
        CHECK(position.value == (Vec2{30, 10}));
        CHECK_EQ(appearance.colour, 2);
    }
}

TEST(physics_applies_gravity_then_velocity) {
    ecs::Registry registry;
    const ecs::Entity e = registry.create();
    registry.emplace<Position>(e, Vec2{0, 0});
    registry.emplace<Velocity>(e, Vec2{1, 2});
    registry.emplace<Gravity>(e, 10.0F);
    physics_system(registry, 0.5F);
    CHECK(registry.get<Velocity>(e).value == (Vec2{1, -3}));
    CHECK(registry.get<Position>(e).value == (Vec2{0.5F, -1.5F}));
    // Without Gravity an entity keeps its velocity.
    const ecs::Entity drifter = registry.create();
    registry.emplace<Position>(drifter, Vec2{0, 0});
    registry.emplace<Velocity>(drifter, Vec2{2, 0});
    physics_system(registry, 1.0F);
    CHECK(registry.get<Velocity>(drifter).value == (Vec2{2, 0}));
}

TEST(cull_removes_entities_off_screen) {
    ecs::Registry registry;
    Config config;
    Stats stats;
    const ecs::Entity inside = registry.create();
    registry.emplace<Position>(inside, Vec2{5, 5});
    const ecs::Entity below = registry.create();
    registry.emplace<Position>(below, Vec2{5, -0.1F});
    const ecs::Entity right = registry.create();
    registry.emplace<Position>(right, Vec2{static_cast<float>(config.width), 5});
    cull_system(registry, config, stats);
    CHECK(registry.alive(inside));
    CHECK(!registry.alive(below));
    CHECK(!registry.alive(right));
    CHECK_EQ(stats.entities_destroyed, 2U);
}

TEST(render_places_glyphs_bottom_up) {
    ecs::Registry registry;
    Config config;
    config.width = 10;
    config.height = 5;
    const ecs::Entity e = registry.create();
    registry.emplace<Position>(e, Vec2{2.5F, 0.2F});
    registry.emplace<Appearance>(e, '^', 0);
    const std::string frame = render(registry, config, false);
    const std::string expected = "          \n"
                                 "          \n"
                                 "          \n"
                                 "          \n"
                                 "  ^       \n"
                                 "==========\n";
    CHECK_EQ(frame, expected);
    const std::string coloured = render(registry, config, true);
    CHECK(coloured.find("\x1b[91m^\x1b[0m") != std::string::npos);
}

TEST(long_show_stays_bounded) {
    Show show(Config{});
    std::size_t peak = 0;
    for (int i = 0; i < 2000; ++i) {
        show.step();
        peak = std::max(peak, show.registry().alive_count());
    }
    const auto& stats = show.stats();
    CHECK(stats.sparks_created > 0);
    CHECK_EQ(stats.rockets_launched + stats.sparks_created, stats.entities_destroyed + show.registry().alive_count());
    CHECK(peak < 400);
}
