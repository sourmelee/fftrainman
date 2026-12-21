#pragma once
// FFL Mobile palette effects (class_2's palettes): per-slot base / current / target palettes,
// fades (method_53..64), colour transforms (method_56), blends and rotations (field_30,
// method_70..75), and the field ops 0x27..0x29 (class_10.method_383..385).
// Ported from FFOracle's jar-verified model ffd/mobile/palette_fx.py (HIGH: JVM oracle family
// "palette" / "palette_op"); replayed against its vectors in mobile_palette_tests.
// Java int arithmetic throughout; where the jar throws, these throw JavaError.
#include <array>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace trainman::mpal {

struct JavaError : std::runtime_error {      // ArrayIndexOutOfBounds, NullPointer, Arithmetic
    using std::runtime_error::runtime_error;
};

inline constexpr int slots = 128;
using Bytes3 = std::optional<std::vector<int>>;   // a byte[] palette (n x RGB); nullopt = null

struct Bank {
    std::array<int, 768> st{};                // field_26: flags, count, frames, legs, direction, entries
    std::array<int, 1024> fx{};               // field_30: eight words per slot
    std::array<Bytes3, slots> base, cur, target;   // field_27 / field_28 / field_29
    std::array<std::optional<std::vector<std::int32_t>>, slots> pal;   // j.field_1034: DoJa Palette entries (ARGB)
    std::array<bool, slots> dirty{};          // set when pal[k] changed (for re-rendering)

    int n3(int k) const;
    void set_entry(int k, int index, std::int32_t colour);
    int t(int k) const;
    bool ready(int k) const;
};

std::int32_t rgb(int r, int g, int b);        // Graphics.getColorOfRGB

bool running(const Bank&, int k);             // method_64
void step_fades(Bank&);                       // method_53
std::vector<int> colours(const Bytes3& src, int mode, int colour, int n);   // method_56
void fade_to(Bank&, int k, const std::vector<int>& data, int frames, int legs);   // method_55
void fade_from_current(Bank&, int k, int mode, int colour, int frames, int legs);   // method_54
int remaining(const Bank&, int k);            // method_59
void keep_shown(Bank&, int k);                // method_60
void pause(Bank&, int k);                     // method_61
void resume(Bank&, int k);                    // method_62
void finish(Bank&, int k);                    // method_63
void show(Bank&, int k);                      // method_67
void base_to_current(Bank&, int k);           // method_69
void blend(Bank&, int k, int colour, int s, int first, int count);   // method_70
void tint(Bank&, int k, int colour, int s, int first, int count);    // method_71
void rotate(Bank&, int k, int first, int count);
void mix(Bank&, int k, int s, int first, int count);
void fx_set(Bank&, int k, int kind, int colour, int s, int first, int count, int frames, bool reverse, int delay);   // method_73
void fx_clear(Bank&, int k);                  // method_74 (the delay stays)
bool fx_active(const Bank&, int k);           // method_72
void step_fx(Bank&);                          // method_75

// A slot loaded from a picture (method_45): its first n colours (n x RGB) as base and current,
// a zero target of the same size and the DoJa palette's entries; n = 0 leaves the slot without
// class_2 palettes (method_66), so palette effects skip it.
void load(Bank&, int k, const std::vector<std::array<std::uint8_t, 3>>& palette, int n);
void unload(Bank&, int k);

// ---- the field ops (class_10.method_383..385)
struct Chara { int id = 0, picture = -1, flags = 0; };   // field_327 words 0, 1, 18
struct Selection {
    std::vector<Chara> charas;
    std::array<int, 2> sheets{-1, -1};        // field_336[k][0]
    std::vector<int> refs;                    // class_16.field_662 (effect slot reference counts)
    int ref_base = 78;                        // class_16.field_661
    int refresh = 0;                          // field_348
    std::array<int, 13> bits{};               // field_427

    void mark(int i, bool on);                // method_381
    bool marked(int i) const;                 // method_382
    void refresh_for(int frames);             // method_200
    void select(int kind, int mask);          // method_385
    std::vector<int> selected() const;
};
inline constexpr std::array<int, 7> op_modes{-1, 0, 1, 2, 3, 4, 7};   // field_428
int recolour(Bank&, Selection&, int mode, int colour, int frames, int legs, int kind, int mask, bool from_current);   // method_383
void control(Bank&, Selection&, int ctl, int kind, int mask);   // method_384
// Ops 0x27 / 0x28 / 0x29 (frame: the event frame, int[17]; a wait sets words 11..16).
void run_op(Bank&, Selection&, const std::vector<std::uint8_t>& op, std::array<int, 17>& frame);

}  // namespace trainman::mpal
