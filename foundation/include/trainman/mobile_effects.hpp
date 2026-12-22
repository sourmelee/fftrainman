#pragma once
#include "trainman/mobile_assets.hpp"
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <utility>

// The Mobile effect engine: class_12 (an effect record of btlefc.dat), class_4 (an object)
// and class_18 (its picture), driven like class_16's pools (method_631/626/632/598).
// Transcribed from FFOracle ffd/mobile/effects.py (jar-verified against the JVM oracle);
// contract trainman/mobile-effects-v1. Battle effects and the title screen (bank 7) use it.
// Coordinates: the battle area (240 x 184, y down); the title composes into 256 x 336.
namespace trainman::mfx {
using doja::Bytes;
using doja::assets::Image;

// ---- Java arithmetic
int jdiv(int a, int b);                  // int division, truncating toward zero
int jmod(int a, int b);
int curve(int a, int b, int c, int d, int u);   // class_20.method_968 (8.8 fixed point)

// ---- class_18: a picture
struct Picture {
    std::array<int, 10> tw{};            // 834..843: from x,y,w,h, to x,y,w,h, t, n (kept by reset)
    std::array<int, 4> atw{};            // 846..849
    int kind = 0;                        // 821: 0 image, 1 animation, 2 fill, 3
    std::vector<int> slots;              // 824 (empty = none)
    std::vector<int> ids;                // 823
    int n_images = 0, n_sprites = 0, n_anims = 0;
    bool loaded = false, rect_locked = false;
    int rx = 0, ry = 0, rw = 0, rh = 0;  // 830..833
    int special = 0, special_t = 0;
    int x = 0, y = 0, ox = 0, oy = 0;
    int align_x = 2, align_y = 2;
    int anim = 0, frame = 0, forced = -1, counter = 0, ticks = 0, speed = 16;
    int alpha = 255;
    std::uint32_t color = 0;             // 863: RRGGBB00
    int prio = 0, flags = 0;
    const Bytes* data = nullptr;         // 866
    int o_img = 0, o_spr = 0, o_anm = 0;

    Picture() { reset(); }
    void reset();                        // method_821
    void set_flag(int v) { flags |= v; }
    void clear_flag(int v) { flags &= ~v; }
    void bind(int slot, int img);        // method_828
    void set_rect(int x0, int y0, int w, int h) { rx = x0; ry = y0; rw = w; rh = h; }
    void copy_from(const Picture&);      // method_830
    void clone_from(const Picture&);     // method_831
    void load(const Bytes& data, int off);   // method_832
    void play(int a);                    // method_833
    void tween_rect(int x0, int y0, int w, int h, int n);   // method_834
    void tween_size(int w, int h, int n);                    // method_835
    void tween_alpha(int a, int b, int n);                   // method_836
    void tick();                         // method_840
    int current_frame() const { return forced >= 0 ? forced : frame; }
    // method_847: the current frame's bounds (0 width, 1 height, 2 top, 3 bottom, 4 left, 5 right);
    // parts are read as sprites whatever their kind, sizes unswapped, as the jar does.
    int bounds(int which) const;
};

// ---- class_4: an object
struct Obj {
    int ident = 0;
    Picture pic;
    bool active = false, actor = false, clone = false, f55 = false;
    int ax = 0, ay = 0, px = 0, py = 0, sx = 0, sy = 0;
    int cx1 = 0, cy1 = 0, cx2 = 0, cy2 = 0, tx = 0, ty = 0, dx = 0, dy = 0;
    int flags = 0, mt = 0, mn = 0, after_anim = -1;
    int wk = 0, wa = 0, wt = 0, wn = 0;
    int oa = 0, os = 0, or0 = 0, or1 = 0, ot = 0, on = 0;

    void reset();                        // method_76
    void set_flag(int v) { flags |= v; }
    void clear_flag(int v) { flags &= ~v; }
    void anchor(int x, int y) { ax = x; ay = y; }        // method_79
    void place(int x, int y);            // method_80
    void move(int x, int y, int n, int after = -1);       // method_81
    void curve_to(int x1, int y1, int x2, int y2, int x3, int y3, int n);   // method_82
    void wobble(int axis, int amp, int n);                // method_83
    void update();                       // method_84
};

// ---- class_12: an effect record
struct Layer {
    int type = 0, ident = 0;                              // 453, 454 (kind << 12 | entry)
    std::array<std::pair<int, int>, 2> loops{};           // 452
    std::array<std::vector<std::pair<int, int>>, 2> keys; // 450/451: (frame, record)
    int kind() const { return (ident >> 12) & 15; }
    int entry() const { return ident & 4095; }
};
struct Record {
    const Bytes* data = nullptr;
    int base = 0, duration = 0;
    int params = 0, n_params = 0, motions = 0, n_motions = 0;
    int events = 0, n_events = 0; bool events_wide = false;
    int variants = 0, n_variants = 0; bool variants_wide = false;
    std::vector<Layer> layers;
    int bank = -1, entry = -1;
    int param(int k) const;
    int motion(int k) const;
    int event(int k) const;
    int variant_palette(int variant, int layer, int image) const;   // method_536
};
int record_offset(const Bytes& btlefc, int bank, int entry);       // method_637 lookup, -1 absent
std::optional<Record> parse_record(const Bytes& btlefc, int bank, int entry);   // method_533

// What an image slot holds.
enum class Pack { bip0, bip1, bip2, img_etc, ene, chpk };
struct ImageRef {
    Pack pack = Pack::img_etc; int entry = 0, palette = 0;
    bool operator<(const ImageRef& o) const { return std::tie(pack, entry, palette) < std::tie(o.pack, o.entry, o.palette); }
};

class Engine;
class Effect {
public:
    Effect(Record rec, Engine& engine);
    Record rec;
    std::vector<Obj*> objs;              // 462
    std::vector<int> lflags, prio0, cursor, mstate;
    bool alive = true, kept = false;     // 455, 443
    bool background = false;             // 444: not waited for (method_630)
    int wait = 0, eflags = 0, ev = 0, t = 0;
    Obj* base = nullptr; Obj* target = nullptr;
    int bx = 0, by = 0, tx = 0, ty = 0, margin_x = 0, margin_y = 0;
    std::vector<Effect*> queued;

    void start();                        // method_540
    void update();                       // method_543
    void follow();                       // method_544
    void chain(Effect* next);            // method_537: next runs when this one releases it
private:
    Engine& engine_;
    std::pair<int, int> point(int src, int ha, int va, int x, int y, int lf) const;   // method_539
    int key(int track, int idx) const;   // method_541
    int loop(int track, int t);          // method_542
    int next_event_with(int from, int bit) const;
    void release_queued();               // method_538
    void param_track(int li);
    void apply_param(int li, int ri, int nri, int dt);
    void motion_track(int li);
};

class Engine {
public:
    // Thrown when an effect names an image the chapter does not carry (the jar would throw).
    struct Unavailable : std::runtime_error { using std::runtime_error::runtime_error; };
    using Exists = std::function<bool(const ImageRef&)>;

    Engine(Bytes btlefc, Bytes btlanm, bool party_left = false);
    Obj* new_obj();                      // method_624
    Obj* actor(int x, int y);
    void free_obj(Obj*);                 // method_625
    int slot(const ImageRef&);
    int image(int kind, int entry, int palette);   // method_747
    // method_637; nullptr when the record is absent.
    Effect* start(int bank, int entry, Obj* base = nullptr, Obj* target = nullptr, int variant = -1,
                  int prio = 7, int weapon = -1, int eflags = 0);
    void step();                         // method_631, 626, 632, 598
    bool running() const;                // method_630: an effect still alive (not background)
    void stop(Effect*);                  // method_629: free its objects and the effect
    bool live(const Effect*) const;      // still in the pool
    bool any_moving() const;             // class_16.method_642 bit 4: an object still moving
    std::vector<const Picture*> draw_list() const;   // method_627 order
    std::optional<std::array<int, 4>> flash_fill() const;   // method_599 (r, g, b, a)

    void flash_fade(std::uint32_t c0, std::uint32_t c1, int n);   // method_613
    void flash_off();                    // method_614
    void flash_burst(std::uint32_t col); // method_615
    void sound(int id) { sounds.emplace_back(frame, id); }

    const Bytes btlefc, btlanm;
    bool party_left;
    Exists exists;
    // method_637 case 2: weapon(item, swing entry) -> (bip0 entry, palette), or none (boot §13 + items).
    std::function<std::optional<std::pair<int, int>>(int, int)> weapon;
    std::map<int, ImageRef> slots;
    std::vector<std::pair<int, int>> sounds;   // (frame, id)
    std::array<int, 11> flash{};               // field_534
    int frame = 0;
private:
    void anim(Picture&, int bank, int entry);   // method_633
    void layout(Obj&, int prio);                // method_634
    void flash_tick();                          // method_598
    std::vector<std::unique_ptr<Obj>> storage_;
    std::vector<Obj*> objects_;
    std::vector<std::unique_ptr<Effect>> effects_;
    std::map<ImageRef, int> slot_of_;
    int next_obj_ = 0;
};

// ---- drawing (class_18.method_841 into the DoJa stub's integer canvas)
struct Canvas {
    Image& img;
    // DoJa stub blending: (c * a + d * (255 - a)) / 255 per channel; alpha 0 and
    // transparent source texels are skipped.
    void fill(int x, int y, int w, int h, int r, int g, int b, int a);
    // drawImage(img, dx, dy, sx, sy, w, h) with a class_18 attribute (0..7).
    void blit(const Image& src, int dx, int dy, int sx, int sy, int w, int h, int attr = 0, int alpha = 255);
};
using Images = std::function<const Image*(int slot)>;
void draw_picture(Canvas&, const Picture&, const Images&);
void draw(const Engine&, const Images&, Canvas&, bool flash = true);
// class_16's 11-int fade arrays (field_534 flash, field_535, field_536): method_598 steps one,
// method_599 gives its fill colour (r, g, b, a) or nothing.
void fade_tick(std::array<int, 11>&);
std::optional<std::array<int, 4>> fade_fill(const std::array<int, 11>&);

// Image slots from a chapter's packs, with the jar's empty-entry rule (class_2.method_45
// loads the next non-empty entry; a missing chpk sheet falls back to entry 2).
class ChapterImages {
public:
    ChapterImages(const doja::assets::Chapter&, const Engine&);
    const Image* operator()(int slot);
    bool exists(const ImageRef&);
private:
    const Image* load(const ImageRef&);
    const doja::assets::Chapter& chapter_;
    const Engine& engine_;
    std::array<Bytes, 3> bip_;
    std::map<ImageRef, std::optional<Image>> cache_;
};
int jar_entry(const Bytes& pack, int entry);

// ---- the title screen (j.java case 1 / j.c(Graphics))
// j.field a (static int[27]): the colour table the chapter record's 938/939 index (ARGB).
std::uint32_t jar_colour(int index);
// Runs the chapter's three bank-7 effects (record §0 fields 940/941) to their end and
// draws them over white into the 256 x 336 title picture, as the jar does.
Image compose_title(const doja::assets::Chapter&, const std::array<int, 3>& effects,
                    const std::array<std::array<int, 2>, 3>& positions, std::uint32_t background = 0xFFFFFFFFu);
}  // namespace trainman::mfx
