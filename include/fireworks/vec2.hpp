#pragma once

#include <cmath>

namespace fireworks {

// A small value type. It lives on the stack or inline inside other
// objects, is copied like an int, and every operator is constexpr, so
// the compiler can evaluate whole expressions at compile time.
struct Vec2 {
    float x = 0.0F;
    float y = 0.0F;

    constexpr Vec2& operator+=(Vec2 other) noexcept {
        x += other.x;
        y += other.y;
        return *this;
    }

    constexpr Vec2& operator-=(Vec2 other) noexcept {
        x -= other.x;
        y -= other.y;
        return *this;
    }

    constexpr Vec2& operator*=(float scale) noexcept {
        x *= scale;
        y *= scale;
        return *this;
    }

    friend constexpr Vec2 operator+(Vec2 a, Vec2 b) noexcept { return a += b; }
    friend constexpr Vec2 operator-(Vec2 a, Vec2 b) noexcept { return a -= b; }
    friend constexpr Vec2 operator*(Vec2 v, float scale) noexcept { return v *= scale; }
    friend constexpr Vec2 operator*(float scale, Vec2 v) noexcept { return v *= scale; }
    friend constexpr Vec2 operator-(Vec2 v) noexcept { return Vec2{-v.x, -v.y}; }
    friend constexpr bool operator==(Vec2, Vec2) noexcept = default;

    [[nodiscard]] constexpr float dot(Vec2 other) const noexcept { return x * other.x + y * other.y; }
    [[nodiscard]] float length() const noexcept { return std::sqrt(dot(*this)); }
};

static_assert(Vec2{1, 2} + Vec2{3, 4} == Vec2{4, 6});
static_assert(2.0F * Vec2{1, -1} == Vec2{2, -2});
static_assert(Vec2{3, 4}.dot(Vec2{3, 4}) == 25.0F);

}  // namespace fireworks
