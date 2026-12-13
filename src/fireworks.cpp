#include "fireworks/fireworks.hpp"

#include <array>
#include <cmath>
#include <numbers>
#include <string_view>
#include <utility>
#include <vector>

namespace fireworks {

namespace {

constexpr std::array<std::string_view, 6> palette{
    "\x1b[91m",  // red
    "\x1b[93m",  // yellow
    "\x1b[92m",  // green
    "\x1b[96m",  // cyan
    "\x1b[95m",  // magenta
    "\x1b[97m",  // white
};
constexpr std::string_view reset = "\x1b[0m";

constexpr int spark_life = 14;

char spark_glyph(int ticks_left) noexcept {
    if (ticks_left > 9) {
        return '*';
    }
    return ticks_left > 4 ? '+' : '.';
}

void burst(ecs::Registry& registry, Rng& rng, Vec2 at, const Rocket& rocket, Stats& stats) {
    const float step = 2.0F * std::numbers::pi_v<float> / static_cast<float>(rocket.sparks);
    for (int i = 0; i < rocket.sparks; ++i) {
        const float angle = step * static_cast<float>(i) + rng.uniform(-0.1F, 0.1F);
        const float speed = rng.uniform(5.0F, 9.0F);
        const ecs::Entity spark = registry.create();
        registry.emplace<Position>(spark, at);
        // Terminal cells are about twice as tall as they are wide, so
        // halve the vertical speed to keep bursts round on screen.
        registry.emplace<Velocity>(spark, Vec2{std::cos(angle) * speed, std::sin(angle) * speed * 0.5F});
        registry.emplace<Gravity>(spark, 3.0F);
        registry.emplace<Lifetime>(spark, spark_life + rng.uniform_int(-2, 2));
        registry.emplace<Appearance>(spark, '*', rocket.colour);
        ++stats.sparks_created;
    }
}

}  // namespace

void launch_system(ecs::Registry& registry, Rng& rng, const Config& config, Stats& stats) {
    const ecs::Entity rocket = registry.create();
    const float x = rng.uniform(static_cast<float>(config.width) * 0.15F, static_cast<float>(config.width) * 0.85F);
    const float height = static_cast<float>(config.height);
    registry.emplace<Position>(rocket, Vec2{x, 0.0F});
    registry.emplace<Velocity>(rocket, Vec2{rng.uniform(-2.0F, 2.0F), rng.uniform(height * 0.9F, height * 1.1F)});
    registry.emplace<Gravity>(rocket, 9.0F);
    registry.emplace<Lifetime>(rocket, rng.uniform_int(6, 9));
    const int colour = rng.uniform_int(0, static_cast<int>(palette.size()) - 1);
    registry.emplace<Rocket>(rocket, rng.uniform_int(16, 28), colour);
    registry.emplace<Appearance>(rocket, '^', colour);
    ++stats.rockets_launched;
}

void physics_system(ecs::Registry& registry, float dt) {
    registry.view<Velocity, Gravity>().each(
        [dt](ecs::Entity, Velocity& velocity, const Gravity& gravity) { velocity.value.y -= gravity.strength * dt; });
    for (auto [entity, position, velocity] : registry.view<Position, Velocity>()) {
        position.value += velocity.value * dt;
    }
}

void lifetime_system(ecs::Registry& registry, Rng& rng, Stats& stats) {
    // Creating or destroying entities would reallocate the pools the
    // view is walking, so record what to do and act after the loop.
    std::vector<ecs::Entity> expired;
    for (auto [entity, lifetime] : registry.view<Lifetime>()) {
        if (--lifetime.ticks_left <= 0) {
            expired.push_back(entity);
        }
    }
    for (auto [entity, lifetime, appearance] : registry.view<Lifetime, Appearance>()) {
        if (!registry.has<Rocket>(entity)) {
            appearance.glyph = spark_glyph(lifetime.ticks_left);
        }
    }
    for (const ecs::Entity entity : expired) {
        if (const Rocket* rocket = registry.try_get<Rocket>(entity)) {
            // Copy before burst() emplaces new components: a reference
            // into a pool would dangle if that pool reallocates.
            const Rocket copy = *rocket;
            const Vec2 at = registry.get<Position>(entity).value;
            burst(registry, rng, at, copy, stats);
        }
        registry.destroy(entity);
        ++stats.entities_destroyed;
    }
}

void cull_system(ecs::Registry& registry, const Config& config, Stats& stats) {
    std::vector<ecs::Entity> gone;
    const auto width = static_cast<float>(config.width);
    for (auto [entity, position] : registry.view<Position>()) {
        const Vec2 p = position.value;
        if (p.x < 0.0F || p.x >= width || p.y < 0.0F) {
            gone.push_back(entity);
        }
    }
    for (const ecs::Entity entity : gone) {
        registry.destroy(entity);
        ++stats.entities_destroyed;
    }
}

std::string render(ecs::Registry& registry, const Config& config, bool colour) {
    const auto width = static_cast<std::size_t>(config.width);
    const auto height = static_cast<std::size_t>(config.height);
    std::vector<char> glyphs(width * height, ' ');
    std::vector<int> colours(width * height, -1);

    for (auto [entity, position, appearance] : registry.view<Position, Appearance>()) {
        const int col = static_cast<int>(std::floor(position.value.x));
        const int row = config.height - 1 - static_cast<int>(std::floor(position.value.y));
        if (col < 0 || col >= config.width || row < 0 || row >= config.height) {
            continue;
        }
        const auto cell = static_cast<std::size_t>(row) * width + static_cast<std::size_t>(col);
        glyphs[cell] = appearance.glyph;
        colours[cell] = appearance.colour;
    }

    std::string out;
    out.reserve((width + 1) * height * (colour ? 8 : 1));
    for (std::size_t row = 0; row < height; ++row) {
        for (std::size_t col = 0; col < width; ++col) {
            const std::size_t cell = row * width + col;
            if (colour && colours[cell] >= 0) {
                out += palette[static_cast<std::size_t>(colours[cell]) % palette.size()];
                out += glyphs[cell];
                out += reset;
            } else {
                out += glyphs[cell];
            }
        }
        out += '\n';
    }
    out.append(width, '=');
    out += '\n';
    return out;
}

Show::Show(Config config) : config_(config), rng_(config_.seed) {}

void Show::step() {
    if (config_.launch_every > 0 && tick_ % config_.launch_every == 0) {
        launch_system(registry_, rng_, config_, stats_);
    }
    physics_system(registry_, config_.dt);
    lifetime_system(registry_, rng_, stats_);
    cull_system(registry_, config_, stats_);
    ++tick_;
}

}  // namespace fireworks
