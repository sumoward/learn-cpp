#include <stdexcept>
#include <string>
#include <utility>

#include "check.hpp"
#include "ecs/registry.hpp"

using ecs::Entity;
using ecs::Registry;

namespace {

struct Name {
    std::string value;
};

struct Health {
    int value = 100;
};

// Counts live instances so tests can prove the registry destroys
// components exactly once.
struct Tracked {
    static inline int live = 0;
    Tracked() { ++live; }
    Tracked(const Tracked&) { ++live; }
    Tracked(Tracked&&) noexcept { ++live; }
    Tracked& operator=(const Tracked&) = default;
    Tracked& operator=(Tracked&&) noexcept = default;
    ~Tracked() { --live; }
};

}  // namespace

TEST(registry_create_and_destroy) {
    Registry registry;
    const Entity a = registry.create();
    const Entity b = registry.create();
    CHECK(a != b);
    CHECK(registry.alive(a));
    CHECK_EQ(registry.alive_count(), 2U);
    CHECK(registry.destroy(a));
    CHECK(!registry.alive(a));
    CHECK(!registry.destroy(a));
    CHECK_EQ(registry.alive_count(), 1U);
}

TEST(registry_reuses_slots_with_new_generation) {
    Registry registry;
    const Entity first = registry.create();
    registry.emplace<Health>(first, 10);
    registry.destroy(first);
    const Entity second = registry.create();
    CHECK_EQ(second.index, first.index);
    CHECK_EQ(second.generation, first.generation + 1);
    CHECK(!registry.alive(first));
    // The stale handle cannot see the new entity's components.
    registry.emplace<Health>(second, 20);
    CHECK(registry.try_get<Health>(first) == nullptr);
    CHECK_EQ(registry.get<Health>(second).value, 20);
}

TEST(registry_components) {
    Registry registry;
    const Entity e = registry.create();
    registry.emplace<Name>(e, "rocket");
    registry.emplace<Health>(e);
    CHECK(registry.has<Name>(e));
    CHECK(registry.has<Health>(e));
    CHECK_EQ(registry.get<Name>(e).value, std::string("rocket"));
    CHECK_EQ(registry.get<Health>(e).value, 100);
    registry.get<Health>(e).value -= 1;
    CHECK_EQ(registry.get<Health>(e).value, 99);
    CHECK(registry.remove<Health>(e));
    CHECK(!registry.has<Health>(e));
    CHECK(registry.try_get<Health>(e) == nullptr);
    CHECK_THROWS(registry.get<Health>(e), std::out_of_range);
}

TEST(registry_rejects_dead_entities) {
    Registry registry;
    const Entity e = registry.create();
    registry.destroy(e);
    CHECK_THROWS(registry.emplace<Health>(e), std::invalid_argument);
    CHECK_THROWS(registry.get<Health>(e), std::invalid_argument);
    CHECK(!registry.remove<Health>(e));
    CHECK(!registry.has<Health>(e));
}

TEST(registry_has_on_unknown_type_does_not_create_pool) {
    struct NeverUsed {};
    const Registry registry;
    CHECK(!registry.has<NeverUsed>(Entity{0, 0}));
    CHECK(registry.try_get<NeverUsed>(Entity{0, 0}) == nullptr);
}

TEST(registry_destroy_releases_components) {
    {
        Registry registry;
        const Entity a = registry.create();
        const Entity b = registry.create();
        registry.emplace<Tracked>(a);
        registry.emplace<Tracked>(b);
        CHECK_EQ(Tracked::live, 2);
        registry.destroy(a);
        CHECK_EQ(Tracked::live, 1);
    }
    // RAII: the registry's destructor destroyed the rest.
    CHECK_EQ(Tracked::live, 0);
}

TEST(registry_is_movable) {
    Registry original;
    const Entity e = original.create();
    original.emplace<Name>(e, "moved");
    Registry moved = std::move(original);
    CHECK(moved.alive(e));
    CHECK_EQ(moved.get<Name>(e).value, std::string("moved"));
}

TEST(type_ids_are_stable_and_distinct) {
    CHECK_EQ(ecs::type_id<Name>(), ecs::type_id<Name>());
    CHECK(ecs::type_id<Name>() != ecs::type_id<Health>());
}

static_assert(ecs::Component<Name>);
static_assert(!ecs::Component<const Name>);
static_assert(!ecs::Component<int&>);
