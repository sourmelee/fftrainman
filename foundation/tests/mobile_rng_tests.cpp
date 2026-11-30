#include "trainman/mobile_rng.hpp"
#include <limits>
int main() {
    using trainman::doja::MobileRandom;
    MobileRandom zero(0);
    // Published Java Random seed-zero sequence; signed conversion is explicit.
    if (zero.next_int() != -1155484576 || zero.next_int() != -723955400
        || zero.next_int() != 1033096058 || zero.draws() != 3) return 1;
    MobileRandom positive(123), negative(123);
    if (positive.rand(0) != 0 || positive.draws() != 0) return 2;
    for (int i = 0; i < 128; ++i) {
        if (positive.rand(9999) != negative.rand(-9999)) return 3;
    }
    if (positive.draws() != 128 || negative.draws() != 128) return 4;
    MobileRandom minimum(0);
    const auto value = minimum.rand(std::numeric_limits<std::int32_t>::min());
    if (value != 495999536 || minimum.draws() != 1) return 5;
    // Java seeds differing above bit 47 produce the same nextInt stream.
    MobileRandom low(42), high(42 + (1LL << 48));
    for (int i = 0; i < 128; ++i) if (low.next_int() != high.next_int()) return 6;
}
