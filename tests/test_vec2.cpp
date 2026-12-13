#include "check.hpp"
#include "fireworks/random.hpp"
#include "fireworks/vec2.hpp"

using fireworks::Rng;
using fireworks::Vec2;

TEST(vec2_arithmetic) {
    Vec2 v{1, 2};
    v += Vec2{2, 3};
    CHECK(v == (Vec2{3, 5}));
    CHECK(v - Vec2{1, 1} == (Vec2{2, 4}));
    CHECK(-v == (Vec2{-3, -5}));
    CHECK(v * 2.0F == (Vec2{6, 10}));
    CHECK_EQ((Vec2{3, 4}).length(), 5.0F);
}

TEST(vec2_works_at_compile_time) {
    constexpr Vec2 sum = Vec2{0.5F, 1} + Vec2{0.5F, 1};
    static_assert(sum == Vec2{1, 2});
    CHECK(sum.x == 1.0F);
}

TEST(rng_is_repeatable) {
    Rng a(42);
    Rng b(42);
    for (int i = 0; i < 100; ++i) {
        CHECK_EQ(a(), b());
    }
    Rng c(43);
    CHECK(Rng(42)() != c());
}

TEST(rng_known_values) {
    // SplitMix64 reference output for seed 0, so every platform agrees.
    Rng rng(0);
    CHECK_EQ(rng(), 0xE220A8397B1DCDAFULL);
    CHECK_EQ(rng(), 0x6E789E6AA1B965F4ULL);
}

TEST(rng_ranges) {
    Rng rng(7);
    for (int i = 0; i < 10'000; ++i) {
        const float f = rng.uniform(-1.0F, 1.0F);
        CHECK(f >= -1.0F && f < 1.0F);
        const int n = rng.uniform_int(3, 5);
        CHECK(n >= 3 && n <= 5);
    }
}

TEST(rng_compile_time) {
    constexpr auto first = [] {
        Rng rng(0);
        return rng();
    }();
    static_assert(first == 0xE220A8397B1DCDAFULL);
    CHECK(first != 0);
}
