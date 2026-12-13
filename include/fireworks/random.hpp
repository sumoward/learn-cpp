#pragma once

#include <cstdint>
#include <limits>

namespace fireworks {

// SplitMix64: a tiny, fast generator. It satisfies the standard
// UniformRandomBitGenerator requirements, so it works with <random>,
// but we do our own range mapping below because std::uniform_*_distribution
// may give different numbers on libstdc++ and libc++. A seed should
// produce the same show on every platform.
class Rng {
public:
    using result_type = std::uint64_t;

    explicit constexpr Rng(std::uint64_t seed) noexcept : state_(seed) {}

    static constexpr result_type min() noexcept { return 0; }
    static constexpr result_type max() noexcept { return std::numeric_limits<result_type>::max(); }

    constexpr result_type operator()() noexcept {
        std::uint64_t z = (state_ += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30U)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27U)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31U);
    }

    // A float in [lo, hi), built from the top 24 bits.
    constexpr float uniform(float lo, float hi) noexcept {
        const auto bits = static_cast<std::uint32_t>((*this)() >> 40U);
        const float unit = static_cast<float>(bits) / static_cast<float>(1U << 24U);
        return lo + (hi - lo) * unit;
    }

    // An integer in [lo, hi]. The modulo bias is tiny for small ranges
    // and keeps the arithmetic easy to follow.
    constexpr int uniform_int(int lo, int hi) noexcept {
        const auto span = static_cast<std::uint64_t>(static_cast<std::int64_t>(hi) - lo + 1);
        return lo + static_cast<int>((*this)() % span);
    }

private:
    std::uint64_t state_;
};

}  // namespace fireworks
