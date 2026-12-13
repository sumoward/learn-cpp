// Lesson 7: entities are handles, and generations catch stale ones.
#include <iostream>

#include "ecs/registry.hpp"

namespace {

std::ostream& operator<<(std::ostream& out, ecs::Entity e) {
    return out << "Entity{index " << e.index << ", generation " << e.generation << '}';
}

struct Name {
    const char* value;
};

}  // namespace

int main() {
    ecs::Registry registry;
    const ecs::Entity rocket = registry.create();
    const ecs::Entity spark = registry.create();
    registry.emplace<Name>(rocket, "rocket");
    std::cout << "created " << rocket << " and " << spark << '\n';
    std::cout << "sizeof(Entity) = " << sizeof(ecs::Entity) << " bytes\n";

    registry.destroy(rocket);
    std::cout << "destroyed the rocket; alive(rocket) = " << std::boolalpha << registry.alive(rocket) << '\n';

    const ecs::Entity reused = registry.create();
    std::cout << "the next create() reuses the slot: " << reused << '\n';
    std::cout << "old handle == new handle? " << (rocket == reused) << '\n';
    std::cout << "the old handle sees a Name? " << (registry.try_get<Name>(rocket) != nullptr) << '\n';

    try {
        registry.emplace<Name>(rocket, "ghost");
    } catch (const std::invalid_argument& error) {
        std::cout << "emplace on the stale handle threw: " << error.what() << '\n';
    }
    std::cout << "alive entities: " << registry.alive_count() << '\n';
    return 0;
}
