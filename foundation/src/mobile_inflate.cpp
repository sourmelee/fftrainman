#include "trainman/mobile_import.hpp"
#include <algorithm>
#include <array>

namespace trainman::doja {
namespace {
void check(bool condition) {
    if (!condition) throw std::runtime_error("invalid_deflate_or_size");
}
class Bits {
    const std::uint8_t* source_;
    std::size_t size_, bit_ = 0;
public:
    Bits(const std::uint8_t* source, std::size_t size) : source_(source), size_(size) {}
    unsigned get(unsigned count) {
        check(count <= 16 && bit_ <= size_ * 8 && count <= size_ * 8 - bit_);
        unsigned value = 0;
        for (unsigned i = 0; i < count; ++i, ++bit_)
            value |= ((source_[bit_ / 8] >> (bit_ % 8)) & 1U) << i;
        return value;
    }
    void align() { bit_ = (bit_ + 7) & ~std::size_t(7); }
    bool ended() const { return (bit_ + 7) / 8 == size_; }
};
class Huffman {
    std::array<unsigned, 16> counts_{}, first_{}, start_{};
    std::vector<unsigned> symbols_;
public:
    // Canonical RFC 1951 trees. An empty distance tree is only usable when
    // no match needs decoding; a lone symbol must have a one-bit code.
    explicit Huffman(const std::vector<unsigned>& lengths, bool code_lengths = false) {
        unsigned total = 0, maximum = 0;
        for (auto length : lengths) {
            check(length <= 15);
            if (length) { ++counts_[length]; ++total; maximum = std::max(maximum, length); }
        }
        int remaining = 1;
        unsigned code = 0, at = 0;
        for (unsigned length = 1; length <= 15; ++length) {
            remaining = remaining * 2 - static_cast<int>(counts_[length]);
            check(remaining >= 0);
            first_[length] = code = (code + (length == 1 ? 0 : counts_[length - 1])) << 1;
            start_[length] = at; at += counts_[length];
        }
        check(remaining == 0 || (!code_lengths && (total == 0 || (total == 1 && maximum == 1))));
        for (unsigned length = 1; length <= 15; ++length)
            for (unsigned symbol = 0; symbol < lengths.size(); ++symbol)
                if (lengths[symbol] == length) symbols_.push_back(symbol);
    }
    unsigned decode(Bits& bits) const {
        unsigned code = 0;
        for (unsigned length = 1; length <= 15; ++length) {
            code = (code << 1) | bits.get(1);
            if (code >= first_[length] && code - first_[length] < counts_[length])
                return symbols_[start_[length] + code - first_[length]];
        }
        throw std::runtime_error("invalid_deflate_code");
    }
};
void compressed_block(Bits& bits, Bytes& output, std::size_t expected,
    const Huffman& literals, const Huffman& distances) {
    static constexpr unsigned length_base[] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
    static constexpr unsigned length_extra[] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
    static constexpr unsigned distance_base[] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
    static constexpr unsigned distance_extra[] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
    while (true) {
        const auto symbol = literals.decode(bits);
        if (symbol < 256) {
            check(output.size() < expected); output.push_back(static_cast<std::uint8_t>(symbol));
        } else if (symbol == 256) return;
        else {
            check(symbol <= 285);
            const auto code = symbol - 257;
            const auto length = length_base[code] + bits.get(length_extra[code]);
            const auto distance_code = distances.decode(bits);
            check(distance_code < 30);
            const auto distance = distance_base[distance_code] + bits.get(distance_extra[distance_code]);
            check(distance <= output.size() && length <= expected - output.size());
            for (unsigned i = 0; i < length; ++i) output.push_back(output[output.size() - distance]);
        }
    }
}
} // namespace

Bytes inflate_raw(const std::uint8_t* source, std::size_t compressed, std::size_t expected) {
    check(compressed <= 8 * 1024 * 1024 && expected <= 16 * 1024 * 1024);
    Bits bits(source, compressed);
    Bytes output;
    output.reserve(expected);
    bool final;
    do {
        final = bits.get(1) != 0;
        const auto type = bits.get(2);
        if (type == 0) {
            bits.align();
            const auto count = bits.get(16), complement = bits.get(16);
            check((count ^ complement) == 65535 && count <= expected - output.size());
            for (unsigned i = 0; i < count; ++i) output.push_back(static_cast<std::uint8_t>(bits.get(8)));
        } else if (type == 1 || type == 2) {
            std::vector<unsigned> literal_lengths, distance_lengths;
            if (type == 1) {
                for (unsigned i = 0; i < 288; ++i) literal_lengths.push_back(i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8);
                distance_lengths.assign(32, 5);
            } else {
                const auto literal_count = bits.get(5) + 257, distance_count = bits.get(5) + 1, code_count = bits.get(4) + 4;
                check(literal_count <= 286);
                static constexpr unsigned order[] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
                std::vector<unsigned> code_lengths(19, 0), lengths;
                for (unsigned i = 0; i < code_count; ++i) code_lengths[order[i]] = bits.get(3);
                const Huffman codes(code_lengths, true);
                while (lengths.size() < literal_count + distance_count) {
                    const auto code = codes.decode(bits);
                    if (code <= 15) lengths.push_back(code);
                    else {
                        check(code <= 18 && (code != 16 || !lengths.empty()));
                        const auto count = code == 16 ? bits.get(2) + 3 : code == 17 ? bits.get(3) + 3 : bits.get(7) + 11;
                        const auto length = code == 16 ? lengths.back() : 0;
                        check(count <= literal_count + distance_count - lengths.size());
                        lengths.insert(lengths.end(), count, length);
                    }
                }
                literal_lengths.assign(lengths.begin(), lengths.begin() + literal_count);
                distance_lengths.assign(lengths.begin() + literal_count, lengths.end());
                check(literal_lengths[256] != 0);
            }
            compressed_block(bits, output, expected, Huffman(literal_lengths), Huffman(distance_lengths));
        } else throw std::runtime_error("invalid_deflate_block");
    } while (!final);
    check(output.size() == expected && bits.ended());
    return output;
}
} // namespace trainman::doja
