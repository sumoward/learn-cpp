// Lesson 9: type erasure, type ids and variadic views.
#include <iostream>
#include <string>

#include "ecs/registry.hpp"

namespace {

struct Position {
    float x;
    float y;
};
struct Velocity {
    float dx;
    float dy;
};
struct Label {
    std::string text;
};

}  // namespace

int main() {
    std::cout << "type ids are handed out on first use:\n";
    std::cout << "  Position -> " << ecs::type_id<Position>() << '\n';
    std::cout << "  Velocity -> " << ecs::type_id<Velocity>() << '\n';
    std::cout << "  Label    -> " << ecs::type_id<Label>() << '\n';
    std::cout << "  Position -> " << ecs::type_id<Position>() << "  (same as before)\n";

    ecs::Registry registry;
    for (int i = 0; i < 5; ++i) {
        const ecs::Entity e = registry.create();
        registry.emplace<Position>(e, static_cast<float>(i), 0.0F);
        if (i % 2 == 0) {
            registry.emplace<Velocity>(e, 1.0F, 0.5F);
        }
        registry.emplace<Label>(e, "thing " + std::to_string(i));
    }

    // One view, three pools of three different types.
    std::cout << "moving everything that has a Velocity:\n";
    for (auto [entity, position, velocity, label] : registry.view<Position, Velocity, Label>()) {
        position.x += velocity.dx;
        position.y += velocity.dy;
        std::cout << "  " << label.text << " -> (" << position.x << ", " << position.y << ")\n";
    }

    std::cout << "each() with a lambda:\n";
    registry.view<Position, Label>().each([](ecs::Entity entity, const Position& p, const Label& label) {
        std::cout << "  entity " << entity.index << ' ' << label.text << " at x = " << p.x << '\n';
    });

    std::cout << "pool sizes: Position " << registry.pool<Position>().size() << ", Velocity "
              << registry.pool<Velocity>().size() << ", Label " << registry.pool<Label>().size() << '\n';
    return 0;
}
