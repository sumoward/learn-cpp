#include <memory>
#include <stdexcept>
#include <string>

#include "check.hpp"
#include "ecs/sparse_set.hpp"

using ecs::Entity;
using ecs::SparseSet;

TEST(sparse_set_emplace_get_and_contains) {
    SparseSet<int> set;
    const Entity a{3, 0};
    const Entity b{0, 0};
    set.emplace(a, 30);
    set.emplace(b, 0);
    CHECK_EQ(set.size(), 2U);
    CHECK(set.contains(a));
    CHECK(!set.contains(Entity{1, 0}));
    CHECK(!set.contains(Entity{99, 0}));
    CHECK_EQ(set.get(a), 30);
    CHECK(set.try_get(Entity{1, 0}) == nullptr);
    CHECK_THROWS(set.get(Entity{1, 0}), std::out_of_range);
}

TEST(sparse_set_checks_generation) {
    SparseSet<int> set;
    set.emplace(Entity{2, 1}, 5);
    CHECK(set.contains(Entity{2, 1}));
    CHECK(!set.contains(Entity{2, 0}));
    CHECK(!set.contains(Entity{2, 2}));
}

TEST(sparse_set_emplace_replaces) {
    SparseSet<std::string> set;
    const Entity e{0, 0};
    set.emplace(e, "old");
    set.emplace(e, 3, 'x');
    CHECK_EQ(set.size(), 1U);
    CHECK_EQ(set.get(e), std::string("xxx"));
}

TEST(sparse_set_swap_and_pop_keeps_data_packed) {
    SparseSet<int> set;
    for (std::uint32_t i = 0; i < 5; ++i) {
        set.emplace(Entity{i, 0}, static_cast<int>(i) * 10);
    }
    CHECK(set.remove(Entity{1, 0}));
    CHECK(!set.remove(Entity{1, 0}));
    CHECK_EQ(set.size(), 4U);
    // The last element moved into the hole.
    CHECK(set.entities()[1] == (Entity{4, 0}));
    CHECK_EQ(set.components()[1], 40);
    for (std::uint32_t i : {0U, 2U, 3U, 4U}) {
        CHECK_EQ(set.get(Entity{i, 0}), static_cast<int>(i) * 10);
    }
    CHECK(set.remove(Entity{4, 0}));
    CHECK(set.remove(Entity{0, 0}));
    CHECK(set.remove(Entity{2, 0}));
    CHECK(set.remove(Entity{3, 0}));
    CHECK(set.empty());
}

TEST(sparse_set_holds_move_only_types) {
    SparseSet<std::unique_ptr<int>> set;
    set.emplace(Entity{0, 0}, std::make_unique<int>(1));
    set.emplace(Entity{1, 0}, std::make_unique<int>(2));
    CHECK(set.remove(Entity{0, 0}));
    CHECK_EQ(*set.get(Entity{1, 0}), 2);
}

namespace {

struct Aggregate {
    int a;
    float b;
};

}  // namespace

TEST(sparse_set_brace_initialises_aggregates) {
    SparseSet<Aggregate> set;
    set.emplace(Entity{0, 0}, 1, 2.5F);
    CHECK_EQ(set.get(Entity{0, 0}).a, 1);
    CHECK_EQ(set.get(Entity{0, 0}).b, 2.5F);
}
