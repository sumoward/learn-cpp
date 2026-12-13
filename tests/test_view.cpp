#include <algorithm>
#include <iterator>
#include <ranges>
#include <set>
#include <vector>

#include "check.hpp"
#include "ecs/registry.hpp"

using ecs::Entity;
using ecs::Registry;

namespace {

struct A {
    int value = 0;
};
struct B {
    int value = 0;
};
struct C {};

}  // namespace

static_assert(std::forward_iterator<ecs::View<A, B>::iterator>);
static_assert(std::ranges::forward_range<ecs::View<A, B>>);

TEST(view_visits_only_entities_with_every_component) {
    Registry registry;
    std::set<std::uint32_t> expected;
    for (int i = 0; i < 20; ++i) {
        const Entity e = registry.create();
        registry.emplace<A>(e, i);
        if (i % 2 == 0) {
            registry.emplace<B>(e, i * 10);
        }
        if (i % 3 == 0) {
            registry.emplace<C>(e);
        }
        if (i % 6 == 0) {
            expected.insert(e.index);
        }
    }
    std::set<std::uint32_t> seen;
    for (auto [entity, a, b, c] : registry.view<A, B, C>()) {
        static_cast<void>(c);
        CHECK_EQ(b.value, a.value * 10);
        seen.insert(entity.index);
    }
    CHECK(seen == expected);
}

TEST(view_gives_references_into_the_pools) {
    Registry registry;
    const Entity e = registry.create();
    registry.emplace<A>(e, 1);
    for (auto [entity, a] : registry.view<A>()) {
        a.value = 42;
    }
    CHECK_EQ(registry.get<A>(e).value, 42);
}

TEST(view_each_passes_entity_and_components) {
    Registry registry;
    for (int i = 0; i < 4; ++i) {
        const Entity e = registry.create();
        registry.emplace<A>(e, i);
        registry.emplace<B>(e, 1);
    }
    int total = 0;
    registry.view<A, B>().each([&](Entity, A& a, const B& b) { total += a.value * b.value; });
    CHECK_EQ(total, 0 + 1 + 2 + 3);
}

TEST(view_drives_from_smallest_pool) {
    Registry registry;
    for (int i = 0; i < 100; ++i) {
        registry.emplace<A>(registry.create());
    }
    const Entity only = registry.create();
    registry.emplace<A>(only);
    registry.emplace<B>(only);
    auto view = registry.view<A, B>();
    CHECK_EQ(view.size_hint(), 1U);
    CHECK_EQ(std::ranges::distance(view), 1);
}

TEST(view_empty_when_a_pool_is_empty) {
    Registry registry;
    registry.emplace<A>(registry.create());
    auto view = registry.view<A, B>();
    CHECK(view.begin() == view.end());
}

TEST(view_works_with_std_ranges) {
    Registry registry;
    for (int i = 0; i < 10; ++i) {
        registry.emplace<A>(registry.create(), i);
    }
    auto view = registry.view<A>();
    auto values = std::ranges::subrange(view.begin(), view.end()) | std::views::transform([](auto tuple) { return std::get<1>(tuple).value; }) |
                  std::views::filter([](int v) { return v % 2 == 1; });
    std::vector<int> odd(values.begin(), values.end());
    std::ranges::sort(odd);
    CHECK(odd == (std::vector<int>{1, 3, 5, 7, 9}));
}

TEST(view_after_deferred_destroy) {
    Registry registry;
    for (int i = 0; i < 10; ++i) {
        registry.emplace<A>(registry.create(), i);
    }
    std::vector<Entity> doomed;
    for (auto [entity, a] : registry.view<A>()) {
        if (a.value >= 5) {
            doomed.push_back(entity);
        }
    }
    for (const Entity e : doomed) {
        registry.destroy(e);
    }
    int count = 0;
    for (auto [entity, a] : registry.view<A>()) {
        CHECK(a.value < 5);
        ++count;
    }
    CHECK_EQ(count, 5);
}
