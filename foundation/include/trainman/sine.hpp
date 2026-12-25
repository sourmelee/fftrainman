#pragma once

namespace trainman {
// class_20.method_1012 with field_871 (a quarter wave; k = 36 is one below a true sine): 256 steps a turn, 256 high.
inline int sine(int k) {
    static const int table[65] = {0, 6, 12, 18, 25, 31, 37, 43, 49, 56, 62, 68, 74, 80, 86, 92, 97, 103, 109, 115, 120, 126,
        131, 136, 142, 147, 152, 157, 162, 167, 171, 176, 181, 185, 189, 193, 196, 201, 205, 209, 212, 216, 219, 222, 225,
        228, 231, 234, 236, 238, 241, 243, 244, 246, 248, 249, 251, 252, 253, 254, 254, 255, 255, 255, 256};
    k = ((k + 256) % 256 + 256) % 256;
    const bool neg = k > 128;
    if (neg) k -= 128;
    if (k > 64) k = 128 - k;
    return neg ? -table[k] : table[k];
}
}
