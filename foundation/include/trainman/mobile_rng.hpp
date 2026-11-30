#pragma once
#include <cstdint>

namespace trainman::doja {
// Reproducible Java Random nextInt() stream. This does not emulate handset
// wall-clock seed selection or any other java.util.Random API.
class MobileRandom {
    static constexpr std::uint64_t multiplier = 0x5deece66dULL;
    static constexpr std::uint64_t mask = (1ULL << 48) - 1;
    std::uint64_t state_;
    std::uint64_t draws_ = 0;
public:
    explicit MobileRandom(std::int64_t seed)
        : state_((static_cast<std::uint64_t>(seed) ^ multiplier) & mask) {}
    std::uint32_t next_bits32() {
        // Unsigned wrap followed by masking is equivalent to modulo 2^48.
        state_ = (state_ * multiplier + 11) & mask;
        ++draws_;
        return static_cast<std::uint32_t>(state_ >> 16);
    }
    std::int32_t next_int() {
        const auto bits = next_bits32();
        const std::int64_t signed_value = bits >= 0x80000000U
            ? static_cast<std::int64_t>(bits) - 0x100000000LL : bits;
        return static_cast<std::int32_t>(signed_value);
    }
    std::int32_t rand(std::int32_t bound) {
        if (bound == 0) return 0; // Important: consumes no draw.
        const auto value = (next_bits32() & 0x7fffffffU) >> 1;
        const auto magnitude = bound < 0 ? -static_cast<std::int64_t>(bound)
                                        : static_cast<std::int64_t>(bound);
        return static_cast<std::int32_t>(value % magnitude);
    }
    std::uint64_t draws() const { return draws_; }
};
} // namespace trainman::doja
