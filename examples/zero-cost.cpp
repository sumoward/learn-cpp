// Lesson 10: zero-cost abstractions. The same sum written three ways.
#include <chrono>
#include <cstddef>
#include <iostream>
#include <numeric>
#include <vector>

#include "ecs/registry.hpp"
#include "fireworks/vec2.hpp"

using fireworks::Vec2;

namespace {

struct Position {
    Vec2 value;
};

// The abstractions add no hidden fields: a Position is two floats.
static_assert(sizeof(Position) == 2 * sizeof(float));
static_assert(sizeof(ecs::Entity) == 2 * sizeof(std::uint32_t));

// Plain loop over plain floats, the way you might write it in C.
float sum_raw(const float* xs, std::size_t n) {
    float total = 0.0F;
    for (std::size_t i = 0; i < n; ++i) {
        total += xs[i];
    }
    return total;
}

float sum_view(ecs::Registry& registry) {
    float total = 0.0F;
    for (auto [entity, position] : registry.view<Position>()) {
        total += position.value.x;
    }
    return total;
}

float sum_algorithm(ecs::Registry& registry) {
    const auto positions = registry.pool<Position>().components();
    return std::accumulate(positions.begin(), positions.end(), 0.0F,
                           [](float total, const Position& p) { return total + p.value.x; });
}

template <typename F>
void time(const char* label, F&& f) {
    const auto start = std::chrono::steady_clock::now();
    float result = 0.0F;
    for (int repeat = 0; repeat < 20; ++repeat) {
        result += f();
    }
    const auto elapsed = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start);
    std::cout << "  " << label << ": result " << result << ", " << static_cast<long>(elapsed.count()) << " us\n";
}

}  // namespace

int main() {
    constexpr std::size_t count = 200'000;
    ecs::Registry registry;
    std::vector<float> raw;
    raw.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const float x = static_cast<float>(i % 100) * 0.5F;
        raw.push_back(x);
        registry.emplace<Position>(registry.create(), Vec2{x, 0.0F});
    }

    std::cout << "summing " << count << " x coordinates 20 times:\n";
    time("raw loop over float*  ", [&] { return sum_raw(raw.data(), raw.size()); });
    time("ECS view + structured ", [&] { return sum_view(registry); });
    time("std::accumulate + span", [&] { return sum_algorithm(registry); });

    constexpr Vec2 velocity = Vec2{1, 2} * 3.0F + Vec2{0.5F, 0};
    std::cout << "constexpr Vec2 math folded at compile time: (" << velocity.x << ", " << velocity.y << ")\n";
    std::cout << "build with the default preset (optimised) to compare timings fairly\n";
    return 0;
}
