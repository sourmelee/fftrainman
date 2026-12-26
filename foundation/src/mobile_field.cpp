// Native port of the Mobile field update (class_10). Method names in comments are the
// decompile's; see docs/trainman/MOBILE_FIELD_RUNTIME.md for evidence and gaps.
#include "trainman/language.hpp"
#include "trainman/mobile_field.hpp"
#include "trainman/sine.hpp"
#include <algorithm>
#include <cstdio>
#include <stdexcept>

namespace trainman::mfield {
namespace {
using doja::assets::Chapter;

int s16(const Bytes& b, std::size_t p) {
    if (p + 2 > b.size()) throw std::runtime_error("field_command_truncated");
    return std::int16_t(b[p] << 8 | b[p + 1]);
}
std::int32_t s32(const Bytes& b, std::size_t p) {
    if (p + 4 > b.size()) throw std::runtime_error("field_command_truncated");
    return std::int32_t(std::uint32_t(b[p]) << 24 | std::uint32_t(b[p + 1]) << 16 | std::uint32_t(b[p + 2]) << 8 | b[p + 3]);
}
std::int32_t wrap32(std::int64_t v) { return std::int32_t(std::uint32_t(std::uint64_t(v))); }
int jdiv(int a, int b) { return b == 0 ? 0 : a / b; }       // callers never divide by 0 in retail paths
int jmod(int a, int b) { return b == 0 ? 0 : a % b; }
std::int32_t calculate(std::int32_t a, int op, std::int32_t b) {           // method_405
    switch (op) {
    case 0: return b;
    case 1: return wrap32(std::int64_t(a) + b);
    case 2: return wrap32(std::int64_t(a) - b);
    case 3: return wrap32(std::int64_t(a) * b);
    case 4: return b ? (a == INT32_MIN && b == -1 ? a : a / b) : 0;
    case 5: return b && !(a == INT32_MIN && b == -1) ? a % b : 0;
    case 6: return a & b;
    case 7: return a | b;
    case 8: return a ^ b;
    default: return 0;
    }
}
bool check(std::int32_t a, int op, std::int32_t b) {                        // method_414
    switch (op) {
    case 0: return a == b; case 1: return a != b; case 2: return a > b; case 3: return a < b;
    case 4: return a >= b; case 5: return a <= b; case 6: return (a & b) != 0;
    case 7: return (a | b) != 0; case 8: return (a ^ b) != 0;
    default: return false;
    }
}
// field_322: action id -> packed behaviour word.
const std::pair<int, std::int32_t> actions[] = {
    {0, -464171006}, {1, -464170990}, {2, -464170974}, {3, -464170958}, {4, -464170942}, {5, -464170926},
    {6, -464170910}, {7, -464170894}, {8, -464170750}, {9, -464170734}, {10, -464170718}, {11, -464170717},
    {12, -464170713}, {13, -464170712}, {16, -464171007}, {17, -464170991}, {18, -464170975}, {19, -464170959},
    {20, -464170879}, {21, -464170863}, {22, -464170879}, {23, -464170863}, {24, -464170879}, {25, -464170863},
    {26, -464170783}, {27, -464170767}, {28, -464170751}, {29, -464170735}, {32, -464498400}, {33, -464432864},
    {34, -464367328}, {35, -464301792}, {36, -464236256}, {37, -469413600}, {38, -468365024}, {39, -467316448},
    {40, -466267872}, {41, -465219296}, {42, -531279584}, {43, -514502368}, {44, -497725152}, {45, -480947936},
    {48, -464170716}, {49, -464170720}, {50, -464170716}, {51, -464170720}, {64, -464191483}, {65, -464187387},
    {66, -464183291}, {67, -464179195}, {68, -464175099}, {69, -464170714}, {128, 72700192}, {129, 341135648},
    {130, 609571104}, {131, 878006560}, {132, 1146442016}, {133, 1414877472}, {134, 1683312928}, {135, 1951748384},
    {136, -2074783456}, {137, -1806348000}, {138, -1537912544}, {139, -1269477088}, {140, -1001041632},
    {141, -732606176}, {144, -464170719}, {145, -464170711}};
std::int32_t action_word(int id) {                                          // method_246
    for (const auto& a : actions) if (a.first == id) return a.second;
    return 0;
}
int action_type(int current, int id) {                                      // method_248
    const int v = action_word(id) & 15;
    return v == 10 ? current : v;
}
const int kind_of_action[10] = {0, 1, 2, 1, 1, 4, 3, 2, 2, 5};               // field_321
const int flag_bits[7] = {256, 64, 2, 512, 1024, 8, 16};                    // field_323
const int step_x[8] = {0, 0, -1, 1, -1, -1, 1, 1}, step_y[8] = {-1, 1, 0, 0, -1, 1, -1, 1};   // field_324
const int facing_of[8] = {0, 1, 2, 3, 0, 1, 0, 1};                          // field_325
const int turn[4][2] = {{2, 3}, {3, 2}, {1, 0}, {0, 1}};                    // field_326
const int attribute_table[16] = {0, 1, 2, 4, 8, 64, 128, 16, 32, 1280, 256, 512, 0, 0, 1024, 0};   // field_342
const int wait_trigger[24] = {36, 1, 2, 4, 7, 7, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 20, 21, 24, 32, 33, 35, 34};   // field_374
const std::uint32_t wait_keys[8] = {131076, 524544, 65552, 262208, 1048608, 0, 2097152, 4194304};   // field_376
const int camera_modes[13] = {0, 1, 2, 3, 1, 0, 0, 0, 0, 4, 2, 6, 4};       // field_344
const std::array<int, 11> no_chip{};
int dir_toward(int x0, int y0, int x1, int y1) {                            // method_255
    const int dx = x1 - x0, dy = y1 - y0;
    if (dx == 0) return dy < 0 ? 0 : 1;
    if (dy == 0) return dx < 0 ? 2 : 3;
    if (std::abs(dx) > std::abs(dy)) return dx < 0 ? 2 : 3;
    return dy < 0 ? 0 : 1;
}
int java_length(const std::string& s) {                                     // String.length() of UTF-8 text
    int n = 0;
    for (std::size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        const int len = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        n += len == 4 ? 2 : 1;
        i += std::size_t(len);
    }
    return n;
}
int arch(int a, int t, int n) {
    if (n == 0) return -1;
    return (wrap32(std::int64_t(wrap32(std::int64_t(wrap32(std::int64_t(a) * -4)) * t)) * t) / n + wrap32(std::int64_t(a << 2) * t)) / n;
}
int pack(int layer, int x, int y, int h = 0, int e = 0) { return x | y << 8 | h << 16 | layer << 20 | e << 24; }   // method_398
int unpack_y(int v) { return v >> 8 & 255; }                                // method_399
} // namespace

void Clock::tick(const doja::assets::Animation& a) {                        // class_18.method_840
    if (anim < 0 || std::size_t(anim) >= a.anims.size() || a.anims[std::size_t(anim)].frames.empty()) return;
    const auto& seq = a.anims[std::size_t(anim)];
    if (std::size_t(frame) >= seq.frames.size()) frame = int(seq.frames.size()) - 1;
    for (;;) {
        const int need = seq.frames[std::size_t(frame)].duration << 4;
        if (acc < need) { acc += speed; break; }
        acc -= need;
        if (seq.loop_to - seq.loop_from > 0 && frame == seq.loop_to) frame = seq.loop_from;
        else ++frame;
        if (std::size_t(frame) >= seq.frames.size()) frame = int(seq.frames.size()) - 1;
    }
}

Field::Field(const Chapter& chapter, TextSource text, std::uint64_t seed)
    : chapter_(chapter), text_(std::move(text)), rng_(std::int64_t(seed)) {
    constants_ = chapter.section(18);
    if (constants_.size() < 200) throw std::runtime_error("field_constants_short");
    const int common = c16(140);
    const Bytes bytes = doja::assets::map_bytes(chapter, common);
    if (bytes.empty()) throw std::runtime_error("common_events_missing");
    for (const auto& npc : doja::assets::parse_map(bytes).npcs) {
        Event e;
        std::copy(npc.record.begin(), npc.record.end(), e.rec.begin());
        e.cmds = npc.commands;
        common_.push_back(std::move(e));
    }
    shake_clear();
    tilt_[0] = c(155);
    zoom_[0] = c16(162);
    for (auto& p : pictures_) p = {-1, 0};
}
Field::~Field() = default;

Text Field::raw_text(int bank, int id) const { return text_ ? text_(bank, id) : Text{}; }
Text Field::fetch(int bank, int id) const {
    Text t = raw_text(bank, id);
    if (bank == 0 && lang::active()) {
        t.text = lang::tr(lang::story, t.text, chapter_.chapter_id(), id);
        t.speaker = lang::tr(lang::speaker, t.speaker);
    }
    t.text = expand(t.text); t.speaker = expand(t.speaker);
    return t;
}
std::string Field::expand(const std::string& s) const {
    if (!doja::assets::has_tags(s)) return s;
    auto resolve = [](const std::string& tag, long n, const void* ctx) -> std::string {   // class_20.method_1047
        const Field& f = *static_cast<const Field*>(ctx);
        const auto name = [n](const auto& list) { return n >= 0 && std::size_t(n) < list.size() ? list[std::size_t(n)].name : std::string(); };
        if (tag == "tmp") return std::to_string(f.state.variable(2, int(n)));
        if (tag == "cha") return name(f.party.members);
        if (tag == "par") { const int m = f.party.member_at(int(n)); return m >= 0 ? f.party.members[std::size_t(m)].name : std::string(); }
        if (tag == "ite") return name(f.tables().items);
        if (tag == "job") return name(f.tables().jobs);
        if (tag == "abc") return name(f.tables().commands);
        if (tag == "abp") return name(f.tables().abilities);
        if (tag == "mag") return name(f.tables().magic);
        return std::string();
    };
    try { return doja::assets::expand_tags(s, resolve, this); } catch (const std::exception&) { return s; }
}
bool Field::can_save() const {
    if (!loaded() || pending_ || ui_ || next_ui_ || mode_ != 0x20000 || mode_request_ != 0x20000 || (message_[0] != 0 && message_[0] != 4) || fade_[0] != 0 || busy(charas_[0])) return false;
    return !blocking_event();
}
bool Field::battle_fixed_party() const { return state.variable(0, c(44)) == 1; }
void Field::skip_battle() { finish_battle(0); }                             // the debug skip counts as won
void Field::finish_battle(int battle_flags) {
    if (!ui_ || ui_->kind != battle) return;
    ui_.reset();
    battle_flags_ = battle_flags;                                           // the field goes on in mode 262400
    const auto& now = party.slots[std::size_t(party.side)];
    for (int k = 0; k <= party.leader_slot() && k < 5; ++k)                 // a guest who joined in the battle can be the first (method_288)
        if (now[std::size_t(k)] != battle_slots_[std::size_t(k)]) { refresh_leader(); break; }
}
void Field::finish_name(const std::string& name) {
    if (!ui_ || ui_->kind != name_input) return;
    party.members[std::size_t(std::clamp(ui_->member, 0, 19))].name = name;
    finish_ui();
}
void Field::finish_ui(bool saved) {
    if (!ui_ || ui_->kind == battle || ui_->kind == chapter_end) return;
    if (ui_->kind == save || ui_->kind == chapter_save) save_result_ = saved ? 1 : 0;
    ui_.reset();
    set_mode_request(200704, 0);
}

int Field::c16(int i) const { return std::int16_t(c(i) << 8 | c(i + 1)); }
// A script names a figure that is not on the map. The phone's program stops there (a null reference); Android's passes over it, and
// chapters rebuilt from Android's scripts rely on that. Passed over and noted (ENHANCEMENT); no run of a dumped chapter comes here.
void Field::ghost(const char* what, int id) { if (ghosts.size() < 64) ghosts.insert(std::string(what) + ' ' + std::to_string(map_id_) + ':' + std::to_string(id)); }
void Field::fail(const std::string& why) { throw std::runtime_error(why); }

// ------------------------------------------------------------------------------- map load
// fresh = the load begins now (method_180's block for mode 65536). When a map's first scripts ask for
// the next map at once, that load follows in the same mode and what the block clears stays.
void Field::load_map(const Transition& t, bool fresh) {                     // method_190
    const Bytes b = doja::assets::map_bytes(chapter_, t.map);
    if (b.empty()) fail("map_missing_" + std::to_string(t.map));
    if (t.map < c16(136) || t.map > c16(138)) fail("map_out_of_range_" + std::to_string(t.map));
    const auto m = doja::assets::parse_map(b);
    header_ = b;
    map_id_ = t.map;
    if (fresh) {
        view_ = view_request_ = 0;                                          // method_502
        tilt_ = {c(155), 0, 0, 0, 0}; zoom_ = {c16(162), 0, 0, 0, 0};         // method_499
        shake_clear();                                                      // method_314
        choice_ = {}; for (auto& row : choice_rows_) row = {};              // method_304
        message_ = {}; message_[3] = 6; lines_.clear();                     // method_297
        for (auto& box : boxes_) box = {};                                  // method_320
        boxes_on_ = false;
        scroll_ = {};                                                       // method_341
        effects_reset();
        for (auto& p : pictures_) p = {-1, 0};                              // method_212
        picture_users_ = {};
        for (int k = 0; k < 32; ++k) load_slot(27 + k, std::nullopt);
        for (auto& ch : charas_) { ch.w[1] = -1; ch.w[18] &= ~32768; }
    }
    if (!t.keep) show_name_ = b[4] != 0;
    width_ = b[9]; height_ = b[10];
    outside_ = std::int16_t(b[11] << 8 | b[12]);
    background_ = s32(b, 13);
    f358_ = b[17]; f302_ = b[18]; f299_ = b[23];
    if (!t.keep) { f357_ = f358_; f301_ = f302_; f298_ = f299_; }
    header_bytes_ = {b[19], b[20], b[21], b[22]};
    flags_ = s32(b, 30);
    {                                                                       // field_336: the sheets reload only when they change
        const auto old_sheets = sheets_, old_palettes = palettes_;
        sheets_ = m.tilesets; palettes_ = m.palettes;
        if (!flag(2048))
            for (int k = 0; k < 2; ++k)
                if (old_sheets[std::size_t(k)] != sheets_[std::size_t(k)] || old_palettes[std::size_t(k)] != palettes_[std::size_t(k)] || !psrc_[std::size_t(59 + k)]) {
                    load_slot(59 + k, std::nullopt);                        // class_2.method_65
                    if (sheets_[std::size_t(k)] != -1) load_slot(59 + k, doja::assets::tileset_paletted(chapter_, sheets_[std::size_t(k)], palettes_[std::size_t(k)]));
                }
    }
    far_ = b[28]; far_palette_ = b[29];
    for (int k = 0; k < 2; ++k) {
        chips_[std::size_t(k)].clear();
        if (sheets_[std::size_t(k)] < 0) continue;
        const auto set = doja::assets::parse_capk(chapter_.require("capk.dat"), sheets_[std::size_t(k)], k);
        for (const auto& t11 : set.tiles) {
            std::array<int, 11> r{};
            for (int i = 0; i < 11; ++i) r[std::size_t(i)] = t11[std::size_t(i)];
            chips_[std::size_t(k)].push_back(r);
        }
        if (!flag(2048))                                                    // water and fire: the sheet's colours turn (class_2.method_73)
            for (const auto& r : chips_[std::size_t(k)])
                if (r[10] != 0) {
                    static const int frames[8] = {22, 15, 7, 3, 2, 2, 2, 2};  // field_337
                    mpal::fx_set(pbank_, 59 + k, 3, 0, 0, set.trailer[0], set.trailer[1], frames[set.trailer[2] & 7], false, 0);
                    break;
                }
    }
    cells_ = m.layers;
    planes_ = m.attributes;
    map_name_ = m.name;
    far_clocks_.clear(); far_state_ = {}; far_anim_ = {};
    if (flag(0x100000)) {                                                   // method_377 / 375
        const Bytes& sec = chapter_.section(16);
        const int count = (s32(sec, 0) - 1) / 4;
        if (far_ < 0 || far_ >= count) fail("far_template_missing_" + std::to_string(far_));
        far_anim_ = doja::assets::parse_animation(sec, std::size_t(s32(sec, std::size_t(far_) * 4)));
        for (std::size_t k = 0; k < far_anim_.anims.size() && k < 3; ++k) { Clock cl; cl.play(int(k)); far_clocks_.push_back(cl); }
        if (!far_anim_.anims.empty() && !far_anim_.anims[0].frames.empty()) {   // the rect of animation 0 (LOW: part bounds)
            int x0 = 1 << 30, y0 = 1 << 30, x1 = -(1 << 30), y1 = -(1 << 30);
            for (const auto& part : far_anim_.anims[0].frames[0].parts) {
                int w = part.w, hh = part.h;
                if (part.kind == 0 && part.sprite >= 0 && std::size_t(part.sprite) < far_anim_.sprites.size()) {
                    const auto& sp = far_anim_.sprites[std::size_t(part.sprite)];
                    w = (part.attr & 4) ? sp.h : sp.w; hh = (part.attr & 4) ? sp.w : sp.h;
                }
                x0 = std::min(x0, part.x); y0 = std::min(y0, part.y); x1 = std::max(x1, part.x + w); y1 = std::max(y1, part.y + hh);
            }
            if (x1 > x0) { far_state_[2] = x0; far_state_[3] = y0; far_state_[4] = x1 - x0; far_state_[5] = y1 - y0; }
        }
    }
    fog_colour_ = std::int32_t(0xFF000000u | std::uint32_t(c(164)) << 16 | std::uint32_t(c(165)) << 8 | std::uint32_t(c(166)));
    areas_.clear();
    for (const auto& tr : m.triggers) areas_.insert(areas_.end(), {tr.id, tr.type, tr.x0, tr.y0, tr.x1, tr.y1});

    // charas: method_213 then the player (method_214). A keep reload (the return from a battle,
    // field_320[5] = 1) leaves every chara where it was and only reloads their pictures.
    for (int i = 0; i < 32 && !t.keep; ++i) {
        Chara& ch = charas_[std::size_t(i)];
        ch = Chara{};
        ch.w[20] = i; ch.w[0] = -1; ch.w[19] = -1; ch.w[28] = -1; ch.w[44] = 1; ch.w[1] = -1;
        ch.w[12] = c(52); ch.w[41] = ch.w[12]; ch.w[16] = c(64); ch.w[42] = ch.w[16];
        ch.w[27] = c(88); ch.w[11] = c(72); ch.w[10] = c(80);
        ch.w[18] |= 1091;
        place(ch, 0, 0, 0, 1);
    }
    Chara& pl = charas_[0];
    if (!t.keep) {
        int layer = t.layer, x = t.x, y = t.y, dir = t.dir;
        if (layer == -1) { layer = b[24]; x = b[25]; y = b[26]; dir = b[27]; }
        pl.w[0] = c(11); pl.w[12] = c(53); pl.w[41] = pl.w[12];
        pl.w[18] |= 3072;
        place(pl, layer, x, y, dir);
        set_mode(pl, 3);
        camera_ = 0;
    }

    // events: map records then the common pack
    events_.clear();
    for (const auto& npc : m.npcs) {
        Event e;
        std::copy(npc.record.begin(), npc.record.end(), e.rec.begin());
        e.cmds = npc.commands;
        events_.push_back(std::move(e));
    }
    map_count_ = int(events_.size());
    events_.insert(events_.end(), common_.begin(), common_.end());
    for (int i = 0; i < map_count_; ++i) {
        const auto& r = events_[std::size_t(i)].rec;
        if (r[7] != 0) continue;
        if (t.keep) {                                                       // method_216 + picture only
            if (Chara* ch = find_chara(events_[std::size_t(i)].id())) load_picture(*ch, std::int16_t(r[43] << 8 | r[44]), r[45]);
            continue;
        }
        Chara* slot = nullptr;
        for (auto& ch : charas_) if (ch.w[0] == -1) { slot = &ch; break; }
        if (!slot) continue;
        Chara& ch = *slot;
        ch.w[0] = events_[std::size_t(i)].id();
        ch.w[19] = i;
        load_picture(ch, std::int16_t(r[43] << 8 | r[44]), r[45]);
        place(ch, r[46], r[2] + r[54], r[3] + r[55], r[51]);
        ch.w[43] = r[40];
        ch.w[7] = r[41] - ch.w[24];
        ch.w[44] = r[41]; ch.w[45] = r[42];
        ch.w[12] = r[53]; ch.w[15] = r[50]; ch.w[16] = r[56]; ch.w[11] = r[49]; ch.w[10] = r[48]; ch.w[39] = r[57];
        ch.w[41] = ch.w[12]; ch.w[42] = ch.w[16]; ch.w[17] = 0;
        ch.w[18] = r[52] | ((r[6] & 1) ? 64 : 0) | ((r[6] & 2) ? 128 : 0);
        hide(ch);
    }
    if (const Member* lead = party.at(party.leader_slot())) {             // method_294 / 279
        load_picture(pl, lead->sheet, lead->palette);
        pl.w[43] = lead->record;
    }
    for (auto& ch : charas_) if (ch.w[0] != -1) bind_record(ch);

    condition_groups_ = 0;                                                  // field_390
    for (const auto& e : events_) {
        static const std::size_t sizes[6] = {4, 4, 8, 2, 2, 5};
        std::size_t at = 9;
        for (int g = 0; g < 6; ++g) { if (e.rec[at]) condition_groups_ |= 1 << g; at += 1 + sizes[g]; }
    }
    stacks_.assign(events_.size(), {});
    depth_.assign(events_.size(), 0);
    waits_.assign(events_.size(), {});
    for (std::size_t i = 0; i < waits_.size(); ++i) waits_[i][0] = int(i);
    trigger_count_ = 0;
    fade_ = {};
    update_camera();
    gil_window_ = false; timer_show_ = 0; floor_flash_ = false;
}

void Field::load_picture(Chara& ch, int sheet, int palette) {               // method_277 / 279, slots counted by use
    const auto drop = [&](int slot) {                                       // method_278
        if (--picture_users_[std::size_t(slot)] > 0) return;
        pictures_[std::size_t(slot)] = {-1, 0};
        if (view_ != 1) load_slot(27 + slot, std::nullopt);
    };
    for (int i = 0; i < 32; ++i)
        if (pictures_[std::size_t(i)][0] == sheet && pictures_[std::size_t(i)][1] == palette) {
            if (ch.w[1] == i) return;
            ++picture_users_[std::size_t(i)];
            if (ch.w[1] != -1) drop(ch.w[1]);
            ch.w[1] = i;
            return;
        }
    if (ch.w[1] != -1) { drop(ch.w[1]); ch.w[1] = -1; }
    int slot = -1;
    for (int i = 31; i >= 0; --i) if (pictures_[std::size_t(i)][0] == -1) slot = i;
    if (slot < 0) fail("chara_picture_slots_full");
    ch.w[1] = slot;
    pictures_[std::size_t(slot)] = {sheet, palette};
    picture_users_[std::size_t(slot)] = 1;
    if (view_ == 1) return;                                                 // 3D: a texture, no palette slot
    std::optional<doja::assets::PalettedImage> img;                         // class_2.method_47 into slot 27 + i
    try { img = doja::assets::pack_entry_paletted(chapter_.require("chpk.dat"), mfx::jar_entry(chapter_.require("chpk.dat"), sheet), palette); } catch (const std::exception&) {}
    load_slot(27 + slot, std::move(img));
}
void Field::bind_record(Chara& ch) {                                        // method_262
    const int rec = ch.w[43];
    if (!records_.count(rec)) records_.emplace(rec, doja::assets::field_animation_record(chapter_, rec));
    ch.record = rec;
    ch.clock = Clock{};                                                     // class_18.method_832 (animation 0)
    play(ch, ch.w[7]);
    ch.clock.speed = c(73 + ch.w[11]);
}

void Field::play(Chara& ch, int anim) {                                     // class_18.method_833: unknown animations are ignored
    if (ch.record < 0) { ch.clock.play(anim); return; }
    if (anim >= 0 && std::size_t(anim) < records_.at(ch.record).anims.size()) ch.clock.play(anim);
}

// ------------------------------------------------------------------------------- cells
int Field::chip_id(int layer, int x, int y) const {                         // method_354
    if (layer < 0 || layer > 1 || x < 0 || x >= width_ || y < 0 || y >= height_ || !flag(1 << layer)) return 0;
    return cells_[std::size_t(layer)][std::size_t(y * width_ + x)] & 0xFFFF;
}
const std::array<int, 11>& Field::chip(int layer, int x, int y) const {     // method_268
    const int id = chip_id(layer, x, y);
    const auto& set = chips_[std::size_t((id >> 8) & 1)];
    const std::size_t k = std::size_t(id & 255);
    return (id >> 8) < 2 && k < set.size() ? set[k] : no_chip;
}
int Field::attribute(int layer, int x, int y) const {                       // method_270
    int a;
    if (layer < 0 || layer > 1 || x < 0 || x >= width_ || y < 0 || y >= height_) a = 1;
    else if (!flag(65536 << layer)) a = 0;
    else {
        const auto& plane = planes_[std::size_t(layer)];
        const std::size_t k = std::size_t(y * (width_ / 2 + 1) + x / 2);
        a = k < plane.size() ? attribute_table[(plane[k] >> ((x & 1) << 2)) & 15] : 0;
    }
    return a != 0 ? a : chip(layer, x, y)[2];
}
int Field::layer_at(int layer, int x, int y) const {                        // method_234
    const int a = attribute(layer, x, y);
    if (a & 8) return 0;
    if (a & 4) return 1;
    return layer;
}
int Field::wrap_x(int layer, int x, int d) const { return flag(16777216 << layer) ? (x + width_ + d) % std::max(width_, 1) : x + d; }
int Field::wrap_y(int layer, int y, int d) const { return flag(67108864 << layer) ? (y + height_ + d) % std::max(height_, 1) : y + d; }
int Field::clamp_px(int layer, int v, int d, bool x) const {                // method_204 / 205
    const int span = (x ? width_ : height_) << 4;
    if (flag((x ? 16777216 : 67108864) << layer)) return (v + span + d) % std::max(span, 1);
    return std::min(std::max(v + d, 8), span - 8);
}
int Field::event_cell(const Event& e) const {                               // method_452
    int layer = e.rec[46], x = e.rec[2], y = e.rec[3];
    if (e.rec[7] == 0) {
        for (const auto& ch : charas_) if (ch.w[0] == e.id()) {
            const int t = target_of(ch);
            layer = t >> 20 & 15; x = t & 255; y = unpack_y(t);
        }
    }
    return pack(layer, x, y);
}
const Event* Field::region_event(int layer, int x, int y) const {           // method_451
    for (int i = 0; i < map_count_; ++i) {
        const Event& e = events_[std::size_t(i)];
        const int p = event_cell(e);
        int w = e.rec[4], h = e.rec[5];
        if (e.rec[7] == 0) { w = 1; h = 1; }
        const int ex = p & 255, ey = unpack_y(p);
        if ((p >> 20 & 15) == layer && x >= ex && x < ex + w && y >= ey && y < ey + h && appears(e)) return &e;
    }
    return nullptr;
}

// ------------------------------------------------------------------------------- for tools
std::vector<Field::Spot> Field::spots() const {
    std::vector<Spot> out;
    for (int i = 0; i < map_count_; ++i) {
        const Event& e = events_[std::size_t(i)];
        if (!appears(e)) continue;
        const int p = event_cell(e);
        Spot s{e.id(), e.kind(), p >> 20 & 15, p & 255, unpack_y(p), 1, 1, e.rec[7] != 0};
        if (s.region) { s.w = std::max<int>(e.rec[4], 1); s.h = std::max<int>(e.rec[5], 1); }
        else {                                              // a chara: only one that is shown
            bool shown = false;
            for (const auto& ch : charas_) if (ch.w[0] == e.id() && (ch.w[18] & 2048)) shown = true;
            if (!shown) continue;
        }
        out.push_back(s);
    }
    return out;
}
int Field::step_blocked(int layer, int x, int y, int dir) const {
    if (charas_.empty()) return 1;
    Chara& player = const_cast<Chara&>(charas_[0]);          // method_263 only reads it
    return blocked(player, layer, x, y, step_x[dir & 3], step_y[dir & 3]);
}
std::array<int, 3> Field::step_cell(int layer, int x, int y, int dir) const {
    const int nx = wrap_x(layer, x, step_x[dir & 3]), ny = wrap_y(layer, y, step_y[dir & 3]);
    if (nx < 0 || ny < 0 || nx >= width_ || ny >= height_) return {nx, ny, layer};
    return {nx, ny, layer_at(layer, nx, ny)};
}

// ------------------------------------------------------------------------------- charas
Chara* Field::find_chara(int id) {
    for (auto& ch : charas_) if (ch.w[0] == id) return &ch;
    return nullptr;
}
void Field::place(Chara& ch, int layer, int x, int y, int dir, int height) {   // method_222
    ch.w[2] = layer;
    ch.w[21] = (x << 4) + 8; ch.w[22] = (y << 4) + 8;
    ch.w[5] = height << 4;
    ch.w[3] = ch.w[21] / 16; ch.w[4] = ch.w[22] / 16;
    ch.w[38] = pack(ch.w[2], ch.w[3], ch.w[4], ch.w[5] / 16);
    face(ch, dir);
}
void Field::face(Chara& ch, int dir) {                                      // method_223
    ch.w[23] = dir & 7;
    ch.w[6] = facing_of[ch.w[23]];
    set_facing(ch, ch.w[6], false);
}
void Field::set_facing(Chara& ch, int f, bool force) {                      // method_224
    if (!(ch.w[18] & 256) || force) { ch.w[25] = ch.w[24]; ch.w[24] = f; }
}
void Field::hide(Chara& ch) {                                               // method_225
    ch.w[18] &= ~19456;
    if (ch.w[18] & 4) ch.w[18] |= 3072; else ch.w[18] &= ~3072;
    set_mode(ch, 5);
}
void Field::set_mode(Chara& ch, int m) {                                    // method_226
    if (ch.w[29] == m) return;
    if (ch.w[29] == 4) { ch.w[28] = -1; ch.w[33] = 0; ch.w[34] = 0; }
    ch.w[29] = m;
    switch (m) {
    case 1: case 3: act(ch, 144); break;
    case 2: act(ch, ch.w[15] != 1 ? 11 : 69); ch.w[17] = rng_.rand(ch.w[26]); break;
    case 4: next_command(ch); break;
    case 5: act(ch, 145); break;
    default: break;
    }
}
int Field::anim_offset(const Chara& ch) const {                             // method_245
    const auto& motion = chapter_.section(20);
    switch (kind_of_action[std::clamp(ch.w[30], 0, 9)]) {
    case 1: case 2: case 3: {
        const std::size_t k = std::size_t(2 + ch.w[39] * 9 + 5 + ch.w[24]);
        return k < motion.size() ? motion[k] : 0;
    }
    case 4: return ch.w[32];
    default: return 0;
    }
}
int Field::choose_dir(int facing, int x, int y, int action) {               // method_250
    const int f = facing_of[facing & 7];
    const int sel = action_word(action) & 4080;
    switch (sel) {
    case 128: return turn[f][0];
    case 144: return turn[f][1];
    case 160: case 176: return f ^ 1;
    case 192: case 208: return f;
    case 224: return turn[f][rng_.rand(2)];
    case 240: {
        int r = rng_.rand(3);
        for (int k = 0; k < 3; ++k) { if (r == 0) return k; if (f != k) --r; }
        return 0;
    }
    case 256: return dir_toward(x, y, charas_[0].w[3], charas_[0].w[4]);
    case 272: return dir_toward(x, y, charas_[0].w[3], charas_[0].w[4]) ^ 1;
    case 288: return facing;
    default: return sel >> 4 & 255;
    }
}
int Field::ahead(int layer, int x, int y, int dir) const {                  // method_253
    const int nx = std::min(std::max(wrap_x(layer, x, step_x[dir & 7]), 0), width_ - 1);
    const int ny = std::min(std::max(wrap_y(layer, y, step_y[dir & 7]), 0), height_ - 1);
    return pack(layer_at(layer, nx, ny), nx, ny);
}
int Field::target(const Chara& ch, int type, int layer, int x, int y, int h, int dir, int from) const {   // method_252
    int v = pack(layer, x, y);
    if (type == 2) return ahead(layer, x, y, dir);
    if (type == 4) {
        int at = layer, lift = 8;
        while (from < ch.w[34]) {
            const int cmd = ch.cmds[std::size_t(from++)];
            if (cmd == 49 || cmd == 51) break;
            type = action_type(type, cmd);
            dir = const_cast<Field*>(this)->choose_dir(dir, x, y, cmd);
            if (type == 2) { const int t = ahead(layer, x, y, dir); x = t & 255; y = unpack_y(t); at = t >> 20 & 15; }
            else if (type == 7) h = std::min(h + 1, c(90) - 1);
            else if (type == 8) h = std::max(h - 1, 0);
            int d = 0;
            switch (cmd) { case 20: d = -1; break; case 21: d = 1; break; case 22: d = -2; break;
                           case 23: d = 2; break; case 24: d = -4; break; case 25: d = 4; break; default: break; }
            lift = std::min(std::max(lift + d, 0), 16);
        }
        v = pack(at, x, y, h, lift);
    }
    return v;
}
int Field::target_of(const Chara& ch) const {                               // method_251
    return target(ch, ch.w[30], ch.w[2], ch.w[38] & 255, unpack_y(ch.w[38]), ch.w[38] >> 16 & 15, ch.w[23], ch.w[33]);
}
int Field::blocked(Chara& ch, int layer, int x, int y, int dx, int dy) const {   // method_263
    if ((ch.w[18] & 3136) != 3136) return 0;
    const int nx = wrap_x(layer, x, dx), ny = wrap_y(layer, y, dy);
    if (nx < 0 || nx >= width_ || ny < 0 || ny >= height_) return 1;
    int r = 0;
    if (x != nx || y != ny) {
        const int d = dir_toward(x, y, nx, ny);
        int from = chip(layer, x, y)[1];
        if (attribute(layer, x, y) & 2) from = 15;
        const int to = chip(layer, nx, ny)[1];
        if (!(from & (1 << d)) || !(to & (1 << (d ^ 1)))) r = 1;
    }
    const int a = attribute(layer, nx, ny);
    if (a & 2) r = 0;
    else if (a & 1) r = 1;
    else if (const Event* e = region_event(layer, nx, ny))
        if (ch.w[0] != e->id() && e->rec[7] != 0 && (e->rec[6] & 1)) r = 1;
    if ((a & 512) && &ch != &charas_[0]) r = 1;
    for (const auto& o : charas_) {
        if (r != 0) break;
        if (&o == &ch || (o.w[18] & 3136) != 3136) continue;
        if (o.w[3] == nx && o.w[4] == ny && o.w[2] == layer) r = 2;
        const int t30 = o.w[30];
        if (t30 == 1 || t30 == 2 || t30 == 4 || t30 == 7 || t30 == 8) {
            const int t = target_of(o);
            if ((t & 255) == nx && unpack_y(t) == ny && (t >> 20 & 15) == layer) r = 2;
        }
    }
    return r;
}
int Field::open_dirs(Chara& ch, int mask) { return open_dirs(ch, ch.w[2], ch.w[3], ch.w[4], mask); }   // method_237
int Field::open_dirs(Chara& ch, int layer, int x, int y, int mask) {        // method_238
    int r = 0;
    for (int d = 0; d < 4; ++d) {
        const int bit = 1 << d;
        if (!(mask & bit)) continue;
        if (ch.w[15] == 2 && ch.w[19] >= 0) {
            const auto& e = events_[std::size_t(ch.w[19])].rec;
            const int nx = wrap_x(layer, x, step_x[d]), ny = wrap_y(layer, y, step_y[d]);
            if (nx < e[2] || nx >= e[2] + e[4] || ny < e[3] || ny >= e[3] + e[5]) continue;
        }
        r |= blocked(ch, layer, x, y, step_x[d], step_y[d]) == 0 ? bit : (bit | 16 << d);
    }
    return r;
}
int Field::pick_dir(int mask) {                                             // method_239
    if (mask == 0) return 11;
    int n = 0;
    for (int d = 0; d < 4; ++d) if (mask & (1 << d)) ++n;
    int k = rng_.rand(n) + 1;
    for (int d = 0; d < 4; ++d) {
        if (mask & (1 << d)) --k;
        if (k == 0) return (mask & (16 << d)) ? d + 16 : d;
    }
    return 11;
}
void Field::bump(Chara& ch, int dir) {                                      // method_229 (+ method_217)
    const int dx = step_x[dir & 7], dy = step_y[dir & 7];
    if (blocked(ch, ch.w[2], ch.w[3], ch.w[4], dx, dy) != 2) return;
    const int nx = ch.w[3] + dx, ny = ch.w[4] + dy;
    Chara& p = charas_[0];
    if (p.w[3] == nx && p.w[4] == ny && p.w[2] == ch.w[2] && p.w[30] == 1) queue(26, ch.w[0]);
}
void Field::act(Chara& ch, int id) {                                        // method_244
    const int type = action_type(ch.w[30], id);
    const int dir = choose_dir(ch.w[24], ch.w[3], ch.w[4], id);
    const std::int32_t word = action_word(id);
    const int arg = (word & 61440) == 20480 ? 0 : (word >> 12 & 15);
    auto adjust = [](std::int32_t sel, int cur, int keep, int lo, int hi_excl, int min_step_lo) {
        (void)min_step_lo;
        switch (sel) {
        case 0: return std::min(cur + 1, hi_excl - 1);
        case 1: return std::max(cur - 1, lo);
        case 2: return hi_excl - 1;
        case 3: return lo;
        case 4: return keep;
        default: return cur;
        }
    };
    const int speed = adjust((word & 983040) >> 16, ch.w[16], ch.w[42], c(62), c(63), 0);
    const int walk = adjust((word & 15728640) >> 20, ch.w[12], ch.w[41], c(49), c(50), 0);
    int alpha = ch.w[27];
    switch ((word & 251658240) >> 24) {
    case 0: alpha = std::min(alpha + 1, c(87)); break;
    case 1: alpha = std::max(alpha - 1, c(86)); break;
    case 2: alpha = c(87); break;
    case 3: alpha = c(86); break;
    default: break;
    }
    int flags = ch.w[18];
    const std::uint32_t top = std::uint32_t(word) & 0xF0000000u;
    if (top != 0xE0000000u) {
        const int v = int(top >> 28), bit = flag_bits[std::min(v / 2, 6)];
        flags = (v & 1) == 0 ? flags | bit : flags & ~bit;
    }
    ch.w[31] = ch.w[30]; ch.w[30] = type;
    ch.w[16] = speed; ch.w[12] = walk; ch.w[32] = arg; ch.w[27] = alpha; ch.w[18] = flags;
    ch.w[17] = 0; ch.w[26] = 0;
    ch.w[38] = pack(ch.w[2], ch.w[3], ch.w[4], ch.w[5] / 16);
    if (ch.w[30] == 4) {
        ch.w[9] = id == 50 ? 0 : c(89);
        const int t = target_of(ch);
        ch.w[35] = (t & 255) - (ch.w[38] & 255);
        ch.w[36] = unpack_y(t) - unpack_y(ch.w[38]);
        ch.w[8] = (t >> 16 & 15) - (ch.w[38] >> 16 & 15);
        ch.w[37] = (t >> 24 & 15) - 8;
    }
    face(ch, dir);
    ch.w[25] = ch.w[24];
    switch (ch.w[30]) {
    case 2: case 4: case 7: case 8: ch.w[26] = c(54 + ch.w[12]); break;
    case 3: case 5: case 6: ch.w[26] = c(65 + ch.w[16]); break;
    default: ch.w[26] = 0;
    }
    if (ch.w[30] != 0) {
        const auto& motion = chapter_.section(20);
        int base = 0;
        const int k = kind_of_action[std::clamp(ch.w[30], 0, 9)];
        if (k == 1) base = ch.w[44] - (std::max(ch.w[44] - 1, 0) % 4);
        else if (k >= 2 && k <= 4) { const std::size_t i = std::size_t(2 + ch.w[39] * 9 + k); base = i < motion.size() ? motion[i] : 0; }
        else if (k == 5) base = ch.w[45];
        if (!(ch.w[18] & 512)) {
            const int anim = base + anim_offset(ch);
            if (ch.w[7] != anim) {
                const int frame = ch.clock.frame, acc = ch.clock.acc;
                play(ch, anim);
                ch.clock.speed = c(73 + ch.w[11]);
                if (ch.w[18] & 16) { ch.clock.frame = frame; ch.clock.acc = acc; }
            }
            ch.w[40] = base; ch.w[7] = anim;
        }
    }
}
void Field::next_command(Chara& ch) {                                       // method_241
    while (ch.w[33] < ch.w[34]) {
        const int cmd = ch.cmds[std::size_t(ch.w[33])];
        if (ch.w[30] == 4 && action_type(ch.w[30], cmd) != 0) { ++ch.w[33]; continue; }
        const int t30 = ch.w[30];
        if ((t30 == 1 || t30 == 2 || t30 == 4 || t30 == 7 || t30 == 8) && ch.w[16] != c(63) - 1) { act(ch, 11); return; }
        bool ok = true;
        if (cmd == 8 && ch.w[3] == charas_[0].w[3] && ch.w[4] == charas_[0].w[4]) ok = false;
        else {
            const int type = action_type(ch.w[30], cmd);
            const int dir = choose_dir(ch.w[23], ch.w[3], ch.w[4], cmd);      // asked for every command: a random turn draws here and again in act
            if (type == 2 || type == 4) {
                const int t = target(ch, type, ch.w[2], ch.w[3], ch.w[4], ch.w[5] / 16, dir, ch.w[33]);
                ok = blocked(ch, t >> 20 & 15, ch.w[3], ch.w[4], (t & 255) - ch.w[3], unpack_y(t) - ch.w[4]) == 0;
            }
        }
        if (!ok) {
            if (action_type(ch.w[30], cmd) == 2) {
                const int dir = choose_dir(ch.w[23], ch.w[3], ch.w[4], cmd);
                act(ch, 16 + facing_of[dir & 7]);
                bump(ch, dir);
            }
            if (!(ch.w[18] & 8192)) { act(ch, 11); return; }
            ++ch.w[33];
        } else {
            ++ch.w[33];
            act(ch, cmd);
            if (ch.w[30] == 0) continue;
            return;
        }
    }
}
bool Field::step(Chara& ch) {                                               // method_230
    ++ch.w[17];
    const int len = std::max(ch.w[26], 1);
    if (ch.w[30] == 2) {
        const int sx = step_x[ch.w[23]], sy = step_y[ch.w[23]];
        const int n = std::min(ch.w[17], ch.w[26]);
        const int p = std::min(std::max(n - 1, 0), ch.w[26] - 1);
        int x = clamp_px(ch.w[2], ch.w[21] - (sx << 4) * p / len, (sx << 4) * n / len, true);
        int y = clamp_px(ch.w[2], ch.w[22] - (sy << 4) * p / len, (sy << 4) * n / len, false);
        if (n == ch.w[26]) { x = (x / 16 << 4) + 8; y = (y / 16 << 4) + 8; }
        ch.w[21] = x; ch.w[22] = y;
    } else if (ch.w[30] == 4) {
        const int n = std::min(ch.w[17], ch.w[26]), p = std::min(std::max(n - 1, 0), ch.w[26] - 1);
        const int dx = ch.w[35] << 4, dy = ch.w[36] << 4, dh = ch.w[8] << 4;
        auto arc = [&](int t) { return arch(ch.w[9], t, len); };          // class_20.method_1011
        int x = clamp_px(ch.w[2], ch.w[21] - dx * p / len, dx * n / len, true);
        int y = clamp_px(ch.w[2], ch.w[22] - dy * p / len, dy * n / len, false);
        int h = ch.w[5] - (dh * p / len + arc(p)) + dh * n / len + arc(n);
        const int turned = ch.w[37] * n / len, before = ch.w[37] * p / len;      // commands 20 to 25 inside a jump: quarter turns in the air
        if (turned != before) {
            int d = ch.w[24];
            for (int k = 0; k < std::abs(turned - before); ++k) d = turn[d][turned > 0 ? 1 : 0];
            set_facing(ch, d, false);
        }
        if (n == ch.w[26]) { x = (x / 16 << 4) + 8; y = (y / 16 << 4) + 8; h = h / 16 << 4; }
        ch.w[21] = x; ch.w[22] = y; ch.w[5] = h;
    } else if (ch.w[30] == 7 || ch.w[30] == 8) {
        const int n = std::min(ch.w[17], ch.w[26]), p = std::min(std::max(n - 1, 0), ch.w[26] - 1);
        const int s = ch.w[30] == 7 ? -1 : 1;
        ch.w[5] = ch.w[5] - (n << 4) / len * s + (p << 4) / len * s;
    }
    ch.w[3] = ch.w[21] / 16; ch.w[4] = ch.w[22] / 16;
    ch.w[2] = layer_at(ch.w[2], ch.w[3], ch.w[4]);
    if (ch.w[25] != ch.w[24]) {
        const int anim = ch.w[40] + anim_offset(ch);
        ch.w[7] = anim; ch.w[25] = ch.w[24];
        if (!(ch.w[18] & 512)) {
            const int frame = ch.clock.frame, acc = ch.clock.acc;
            play(ch, anim);
            ch.clock.frame = frame; ch.clock.acc = acc;
        }
    }
    if ((ch.w[18] & 2) && ch.record >= 0) ch.clock.tick(records_.at(ch.record));
    return busy(ch);
}
bool Field::commanded(int event_id) const {                                 // method_437
    for (const auto& ch : charas_)
        if ((ch.w[18] & 2048) && ch.w[28] == event_id && ch.w[29] == 4) return true;
    return false;
}
void Field::update_visibility() {                                           // method_447
    for (const auto& e : events_) {
        if (e.rec[7] != 0) continue;
        Chara* ch = find_chara(e.id());
        if (!ch) continue;
        if (appears(e)) {
            if (!(ch->w[18] & 16384)) { ch->w[18] |= 19456; set_mode(*ch, 2); }
        } else if (ch->w[18] & 16384) hide(*ch);
    }
}
void Field::update_charas(const Input& in) {
    for (auto& ch : charas_) {
        if (!(ch.w[18] & 2048)) continue;
        switch (ch.w[29]) {
        case 1:
            if (!busy(ch)) set_mode(ch, &ch == &charas_[0] ? 3 : 2);
            step(ch);
            break;
        case 2: {
            bool running = false;
            for (std::size_t i = 0; i < events_.size(); ++i)
                for (int d = 0; d < depth_[i]; ++d) if (stacks_[i][std::size_t(d)][0] == 1 && events_[std::size_t(stacks_[i][std::size_t(d)][5])].id() == ch.w[0]) running = true;
            const int t30 = ch.w[30];
            const bool moving = t30 == 1 || t30 == 2 || t30 == 4 || t30 == 7 || t30 == 8;
            if (!running) {
                if (!busy(ch)) {
                    int mask = 0;
                    if ((!moving || ch.w[16] == c(63) - 1) && (ch.w[15] == 2 || ch.w[15] == 3)) mask = open_dirs(ch, 15);
                    if (mask) { const int d = pick_dir(mask); act(ch, d); bump(ch, ch.w[6]); }
                    else act(ch, ch.w[15] != 1 ? 11 : 69);
                }
            } else if (!moving || !busy(ch)) act(ch, 144);
            step(ch);
            break;
        }
        case 3: {
            if (!busy(ch)) {
                if (!blocking_event() && !leaving()) {
                    const auto held = [&](std::uint32_t m) { return (in.held & m) != 0; };
                    const int want = held(keys::up) ? 1 : held(keys::down) ? 2 : held(keys::left) ? 4 : held(keys::right) ? 8 : 0;
                    const int open = open_dirs(ch, want);
                    const int allowed = run_filter(28);                               // method_461
                    const int mask = open | ((open & ~allowed & 15) << 4);
                    if (mask) {
                        act(ch, pick_dir(mask));
                        const int d = ch.w[6];
                        const int nx = ch.w[3] + step_x[d], ny = ch.w[4] + step_y[d];
                        for (auto& o : charas_)
                            if (&o != &ch && (o.w[18] & 3136) == 3136 && o.w[3] == nx && o.w[4] == ny && o.w[2] == ch.w[2]) {
                                const int t = o.w[30];
                                if (!(t == 1 || t == 2 || t == 4 || t == 7 || t == 8) && busy(o)) queue(25, o.w[0]);
                            }
                    } else act(ch, 144);
                } else act(ch, 144);
            }
            step(ch);
            if (ch.w[30] == 2 && ch.w[17] == ch.w[26]) queue(19, 0);
            break;
        }
        case 4:
            if (!busy(ch)) { if (ch.w[33] < ch.w[34]) next_command(ch); else set_mode(ch, &ch == &charas_[0] ? 3 : 2); }
            step(ch);
            if (!busy(ch) && !(ch.w[33] < ch.w[34])) queue(20, ch.w[20]);
            break;
        case 5: step(ch); break;
        default: break;
        }
    }
}
void Field::update_far() {                                                  // display.update_far
    const int n = int(far_clocks_.size());
    if (n > 1) {
        auto seam = [](int cells, int now, int last) {
            int d = now - last;
            if (std::abs(d) > (cells << 4) - 16) d = last < 0 ? now - (last + (cells << 4)) : now + (cells << 4) - last;
            return d;
        };
        const int ax = far_state_[0] + seam(width_, scroll_[0], scroll_[4]);
        const int ay = far_state_[1] + seam(height_, scroll_[2], scroll_[6]);
        int k = c(151) * n;
        for (int i = 0; i < n; ++i) {
            if (i > 0) {
                far_state_[std::size_t(i + 6)] = k * far_state_[4] ? ax % (k * far_state_[4]) : 0;
                far_state_[std::size_t(i + 9)] = k * far_state_[5] ? ay % ((k << 1) * far_state_[5]) : 0;
            }
            k /= 2;
        }
        far_state_[0] = ax; far_state_[1] = ay;
    }
    for (auto& cl : far_clocks_) cl.tick(far_anim_);
}
void Field::update_camera() {                                               // method_348 / field_layers.update_scroll
    const Chara& cam = charas_[std::size_t(camera_)];
    for (int L = 0; L < 2; ++L) {
        scroll_[std::size_t(L + 4)] = scroll_[std::size_t(L)];
        scroll_[std::size_t(L + 6)] = scroll_[std::size_t(L + 2)];
        const int m = camera_modes[std::min<int>(((flags_ & (L ? 0xC0 : 0xB0)) >> 4) & 15, 12)];
        auto follow = [&](int cur, int span, int pos, int half) {
            if (m == 0) cur = span / 2;
            if (m & 1) cur = pos - half;
            else if (m & 4) cur = span > 0 ? std::min(std::max(pos - half, 0), span) : span / 2;
            if (m & 2) cur /= 2;
            return cur;
        };
        const int ox = flag(0x1000) ? cam.w[13] : 0, oy = flag(0x1000) ? cam.w[14] : 0;
        scroll_[std::size_t(L)] = follow(scroll_[std::size_t(L)], (width_ - 15) << 4, cam.w[21] + ox, 120);
        scroll_[std::size_t(L + 2)] = follow(scroll_[std::size_t(L + 2)], (height_ - 20) << 4, cam.w[22] + oy, 160);
        const int spans[2] = {width_ << 4, height_ << 4};
        const bool drifting = scroll_[std::size_t(L + 8)] != 0 || scroll_[std::size_t(L + 10)] != 0;   // method_347 (op 0x2e)
        for (int a = 0; a < 2; ++a) {
            const std::size_t k = std::size_t(L + 2 * a);
            const int turn = spans[a] << 12;
            if (drifting && turn > 0) scroll_[k + 12] = (scroll_[k + 12] + scroll_[k + 8] + turn) % turn;
            scroll_[k + 16] = scroll_[k + 20];
            const int at = scroll_[k] - ((shake_[2] & 1) ? shake_[std::size_t(6 + a)] : 0);
            scroll_[k + 20] = drifting && spans[a] > 0 ? (at + (scroll_[k + 12] >> 12)) % spans[a] : at;
        }
    }
}

// ------------------------------------------------------------------------------- events
bool Field::appears(const Event& e) const {                                 // method_446
    static const int sizes[6] = {4, 4, 8, 2, 2, 5};
    const auto& r = e.rec;
    std::size_t p = 9;
    for (int g = 0; g < 6; ++g) {
        const bool on = r[p++] != 0;
        if (on) {
            bool ok = true;
            Bytes b(r.begin(), r.end());
            if (g == 0 || g == 1) ok = state.flag(r[p], s16(b, p + 1)) == (r[p + 3] != 0);
            else if (g == 2) ok = check(state.variable(r[p], s16(b, p + 1)), r[p + 7], s32(b, p + 3));
            else if (g == 3) ok = item_query(s16(b, p), 3, 0) != 0;
            else if (g == 4) { ok = false; for (int k = 0; k < 5; ++k) ok |= party.member_at(k) == s16(b, p); }
            else {
                const int from = s32(b, p), to = from + 15;
                switch (r[p + 4]) {
                case 0: ok = timer_ >= from && timer_ < to; break;
                case 1: ok = timer_ < from || timer_ >= to; break;
                case 2: ok = timer_ >= to; break;
                case 3: ok = timer_ < from; break;
                case 4: ok = timer_ >= from; break;
                case 5: ok = timer_ <= to; break;
                default: ok = false;
                }
            }
            if (!ok) return false;
        }
        p += std::size_t(sizes[g]);
    }
    return true;
}
int Field::event_index(int id) const {
    for (std::size_t i = 0; i < events_.size(); ++i) if (events_[i].id() == id) return int(i);
    return -1;
}
int Field::run_filter(int constant) {                                      // method_460 / 461: a common event as a function
    const int i = event_index(c16(12) | c(constant));
    if (i < 0) return 15;
    push_frame(i, 0, events_[std::size_t(i)].kind() == 5, i, 0);
    run_event(i, true);
    return state.variable(2, 0);
}
std::vector<std::uint8_t> Field::filtered_ways(int layer) {
    std::vector<std::uint8_t> out(std::size_t(std::max(width_ * height_, 0)), 15);
    if (charas_.empty() || blocking_event()) return out;
    auto& w = charas_[0].w;
    const auto kept = w;
    const auto before = state;
    w[2] = layer;
    for (int y = 0; y < height_; ++y)
        for (int x = 0; x < width_; ++x) {
            w[3] = x; w[4] = y;
            out[std::size_t(y * width_ + x)] = std::uint8_t(run_filter(28) & 15);
        }
    w = kept;
    state = before;
    return out;
}
bool Field::filter_event(int constant) { return event_index(c16(12) | c(constant)) >= 0 && run_filter(constant) == 1; }
bool Field::blocking_event() const {                                        // method_464
    for (std::size_t i = 0; i < events_.size(); ++i)
        if (depth_[i] > 0 && stacks_[i][0][4] == 0 && stacks_[i][0][0] == 1) return true;
    return false;
}
bool Field::queued(int type, int id) const {
    for (int i = 0; i < trigger_count_; ++i)
        if (triggers_[std::size_t(i)][0] == type && triggers_[std::size_t(i)][1] == id) return true;
    return false;
}
void Field::queue(int type, int id) {
    if (trigger_count_ < 32) triggers_[std::size_t(trigger_count_++)] = {type, id};
}
void Field::push_frame(int owner, int st, int nonblocking, int event, int pc) {   // method_456
    auto& d = depth_[std::size_t(owner)];
    if (d == 10) return;
    stacks_[std::size_t(owner)][std::size_t(d)] = {1, owner, event >= map_count_ ? 1 : 0, st, nonblocking, event, pc};
    ++d;
}
std::array<int, 7>* Field::pop_frame(int owner) {                           // method_457
    auto& d = depth_[std::size_t(owner)];
    if (d == 0) return nullptr;
    --d;
    auto& f = stacks_[std::size_t(owner)][std::size_t(d)];
    f[0] = 0;
    return &f;
}
void Field::masked_u8(const Bytes& c, int at, int n, int* out) const {      // method_483
    if (std::size_t(at + 1 + n) > c.size()) throw std::runtime_error("field_command_truncated");
    for (int k = 0; k < n; ++k) out[k] = indirect((c[std::size_t(at)] >> k) & 1, c[std::size_t(at + 1 + k)]);
}
void Field::masked_s16(const Bytes& c, int at, int n, int* out) const {     // method_484
    for (int k = 0; k < n; ++k) out[k] = indirect((c.at(std::size_t(at)) >> k) & 1, s16(c, std::size_t(at + 1 + 2 * k)));
}
std::int32_t Field::reference(int target, int p2, int k, int i) {          // method_407
    switch (target) {
    case 0: if (i < 0 || i > 9) fail("reference_constant_index"); return i;
    case 1: return state.flag(k, i) ? 1 : 0;
    case 2: return i != 0 ? 1 : 0;
    case 3: return state.variable(k, i);
    case 4: return member_query(p2, k, i);
    case 5: return party_value(p2, k, i);
    case 6: return event_query(p2, k, i);
    case 7: return item_query(p2, k, i);
    case 8:                                                                 // method_412
        switch (k) {
        case 0: return i == 0 ? state.variable(0, c(46)) : i == 1 ? state.variable(0, c(45)) : i == 2 ? state.variable(0, c(44)) : 0;
        case 1: if (i == 0) return pack(state.variable(0, c(43)), state.variable(0, c(41)), state.variable(0, c(42)));
                return i == 1 ? state.variable(0, c(41)) : i == 2 ? state.variable(0, c(42)) : i == 3 ? state.variable(0, c(43)) : 0;
        case 2: return state.variable(0, c(44));
        case 3: return (battle_flags_ & 1024) ? 2 : (battle_flags_ & 512) ? 0 : 1;   // class_16.field_608
        default: return 0;
        }
    case 9: case 10: return i;
    case 11: return system_value(k, i);
    case 14: {                                                              // cell queries
        const int L = i >> 20 & 15, x = i & 255, y = unpack_y(i);
        switch (k) {
        case 0: return chip_id(L, x, y);
        case 1: { const Event* e = region_event(L, x, y); return e ? e->id() : -1; }
        case 2: return chip(L, x, y)[1];
        case 3: return attribute(L, x, y);
        case 4: return chip(L, x, y)[7];
        case 5: return chip(L, x, y)[8];
        case 6: return chip(L, x, y)[9];
        default: return 0;
        }
    }
    case 15: return k + rng_.rand(wrap32(std::int64_t(i - k) * 10)) / 10;
    case 16: return wrap32(std::int64_t(k) | std::int64_t(i) << 8 | std::int64_t(p2) << 20);
    case 17: {
        static const int k0[12] = {1, 2, 3, 4, 7, 8, 9, 5, 6, 13, 14, 15};
        int q = -1;
        if (k == 0 && i >= 0 && i < 12) q = k0[i];
        if (k == 1 && (i == 0 || i == 1)) q = 10 + i;
        switch (q) {                                                         // method_402
        case 1: return f298_;
        case 2: return int(areas_.size() / 6);
        case 3: return header_bytes_[0]; case 4: return header_bytes_[1];
        case 5: return header_bytes_[2]; case 6: return header_bytes_[3];
        case 7: return f357_; case 8: return f301_;
        case 9: { int s = 0; for (std::size_t a = 0; a + 1 < areas_.size(); a += 6) s += areas_[a + 1]; return s; }
        case 10: return flag(2048) ? 1 : 0;
        case 11: return flag(256) ? 1 : 0;
        case 13: return f299_; case 14: return f358_; case 15: return f302_;
        default: return 0;
        }
    }
    case 18: { const std::size_t a = std::size_t(p2 * 6 + k); return a < areas_.size() ? areas_[a] : 0; }
    default:
        if (target == 12 || target == 13 || target > 18) return 0;
        fail("reference_target_" + std::to_string(target) + "_not_implemented");
    }
}

const mdata::Tables& Field::tables() const {
    if (!tables_) { tables_ = std::make_unique<mdata::Tables>(mdata::read_tables(chapter_)); mdata::translate(*tables_); }
    return *tables_;
}
void Field::change_language() {                                             // the tables keep their place: menus and battles point at them
    if (tables_) { *tables_ = mdata::read_tables(chapter_); mdata::translate(*tables_); }
    for (auto& m : party.members) m.name = lang::shown_name(m.name);
}

void Field::new_game() {
    const auto& t = tables();
    if (chapter_.chapter_id() >= t.chapters.size()) fail("chapter_id_out_of_range");
    mparty::Progression(t, party).new_game(chapter_.require("chara_set.dat"), t.chapters[chapter_.chapter_id()], chapter_.chapter_id());
    for (auto& m : party.members) m.name = lang::shown_name(m.name);
    state.bank5_variables = {int(chapter_.chapter_id()), int(chapter_.chapter_id())};   // field_987, 988
    state.bank5_flags = 0;
    save_flags = chapters_played = 0;
    dungeon_ = {-1, 0, 0, 0};                                               // method_861
    state.home_page = state.page = field::page_of(chapter_.chapter_id());
    refresh_leader();
}
msave::Slot Field::slot_state(int seconds) const {
    msave::Slot s;
    const auto& p = charas_[0].w;
    s.f989 = save_flags; s.played = chapters_played; s.seconds = seconds;
    s.map = map_id_; s.layer = p[2]; s.x = p[3]; s.y = p[4]; s.dir = p[6];
    s.map_name = map_name_;
    s.bgm = f357_; s.ambient = f301_; s.f298 = f298_;
    s.timer_flags = timer_flags_; s.timer = timer_;
    s.dungeon = dungeon_;
    return s;
}
bool Field::continue_slot(const Bytes& image, int* seconds) {
    new_game();                                                             // method_862
    msave::Slot s;
    if (!msave::load(image, tables(), chapter_.chapter_id(), party, state, s)) return false;
    take(s);
    for (auto& m : party.members) m.name = lang::shown_name(m.name);
    if (seconds) *seconds = s.seconds;
    request_map(s.map, s.layer, s.x, s.y, s.dir, 1);                        // class_10.method_177
    return true;
}
bool Field::start_from(const std::vector<Bytes>& images, bool raise) {
    msave::Slot s;
    if (!msave::inherit(images, chapter_, tables(), party, state, s)) return false;
    state.home_page = state.page = field::page_of(chapter_.chapter_id());
    if (raise) msave::raise_level(images, tables(), chapter_.chapter_id(), party);
    take(s);
    for (auto& m : party.members) m.name = lang::shown_name(m.name);
    request_map(start_map(), -1, 0, 0, 0);                                  // class_10.method_176
    return true;
}
Field::Traveller Field::leave() const {
    if (!ui_ || (ui_->kind != other_chapter && (ui_->kind != chapter_end || ui_->args[0] < 2))) throw std::runtime_error("arrival_without_way");
    Traveller t{party, state, save_flags, chapters_played, timer_flags_, timer_, menu_rows, dungeon_, ui_->resume};
    if (ui_->kind == chapter_end) {                                         // through a gate: the chapter's beginning, as its program would start
        t.to = Transition{start_map(), -1, 0, 0, 0, 0, false};
        for (auto& w : t.state.flags[0]) w = 0;
        for (auto& v : t.state.variables[0]) v = 0;
        t.menu_rows = -1;
    }
    return t;
}
void Field::arrive(const Traveller& t) {
    party = t.party;
    state = t.state;
    state.bank5_variables = {int(chapter_.chapter_id()), int(chapter_.chapter_id())};
    state.other_chapter = -1;
    state.home_page = field::page_of(chapter_.chapter_id());
    state.turn_page(state.home_page);
    save_flags = t.save_flags; chapters_played = t.chapters_played;
    timer_flags_ = t.timer_flags; timer_ = t.timer;
    dungeon_ = t.dungeon;
    menu_rows = t.menu_rows;
    refresh_leader();
    request_map(t.to.map, t.to.layer, t.to.x, t.to.y, t.to.dir, t.to.mode, t.to.keep);
}
void Field::stay() {
    if (!ui_ || ui_->kind != other_chapter) return;
    ui_.reset();
    state.other_chapter = -1;
    state.turn_page(state.home_page);
    const auto& p = stood_;                                                 // not where the script led since
    const int back = p[3] ^ 1;                                              // turned round, a step before the door
    std::array<int, 3> to{p[1], p[2], p[0]};
    if (step_blocked(p[0], p[1], p[2], back) == 0) to = step_cell(p[0], p[1], p[2], back);
    request_map(map_id_, to[2], to[0], to[1], back, 0);
}
int Field::start_map() const { return tables().chapters.at(chapter_.chapter_id()).v943; }
void Field::take(const msave::Slot& s) {
    save_flags = s.f989; chapters_played = s.played;
    timer_flags_ = s.timer_flags; timer_ = s.timer;
    dungeon_ = s.dungeon;
    refresh_leader();
}

// class_10.method_487 .. method_491 on a member (null = empty slot: no effect).
void Field::member_condition(Member* m, int mask, bool set, bool repair) {
    if (!m) return;
    if (set) m->condition |= mask; else m->condition &= ~mask;
    if (!repair) return;
    if (m->condition & 192) {
        m->condition &= -8254;
        if (m->condition & 128) m->hp = 0;
    } else if (m->hp == 0) {
        m->hp = 1;
    }
}
void Field::member_hp(Member* m, int value, bool absolute) {
    if (!m || (m->condition & 64)) return;
    const int target = absolute ? value : wrap32(std::int64_t(m->hp) + value);
    const int floor = (m->condition & 128) ? 0 : 1;
    m->hp = std::min(std::max(target, floor), m->totals[0]);
    if ((m->condition & 128) && m->hp > 0) member_condition(m, 128, false, true);
}
void Field::member_mp(Member* m, int value, bool absolute) {
    if (!m || (m->condition & 192)) return;
    const int target = absolute ? value : wrap32(std::int64_t(m->mp) + value);
    m->mp = std::min(std::max(target, 0), m->totals[1]);
}

std::uint32_t Field::awaited_keys() const {
    std::uint32_t out = 0;
    for (const auto& w : waits_) if (w[1] == 2) for (int k = 0; k < 8; ++k) if (w[2] & 1 << k) out |= wait_keys[k];
    return out;
}

void Field::refresh_leader() {                                              // method_293 / 294
    if (charas_[0].w[18] & 32768) return;                                   // the script gave the player another look
    const int slot = party.leader_slot();
    if (const Member* m = party.at(slot)) {
        load_picture(charas_[0], m->sheet, m->palette);
        charas_[0].w[43] = m->record;
        bind_record(charas_[0]);
    }
}
void Field::set_slot(int slot, int member, int row) {
    if (slot < 0 || slot >= 5 || party.slot_of(member) != -1) return;
    party.slots[std::size_t(party.side)][std::size_t(slot)] = member;
    if (member != -1) party.members[std::size_t(std::clamp(member, 0, 19))].row = row;
    if (slot <= party.leader_slot()) refresh_leader();
}
std::int32_t Field::party_value(int p2, int group, int sel) {              // method_410
    const Chara& p = charas_[0];
    const auto& slots = party.slots[std::size_t(party.side)];
    switch (group) {
    case 0: return sel == 0 ? p2 : 0;
    case 1:
        switch (sel) {
        case 0: return pack(p.w[2], p.w[3], p.w[4]);
        case 1: return p.w[3]; case 2: return p.w[4]; case 3: return p.w[2]; case 4: return p.w[24];
        case 5: return map_id_;
        default: return 0;
        }
    case 2:
        if (sel >= 0 && sel < 5) return slots[std::size_t(sel)];
        if (sel == 5) return slots[std::size_t(party.leader_slot())];
        if (sel == 6) { int n = 0; for (int v : slots) if (v != -1) ++n; return n; }
        return 0;
    case 3: return party.gil[std::size_t(party.item_side)];                 // method_891
    case 4: return sel >= 0 && sel < 4 ? dungeon_[std::size_t(sel)] : 0;
    case 5: return sel >= 0 && sel < 20 ? (party.unlocked_jobs[std::size_t(sel / 8)] >> (sel % 8) & 1) : 0;
    case 6: return sel >= 0 && sel < 256 ? (party.side_magic[std::size_t(party.item_side)][std::size_t(sel / 8)] >> (sel % 8) & 1) : 0;
    case 7: return sel >= 0 && sel < 5 ? party.memory_pool[std::size_t(sel)] : 0;
    default: return 0;
    }
}

// method_413: system values. Play time is the 15 Hz field-update count (class_20.field_973
// counts milliseconds on the handset; FFTrainman derives it from updates, LOW).
std::int32_t Field::system_value(int group, int sel) {
    switch (group) {
    case 0: {
        const std::int64_t ms = std::int64_t(updates_) * 1000 / 15;
        switch (sel) {
        case 0: return timer_;
        case 1: return timer_ / 15 / 60;
        case 2: return timer_ / 15 % 60;
        case 3: return int(ms / 15 / 60 / 60);
        case 4: return int(ms / 15 / 60 % 60);
        case 5: return int(ms / 15 % 60);
        default: return 0;
        }
    }
    case 2: return state.bank5_variables[0];                                 // class_20.field_987: the chapter
    case 3: return sel == 8 ? 240 : sel == 9 ? 320 : 0;
    case 4:
        if (sel >= 0 && sel <= 2) {
            int r = 0;
            for (int k = 0; k < 8; ++k) {
                const bool on = ((sel == 0 ? input_.held : sel == 1 ? input_.pressed : input_.repeat) & wait_keys[k]) != 0;
                if (on) r |= 1 << k;
            }
            return r;
        }
        if (sel == 3) return save_result_;                                   // class_20.method_1070
        if (sel == 4) {
            bool boxes_full = true;
            for (const auto& b : boxes_) if (b[0] == 0) { boxes_full = false; break; }
            const bool bits[7] = {message_[0] != 0, message_[0] != 0 && (message_[3] & 8) != 0, boxes_full, fade_[0] != 0,
                                  shake_[0] != -1, tilt_[3] < tilt_[4], zoom_[3] < zoom_[4]};
            int r = 0;
            for (int k = 0; k < 7; ++k) if (bits[k]) r |= 1 << k;
            return r;
        }
        return 0;
    default: return 0;
    }
}

// method_407 target 6: event / NPC queries. The decompile merges the selector with locals;
// read as (event id, group, selector). Groups 0 (identity, run state) and 1 (cell). MEDIUM.
std::int32_t Field::event_query(int id, int group, int sel) {
    const bool player = id == c(11);
    const int index = event_index(id);
    if (!player && index < 0) { ghost("ask", id); return 0; }
    const Event* e = player ? nullptr : &events_[std::size_t(index)];
    auto frame = [&](int off) -> std::array<int, 7> {                       // method_453
        if (op_[0] == index && index >= 0) {
            const int owner = op_[1], d = depth_[std::size_t(owner)] + off;
            if (off == 0) return {1, owner, 0, 1, 0, op_[0], op_[3]};
            return stacks_[std::size_t(owner)][std::size_t(std::max(d, 0))];
        }
        if (index < 0) return {};
        return stacks_[std::size_t(index)][std::size_t(std::max(depth_[std::size_t(index)] - 1 + off, 0))];
    };
    if (group == 0) {
        switch (sel) {
        case 0: return id;
        case 1: return player ? 0 : e->rec[4];
        case 2: return player ? 0 : e->rec[5];
        case 3: return player ? 0 : frame(0)[6];
        case 4: {
            if (player) return busy(charas_[0]) ? 2 : queued(19, 0) ? 3 : 1;
            if (!appears(*e)) return 0;
            for (std::size_t i = 0; i < events_.size(); ++i)
                for (int d = 0; d < depth_[i]; ++d)
                    if (stacks_[i][std::size_t(d)][0] == 1 && events_[std::size_t(stacks_[i][std::size_t(d)][5])].id() == id) return 4;
            if (op_[2] == id) return 4;
            if (e->rec[7] == 0) if (Chara* ch = find_chara(id)) { if (busy(*ch)) return 2; if (queued(20, ch->w[20])) return 3; }
            return 1;
        }
        case 5: return player ? 0 : events_[std::size_t(frame(-1)[5])].id();
        case 6: return player ? 0 : frame(-1)[6];
        case 7: return player ? 0 : events_[std::size_t(frame(-10)[5])].id();
        case 8: return player ? 0 : frame(-10)[6];
        case 9: if (!player && e->rec[7] != 0) return ((e->rec[6] & 1) ? 64 : 0) | ((e->rec[6] & 2) ? 128 : 0);
                if (Chara* ch = find_chara(id)) return ch->w[18];
                return 0;
        case 10: return player ? 0 : e->kind();
        case 11: return player ? 1 : e->rec[47];
        default: return 0;
        }
    }
    if (group == 1) {
        int x = 0, y = 0, layer = 0, facing = 0;
        if (!player) { x = e->rec[2]; y = e->rec[3]; layer = e->rec[46]; }
        if (player || e->rec[7] == 0) {
            if (Chara* ch = find_chara(id)) { x = ch->w[3]; y = ch->w[4]; layer = ch->w[2]; facing = ch->w[24]; }
        }
        if (sel == 0) return pack(layer, x, y);
        if (sel == 1) return x;
        if (sel == 2) return y;
        if (sel == 3) return layer;
        if (sel == 4) return facing;
        if (sel >= 5 && sel <= 8) {
            const int k = sel - 5;
            const int dx = (~k & 1) * (-1 + (k / 2 << 1)), dy = (k & 1) * (-1 + (k / 2 << 1));
            return pack(layer, wrap_x(layer, x, dx), wrap_y(layer, y, dy));
        }
        if (sel >= 9 && sel <= 12) { const int d = sel - 9; return pack(layer, wrap_x(layer, x, step_x[d]), wrap_y(layer, y, step_y[d])); }
        if (sel >= 13 && sel <= 16) return wrap_x(layer, x, step_x[sel - 13]);
        if (sel >= 17 && sel <= 20) return wrap_y(layer, y, step_y[sel - 17]);
        if (sel == 21) return layer == 0 ? 1 : 0;
        if (sel == 22) return facing ^ 1;
        return 0;
    }
    if (group == 2) return player ? 0 : e->rec[7];
    if (group == 3) {
        const Chara* ch = find_chara(id);
        if (!ch) return 0;
        const auto& pic = pictures_[std::size_t(std::clamp(ch->w[1], 0, 31))];
        return sel == 0 ? ch->w[43] : sel == 1 ? pic[0] : sel == 2 ? pic[1] : sel == 3 ? ch->w[7] : 0;
    }
    if (group == 4) {                                                       // the open directions (method_238)
        Chara* ch = find_chara(id);
        if (!ch) return 0;
        int layer = ch->w[2], x = ch->w[3], y = ch->w[4];
        if (sel == 1 || sel == 2) layer = sel - 1;                          // as if on that layer
        else if (sel >= 3 && sel <= 10) {                                   // from the cell beside it, on layer 0 or 1
            const int d = (sel - 3) % 4;
            layer = (sel - 3) / 4; x += step_x[d]; y += step_y[d];
        }
        const int v = open_dirs(*ch, layer, x, y, 15);
        return v & 15 & ~(v / 16 & 15);
    }
    return 0;
}

bool Field::run_event(int index, bool clear) {                              // method_481
    const Event& self = events_[std::size_t(index)];
    if (!flag(8192) && !(depth_[std::size_t(index)] > 0 && stacks_[std::size_t(index)][0][0] == 1)) {
        bool go = false;
        switch (self.kind()) {
        case 1: go = queued(30, self.id()); break;
        case 2: go = queued(25, self.id()); break;
        case 3: go = queued(26, self.id()); break;
        case 4: case 5: go = appears(self); break;
        case 6: go = queued(27, self.id()); break;
        case 7: go = queued(28, self.id()); break;
        case 8: go = queued(29, self.id()); break;
        default: break;
        }
        if (go && depth_[std::size_t(index)] == 0) push_frame(index, 0, self.kind() == 5 ? 1 : 0, index, 0);
    }
    if (depth_[std::size_t(index)] == 0) return clear;
    std::array<int, 7> f = *pop_frame(index);
    if (!clear && f[4] == 0) return false;
    const auto keep = [&](int st) {                                         // the jar works in the stack's own array: what is left there is read after the event
        auto& slot = stacks_[std::size_t(index)][std::size_t(std::min(depth_[std::size_t(index)], 9))];
        slot = f; slot[0] = 0; slot[3] = st;                                // (its line by event_query, its state by mode_field)
    };
    unsigned budget = 0;
    for (;;) {
        if (leaving() && (mode_request_ & ~0xFFFF) != 0x30000 && (mode_request_ & ~0xFFFF) != 0x50000 && (mode_request_ & ~0xFFFF) != 0x60000) { keep(f[3]); return clear; }
        if (++budget > 20000) fail("event_command_budget");
        switch (f[3]) {
        case 0: f[3] = 1; continue;
        case 1: {
            const Event& run = events_[std::size_t(f[5])];
            if (f[6] >= int(run.cmds.size())) { f[3] = 5; continue; }
            op_.fill(0); op_[0] = -1; op_[1] = -1;
            op_[4] = 3;
            op_[0] = f[5]; op_[1] = f[1]; op_[2] = run.id(); op_[3] = f[6];
            const Bytes& cmd = run.cmds[std::size_t(f[6])];
            if (tracing && trace.size() < 200000) {
                char buf[48]; std::snprintf(buf, sizeof buf, "%d:%d:%02x", run.id(), f[6], cmd.empty() ? 0 : cmd[0]);
                trace.emplace_back(buf);
            }
            ++executed_;
            command(cmd);
            {                                                               // conditions a command may have changed (method_486)
                const int op = cmd.empty() ? 0 : cmd[0];
                const int groups = op == 0x03 || op == 0x6b ? 4 : op == 0x04 ? 3 : op == 0x06 ? 32 : op == 0x08 ? 8 : op == 0x17 || op == 0x18 ? 16 : op == 0x6f || op == 0x71 ? 24 : 0;
                if (condition_groups_ & groups) update_visibility();
            }
            switch (op_[4]) {
            case 0: f[6] = op_[6]; break;
            case 1: f[6] = op_[5]; break;
            case 3: ++f[6]; break;
            case 4: f[6] = int(run.cmds.size()); break;
            default: break;
            }
            if (op_[14] == 1 && (op_[16] == 1 || f[4] == 0)) set_mode_request(op_[15], op_[11] == 1 ? f[1] : 0);
            int next = 1;
            if (op_[7] == 1) {
                push_frame(f[1], f[3], f[4], f[5], f[6]);
                push_frame(f[1], 0, f[4], op_[8], op_[9]);
                next = 4;
            } else if (op_[11] == 1) {
                auto& w = waits_[std::size_t(f[1])];
                w[1] = op_[12]; w[2] = op_[13];
                next = 2;
            } else if (f[6] >= int(run.cmds.size())) next = 5;
            f[3] = next;
            continue;
        }
        case 2:
            f[3] = 3;
            push_frame(f[1], f[3], f[4], f[5], f[6]);
            return clear && f[4] != 0;
        case 3: {
            auto& w = waits_[std::size_t(f[1])];
            bool waiting = true;
            if (w[1] == 0) waiting = false;
            else {
                switch (w[1]) {
                case 1: case 11: if (--w[2] <= 0) queue(w[1] == 1 ? 1 : 12, w[1] == 1 ? w[0] : 0); break;
                case 18: if (!commanded(w[2])) queue(21, w[2]); break;
                case 13: if (!mpal::running(pbank_, w[2])) queue(14, w[2]); break;   // a palette fade's end (method_64)
                case 22: if (!bgm_playing) queue(35, 0); break;              // class_1.method_44
                case 2: {
                    int bits = 0;
                    for (int k = 0; k < 8; ++k) if (input_.held & wait_keys[k]) bits |= 1 << k;
                    queue(2, bits);
                    break;
                }
                default: break;
                }
                bool hit = false;
                for (int t = 0; t < trigger_count_; ++t) {
                    const auto& tr = triggers_[std::size_t(t)];
                    if (tr[0] != wait_trigger[std::clamp(w[1], 0, 23)]) continue;
                    switch (w[1]) {
                    case 1: hit |= tr[1] == w[0]; break;
                    case 2: {
                        const int got = tr[1] & (w[2] & 255);
                        state.set_variable(int(std::uint32_t(w[2]) >> 24), w[2] >> 8 & 65535, got);
                        hit |= got != 0;
                        break;
                    }
                    case 13: case 15: case 17: case 18: hit |= tr[1] == w[2]; break;
                    case 4: case 5: case 6:                                 // method_472: jump to the chosen row
                        hit = true;
                        f[6] = choice_rows_.at(std::size_t(std::clamp(tr[1], 0, 23)))[1];
                        break;
                    default: hit = true;
                    }
                }
                if (hit) { w[1] = 0; w[2] = 0; waiting = false; }
            }
            if (!waiting) { f[3] = 1; continue; }
            push_frame(f[1], f[3], f[4], f[5], f[6]);
            return clear && f[4] != 0;
        }
        case 4: {
            auto* top = pop_frame(index);
            if (!top) return clear;
            f = *top; f[3] = f[3] == 0 ? 1 : f[3];
            if (f[3] == 3) f[3] = 1;
            continue;
        }
        case 5: {
            if (depth_[std::size_t(index)] > 0) { f = *pop_frame(index); f[3] = 1; continue; }
            keep(5);
            return clear;
        }
        default: f[3] = 1; continue;
        }
    }
}

void Field::command(const Bytes& c) {                                       // method_482
    if (c.empty()) fail("field_empty_command");
    const int op = c[0];
    auto wait = [&](int kind, int arg) { op_[11] = 1; op_[12] = kind; op_[13] = arg; op_[14] = 1; op_[15] = 0x20100; op_[16] = 0; };
    switch (op) {
    case 0x00: {
        const int id = s16(c, 1), speed = c.at(3), auto_close = c.at(4), bits = c.at(5), place_byte = c.at(6);
        const int pos = (bits & 8) ? 0 : 1, bank = (bits & 16) ? 0 : 1;
        const int align = (1 << place_byte / 3) | (1 << place_byte % 3 << 4);
        const int flags = ((bits & 1) ? 1 : 0) | ((bits & 2) ? 2 : 0) | ((bits & 32) ? 4 : 0);
        set_message(bank, id, pos, auto_close, speed >> 1, align, flags, speed == 0, (bits & 4) != 0);
        if (bits & 64) { wait(8, 0); op_[16] = 1; }
        break;
    }
    case 0x01: sentence(c); break;
    case 0x03: {
        const int target = c.at(1), mask = c.at(2);
        int v[6];
        std::size_t p = 3;
        for (int k = 0; k < 6; ++k) {
            const int raw = k == 5 ? s32(c, p) : s16(c, p);
            p += k == 5 ? 4 : 2;
            v[k] = indirect((mask >> k) & 1, raw);
        }
        state.set_variable(v[0], v[1], calculate(state.variable(v[0], v[1]), v[2], reference(target, v[3], v[4], v[5])));
        break;
    }
    case 0x04: { int v[3]; masked_s16(c, 1, 3, v); state.control_flag(v[0], v[1], v[2]); break; }
    case 0x07: {
        auto& gil = party.gil[std::size_t(party.item_side)];
        gil = std::clamp<std::int32_t>(wrap32(std::int64_t(gil) + indirect(c.at(1) != 0, s32(c, 2))), 0, 99999999);
        break;
    }
    case 0x10: case 0x11: {                                                 // member HP / MP (method_488 / 489)
        const int fl = c.at(1);
        const int amount = indirect((fl & 8) != 0, s16(c, 3));
        auto apply = [&](Member* m) { if (op == 0x10) member_hp(m, amount, (fl & 2) != 0); else member_mp(m, amount, (fl & 2) != 0); };
        if (!(fl & 1)) apply(party.at(party.slot_of(indirect((fl & 4) != 0, c.at(2)))));
        else for (int k = 0; k < 5; ++k) apply(party.at(k));
        break;
    }
    case 0x12: {                                                            // SetMemberCondition (method_491)
        const int fl = c.at(1), mask = s16(c, 3);
        if (!(fl & 1)) member_condition(party.at(party.slot_of(indirect((fl & 2) != 0, c.at(2)))), mask, (fl & 4) != 0, (fl & 8) != 0);
        else for (int k = 0; k < 5; ++k) member_condition(party.at(k), mask, (fl & 4) != 0, (fl & 8) != 0);
        break;
    }
    case 0x13: {                                                            // FullHeal (method_490, 488, 489)
        const int who = std::int8_t(c.at(1));
        auto heal = [&](Member* m) { member_condition(m, 8445, false, true); member_hp(m, 9999, true); member_mp(m, 999, true); };
        if (who != -1) heal(party.at(party.slot_of(who)));
        else for (int k = 0; k < 5; ++k) heal(party.at(k));
        break;
    }
    case 0x18: {                                                            // AddRemovePartyMember
        const int fl = c.at(1);
        int v[4]; masked_u8(c, 2, 4, v);
        const int member = v[0];
        if (member < -1 || member >= 20) fail("party_member_out_of_range");
        int row = v[2], slot = v[3];                                        // member -1: the slot becomes empty
        if (!(fl & 1)) row = member < 0 ? 0 : party.members[std::size_t(member)].row;
        if (!(fl & 2)) slot = party.slot_of(member) != -1 ? party.slot_of(member) : party.free_slot();
        else if (!(fl & 4) && party.slots[std::size_t(party.side)][std::size_t(std::clamp(slot, 0, 4))] != -1) slot = party.free_slot();
        if (v[1] == 0) set_slot(party.slot_of(member), -1, 0);
        else set_slot(slot, member, row);
        bool clear = true;                                                  // method_292
        for (int k = 0; k < 5; ++k) if (const Member* m = party.at(k)) clear &= !(m->condition & 192);
        if (!clear) for (int k = 0; k < 5; ++k) member_condition(party.at(k), 192, false, true);
        break;
    }
    case 0x1b: { int v[1]; masked_u8(c, 1, 1, v); if (Chara* ch = find_chara(v[0])) camera_ = ch->w[20]; break; }
    case 0x1f: { if (Chara* ch = find_chara(c.at(1))) ch->w[12] = std::min(std::max(int(c.at(2)), this->c(49)), this->c(51) - 1); break; }
    case 0x20: {
        const int keep = c.at(1);
        int v[6]; masked_u8(c, 2, 6, v);
        Chara* ch = find_chara(v[0]);
        if (!ch) { ghost("place", v[0]); break; }
        const int cur[5] = {ch->w[2], ch->w[3], ch->w[4], ch->w[23], ch->w[5] / 16};
        for (int k = 0; k < 5; ++k) if (!(keep & (1 << k))) v[k + 1] = cur[k];
        v[2] = std::min(std::max(v[2], 0), width_ - 1);
        v[3] = std::min(std::max(v[3], 0), height_ - 1);
        place(*ch, v[1], v[2], v[3], v[4], v[5]);
        break;
    }
    case 0x21: if (Chara* ch = find_chara(c.at(1))) { if (c.at(2)) ch->w[18] |= 1024; else ch->w[18] &= ~1024; } break;
    case 0x22: case 0x23: if (Chara* ch = find_chara(c.at(1))) ch->w[op == 0x22 ? 13 : 14] = std::int8_t(c.at(2)); break;
    case 0x24: if (Chara* ch = find_chara(c.at(1))) { if (c.at(2)) ch->w[18] |= 64; else ch->w[18] &= ~64; } break;
    case 0x2a: {
        fade_start(c.at(1), c.at(2), std::int32_t(std::uint32_t(c.at(6)) << 24 | c.at(3) << 16 | c.at(4) << 8 | c.at(5)), c.at(7));
        if (c.at(8)) wait(3, 0);
        break;
    }
    case 0x2b:
        fade_[7] = std::int32_t(0xFF000000u | std::uint32_t(c.at(1)) << 16 | c.at(2) << 8 | c.at(3));
        fade_[8] = std::int8_t(c.at(4)) << 1;
        wait(12, 0);
        break;
    case 0x2c: {                                                            // method_316 (field_screen.shake_start)
        auto& h = shake_;
        h[0] = c.at(1); h[1] = c.at(2); h[5] = c.at(3); h[8] = c.at(4); h[10] = c.at(5); h[9] = c.at(6); h[11] = c.at(7);
        h[12] = c.at(8) ? 1 : 0; h[2] = c.at(9);
        h[4] = h[6] = h[7] = 0; h[13] = 0; h[14] = 0;
        for (int k = 0, p = 11; k < c.at(10); ++k, ++p)
            if (Chara* ch = find_chara(c.at(std::size_t(p)))) h[std::size_t(ch->w[20] / 32 + 13)] |= 1 << (ch->w[20] % 32);
        if (h[12] == 1 && h[5] == 0) h[12] = 0;
        if (h[12] == 1) wait(14, 0);
        break;
    }
    case 0x2e: {                                                            // auto-scroll (field_screen.run_op)
        const int L = c.at(1) & 1;
        scroll_[std::size_t(L + 8)] = std::int8_t(c.at(2)) << 12 | c.at(3) << 4;
        scroll_[std::size_t(L + 10)] = std::int8_t(c.at(4)) << 12 | c.at(5) << 4;
        break;
    }
    case 0x32: wait(1, c.at(1)); break;
    case 0x34: {                                                            // class_1.method_30 (+ method_34)
        const int dir = c.at(1), frames = c.at(3);
        sound_requests.push_back({3, dir, frames});
        if (dir == 0) sound_requests.push_back({4, 0, 0});
        if (c.at(2)) wait(11, frames);
        break;
    }
    case 0x35: case 0x36: case 0x75: {                                      // BGM / sound effect / jingle
        const std::int32_t v = c.at(1) ? reference(3, 0, 2, s16(c, 2)) : s16(c, 2);   // method_406
        if (op == 0x75) sound_requests.push_back({2, v, 0});
        else if (op == 0x36) sound_requests.push_back({1, v, 0});
        else if (v < 50) { sound_requests.push_back({0, v, 0}); f357_ = v; }
        break;
    }
    case 0x37: f357_ = 0; sound_requests.push_back({0, 0, 0}); break;       // stop the BGM
    case 0x38: sound_requests.push_back({1, 0, 0}); break;                  // method_37(0)
    case 0x77: wait(c.at(1) ? 23 : 22, 0); if (c.at(1)) op_[15] = 0x60000; op_[16] = 1; break;   // wait for the BGM / jingle to end
    case 0x3d: {
        const int mask = c.at(1);
        int refs[2][4], bit = 0;
        std::size_t p = 2;
        for (int r = 0; r < 2; ++r) {
            refs[r][0] = c.at(p + 1); p += 2;
            for (int j = 1; j < 4; ++j) {
                const int raw = j == 3 ? s32(c, p) : s16(c, p);
                p += j == 3 ? 4 : 2;
                refs[r][j] = indirect((mask >> bit++) & 1, raw);
            }
        }
        const auto left = reference(refs[0][0], refs[0][1], refs[0][2], refs[0][3]);
        const auto right = reference(refs[1][0], refs[1][1], refs[1][2], refs[1][3]);
        const int cmp = indirect((mask >> bit) & 1, s16(c, p));
        if (!check(left, cmp, right)) { op_[4] = 0; op_[5] = 0; op_[6] = s16(c, p + 2); }
        break;
    }
    case 0x3f: op_[4] = 1; op_[5] = s16(c, 1); break;
    case 0x40: op_[4] = 1; op_[5] = s16(c, 2 + 2 * std::size_t(rng_.rand(c.at(1)))); break;                 // one of several places, by chance
    case 0x41: { int v[5]; masked_s16(c, 1, 5, v); request_map(v[0], v[1], v[2], v[3], v[4]); break; }     // method_188
    case 0x42: view_request_ = view_ == 1 ? 0 : 1; break;
    case 0x43: {
        const int a = std::min(std::max(int(c.at(1)), this->c(153)), this->c(154));
        tilt_[1] = tilt_[0]; tilt_[2] = a; tilt_[4] = c.at(2); tilt_[3] = 0;
        if (c.at(2) == 0) tilt_[0] = a;
        if (c.at(3) && tilt_[3] < tilt_[4]) wait(19, 0);
        break;
    }
    case 0x57: op_[4] = 4; break;
    case 0x5a: {
        const int kind = c.at(1), keepf = c.at(2);
        int v[5]; masked_u8(c, 3, 5, v);
        Chara* ch = find_chara(v[0]);
        if (!ch) { ghost("dress", v[0]); break; }
        int rec = ch->w[43], sheet = pictures_[std::size_t(std::max(ch->w[1], 0))][0], pal = pictures_[std::size_t(std::max(ch->w[1], 0))][1], anim = ch->w[7];
        if (kind == 0) { rec = v[1]; sheet = v[2]; pal = v[3]; anim = v[4]; }
        else if (kind == 3) {
            Chara* o = find_chara(v[1]);
            if (!o) { ghost("dress", v[1]); break; }
            rec = o->w[43]; sheet = pictures_[std::size_t(o->w[1])][0]; pal = pictures_[std::size_t(o->w[1])][1]; anim = o->w[7];
        } else if (kind == 1 || kind == 2) {                                 // a member's own look (by id / by party slot)
            const Member* m = kind == 2 ? party.at(v[1]) : v[1] >= 0 && v[1] < 20 ? &party.members[std::size_t(v[1])] : nullptr;
            if (!m) fail("sprite_change_missing_member");
            rec = m->record; sheet = m->sheet; pal = m->palette;
        } else fail("sprite_change_kind_" + std::to_string(kind));
        const int new_rec = (keepf & 1) ? rec : ch->w[43];
        const int new_sheet = (keepf & 2) ? sheet : pictures_[std::size_t(std::max(ch->w[1], 0))][0];
        const int new_pal = (keepf & 4) ? pal : pictures_[std::size_t(std::max(ch->w[1], 0))][1];
        const int new_anim = (keepf & 8) ? anim : ch->w[7];
        load_picture(*ch, new_sheet, new_pal);
        act(*ch, 144);
        ch->w[43] = new_rec; ch->w[7] = new_anim;
        ch->w[40] = new_anim - std::max(new_anim - 1, 0) % 4;
        ch->w[24] = std::max(new_anim - 1, 0) % 4; ch->w[25] = ch->w[24];
        bind_record(*ch);
        {                                                                   // method_295: a look other than its own is kept
            int own_sheet = 0, own_palette = 0;
            if (ch == &charas_[0]) { if (const Member* m = party.at(party.leader_slot())) { own_sheet = m->sheet; own_palette = m->palette; } }
            else if (const int e = event_index(ch->w[0]); e >= 0) { own_sheet = events_[std::size_t(e)].rec[43]; own_palette = events_[std::size_t(e)].rec[45]; }
            const auto& pic = pictures_[std::size_t(std::max(ch->w[1], 0))];
            if (pic[0] != own_sheet || pic[1] != own_palette) ch->w[18] |= 32768; else ch->w[18] &= ~32768;
        }
        break;
    }
    case 0x5e: { int v[4]; masked_s16(c, 1, 4, v); dungeon_ = {v[0], v[2], v[3], v[1]}; break; }
    case 0x64: {
        static const int bits[10] = {4, 16, 64, 32, 2048, 256, 512, 128, 4096, 8192};
        const int mask = s16(c, 1), values = s16(c, 3);
        for (int k = 0; k < 10; ++k)
            if (mask & (1 << k)) { if (values & bits[k]) flags_ |= bits[k]; else flags_ &= ~bits[k]; }
        break;
    }
    case 0x66: {
        int v[2]; masked_s16(c, 2, 2, v);
        const int callee = event_index(v[0]);
        if (callee < 0) fail("call_target_" + std::to_string(v[0]));
        op_[7] = 1; op_[8] = callee; op_[9] = v[1]; op_[10] = 0;
        break;
    }
    case 0x67: wait(2, s32(c, 1)); break;
    case 0x68: {
        const int flags = c.at(3), n = c.at(4);
        const int id = flags & 4 ? state.variable(2, c.at(1)) : c.at(1);
        Chara* ch = find_chara(id);
        if (!ch) { ghost("move", id); break; }
        ch->cmds.fill(0);
        for (int k = 0; k < n && k < 32; ++k) ch->cmds[std::size_t(k)] = c.at(std::size_t(5 + k));
        ch->w[28] = op_[2]; ch->w[16] = c.at(2); ch->w[34] = std::min(n, 32); ch->w[33] = 0;
        ch->w[18] |= ((flags & 1) ? 4096 : 0) | ((flags & 2) ? 8192 : 0);
        set_mode(*ch, 4);
        break;
    }
    case 0x69: if (commanded(op_[2])) wait(18, op_[2]); break;
    case 0x6b:
        for (int k = 0; k < c.at(2); ++k) state.set_variable(c.at(1), s16(c, std::size_t(3 + 6 * k)), s32(c, std::size_t(5 + 6 * k)));
        break;
    case 0x72: {
        const int z = std::min(std::max(2048 + (int(c.at(1)) << 11) / 128, c16(158)), c16(160));
        zoom_[1] = zoom_[0]; zoom_[2] = z; zoom_[4] = c.at(2); zoom_[3] = 0;
        if (c.at(2) == 0) zoom_[0] = z;
        if (c.at(3) && zoom_[3] < zoom_[4]) wait(21, 0);
        break;
    }
    case 0x50: {                                                            // StartBattle (method_281): modes 262144..
        UiRequest r;
        r.kind = battle;
        for (int k = 0, p = 1; k < 7; ++k, p += 3) r.args[std::size_t(k)] = indirect(c.at(std::size_t(p)) != 0, s16(c, std::size_t(p + 1)));
        next_ui_ = r;
        wait(7, 0);
        op_[16] = 1; op_[15] = 0x40000;
        break;
    }
    case 0x6c: {                                                            // NameInput (method_340 -> class_5.method_127)
        UiRequest r;
        r.kind = name_input; r.member = c.at(5);
        r.title = fetch(0, s16(c, 1)).text; r.initial = fetch(0, s16(c, 3)).text;
        next_ui_ = r;
        wait(20, 0);
        op_[16] = 1; op_[15] = 0x30003;
        break;
    }
    case 0x74: encounter_ = {c.at(1), c.at(2)}; break;                      // method_425
    // Presentation the runtime does not draw: effects, palette changes (counted).
    case 0x6e: fog_colour_ = s32(c, 1); break;
    case 0x27: case 0x28: case 0x29: palette_op(c); break;                  // method_383 / 384
    default: extra_command(c);                                              // mobile_field_modes.cpp
    }
}

// ------------------------------------------------------------------------------- screen
void Field::fade_start(int dir, int type, std::int32_t argb, int frames) {   // method_318
    fade_[0] = fade_[1] = 1; fade_[2] = dir; fade_[3] = type; fade_[4] = argb;
    fade_[6] = frames; fade_[5] = dir == 1 ? frames : 0;
}
void Field::update_shake() {                                               // field_screen.update_shake
    auto& h = shake_;
    if (h[0] == -1) return;
    h[3] = (h[3] + 1) % 2147483647;
    int ax = 0, ay = 0;
    if (h[0] == 0) { if (h[5] == 0) { shake_clear(); return; } ax = h[8] * h[4] / h[5]; ay = h[9] * h[4] / h[5]; }
    else if (h[0] == 1) { ax = h[8]; ay = h[9]; }
    else if (h[0] == 2) { if (h[5] == 0) { shake_clear(); return; } ax = h[8] * (h[5] - h[4]) / h[5]; ay = h[9] * (h[5] - h[4]) / h[5]; }
    if (h[10] == 0 || h[11] == 0) fail("shake_period_zero");               // Java ArithmeticException
    const int px = h[3] % h[10], py = h[3] % h[11];
    auto triangle = [](int a, int ph, int period) {
        const int q = std::max(1, period / 4);
        if (ph <= q) return a * ph / q;
        if (ph <= q << 1) return a - a * (ph - q) / q;
        if (ph <= q * 3) return -a * (ph - (q << 1)) / q;
        return -a + a * (ph - q * 3) / q;
    };
    auto arches = [](int a, int ph, int period) {
        const int half = std::max(1, period / 2);
        return ph <= half ? arch(a, ph, half) : -arch(a, ph - half, half);
    };
    switch (h[1]) {
    case 0: h[6] = triangle(ax, px, h[10]); h[7] = triangle(ay, py, h[11]); break;
    case 1: h[6] = (sine((px << 8) / h[10]) * ax) >> 8; h[7] = (sine((py << 8) / h[11]) * ay) >> 8; break;
    case 2: h[6] = arches(ax, px, h[10]); h[7] = arches(ay, py, h[11]); break;
    case 3: h[6] = rng_.rand((ax << 1) + 1) - ax; h[7] = rng_.rand((ay << 1) + 1) - ay; break;
    default: break;
    }
    h[6] /= 2; h[7] /= 2;
    if (h[5] != 0 && h[4] >= h[5]) {
        if (h[0] == 0) { h[0] = 1; h[5] = 0; } else shake_clear();
        queue(15, 0);
    } else ++h[4];
}
void Field::update_fade() {
    if (fade_[0] != fade_[1]) fade_[0] = fade_[1];
    switch (fade_[0]) {
    case 1: fade_[1] = 2; break;
    case 2:
        if (fade_[2] == 0) { if (++fade_[5] == fade_[6]) { fade_[1] = 3; queue(5, 0); queue(4, 0); } }
        else if (--fade_[5] <= 0) { const int f7 = fade_[7], f8 = fade_[8]; fade_ = {}; fade_[7] = f7; fade_[8] = f8; queue(6, 0); queue(4, 0); }
        break;
    default: break;
    }
    if (fade_[8] > 0 && --fade_[8] == 0) queue(13, 0);
}
void Field::set_message(int bank, int id, int pos, int auto_close, int style, int align, int flags, bool paged, bool cont) {
    const int per = std::max(c(111), 1);
    Text t = fetch(bank, id);
    if (lang::active()) t.text = lang::wrap(t.text, lang::letters);         // three lines a page, as always
    std::vector<std::string> lines;
    std::size_t s = 0;
    for (;;) {
        const auto e = t.text.find('\n', s);
        lines.push_back(t.text.substr(s, e == std::string::npos ? std::string::npos : e - s));
        if (e == std::string::npos) break;
        s = e + 1;
    }
    auto& m = message_;
    const int start = m[5] * per, rest = m[11] - start;
    const auto old = lines_;
    m = {};
    m[3] |= 6;
    speaker_ = bank == 0 ? t.speaker : std::string();
    if (cont) {
        std::vector<std::string> all(static_cast<std::size_t>(per));
        for (int i = 0; i < per; ++i) if (i < rest && std::size_t(start + i) < old.size()) all[std::size_t(i)] = old[std::size_t(start + i)];
        all.insert(all.end(), lines.begin(), lines.end());
        lines = all;
        m[0] = 2; m[6] = per;
    } else {
        m[0] = 1; m[6] = 0; m[7] = 0;
        if (c(109) == 0) { m[0] = 3; m[6] = std::min(per, int(lines.size())); }   // the zeroed [2] vs const[109]
    }
    lines_ = lines;
    m[1] = m[0];
    m[2] = paged ? c(109) : style;
    m[4] = align; m[5] = 0; m[8] = 0; m[9] = auto_close; m[10] = pos; m[11] = int(lines.size()); m[3] = flags;
}
void Field::update_message(const Input& in) {                              // method_312
    auto& m = message_;
    const int per = std::max(c(111), 1);
    const bool key = (in.pressed & keys::text) != 0;
    if (m[1] != m[0]) {
        if (m[0] == 2) {
            ++m[5]; m[6] = 0;
            if (m[2] == c(109)) { m[6] = std::min(per, m[11] - m[5] * per); m[7] = 0; }
        }
        m[0] = m[1]; m[8] = 0;
        if (m[0] == 0) { queue(9, 0); m[3] &= ~8; }
        else if (m[0] == 4) queue(9, 0);
    }
    if (m[0] == 0) return;
    ++m[8];
    if (m[0] == 2) {
        if (m[8] == c(108)) m[1] = m[2] == c(109) ? 3 : 1;
    } else if (m[0] == 1) {
        m[6] = std::min(per, m[11] - m[5] * per);
        const int line = std::max(std::min(m[5] * per + m[6], m[11]) - 1, 0);
        const int len = line < int(lines_.size()) ? java_length(lines_[std::size_t(line)]) : 0;
        switch (m[2]) {
        case 1: m[7] = len; break;
        case 2: m[7] = std::min(m[7] + 2, len); break;
        case 3: ++m[7]; break;
        case 4: if (m[8] > 0 && m[8] % 2 == 0) ++m[7]; break;
        default: break;
        }
        if (key || m[2] == c(109)) m[7] = len;
        if (m[7] >= len) {
            ++m[6];
            if (m[6] == per || m[5] * per + m[6] >= m[11]) m[1] = 3;
            m[7] = 0;
        }
    } else if (m[0] == 3) {
        const bool last = (m[5] + 1) * per >= m[11];
        if ((m[3] & 8) && last) { m[1] = 4; return; }
        bool go = m[8] >= c(107) && (key || !(m[3] & 4));
        if ((m[3] & 1) && !last) go = true;
        if (go) m[1] = last ? (m[9] == 0 ? ((m[3] & 2) ? 0 : 4) : 5) : 2;
    } else if (m[0] == 5) {
        if (--m[9] == 0) m[1] = (m[3] & 2) ? 0 : 4;
    }
}
void Field::sentence(const Bytes& rec) {                                    // method_322 (sentence.setup)
    for (std::size_t k = 0; k < 5; ++k) {
        auto& v = boxes_[k];
        if (v[0] != 0) continue;
        v[4] = rec.at(3); v[5] = rec.at(4); v[7] = rec.at(5); v[8] = rec.at(6); v[9] = rec.at(7); v[10] = rec.at(8);
        v[11] = s16(rec, 9); v[12] = rec.at(11); v[13] = s16(rec, 12);
        const bool flag1 = rec.at(14) != 0;
        v[14] = rec.at(15) << 16 | rec.at(16) << 8 | rec.at(17);
        v[15] = rec.at(18) << 16 | rec.at(19) << 8 | rec.at(20);
        Text t = fetch(0, s16(rec, 1));
        if (lang::active() && v[12] >= 60) t.text = lang::wrap(t.text, v[12] / 6);
        auto& lines = box_lines_[k];
        lines.clear();
        std::size_t s = 0;
        for (;;) {
            const auto e = t.text.find('\n', s);
            lines.push_back(t.text.substr(s, e == std::string::npos ? std::string::npos : e - s));
            if (e == std::string::npos) break;
            s = e + 1;
        }
        v[3] = int(lines.size());
        v[6] = v[7] != 2 ? v[4] : v[4] / std::max(v[3], 1);
        v[16] = int(flag1) | (v[5] == 0 ? 2 : 0) | (v[6] > 0 ? 4 : 0);
        v[0] = v[4] > 0 ? 1 : 2; v[2] = 0; v[1] = v[0];
        boxes_on_ = true;
        if (v[16] & 1) { op_[11] = 1; op_[12] = 9; op_[13] = 0; op_[14] = 1; op_[15] = 0x20100; op_[16] = 0; }
        return;
    }
    boxes_on_ = true;
}
void Field::update_boxes(const Input& in) {
    if (!boxes_on_) return;
    bool idle = true;
    for (auto& v : boxes_) {
        if (v[0] == 0) continue;
        if (v[0] != v[1]) { v[2] = 0; v[0] = v[1]; }
        idle = false;
        ++v[2];
        if (v[0] == 1) { if (v[2] == v[4]) v[1] = 2; }
        else if (v[0] == 2) {
            if (v[16] & 2) { if (in.pressed & keys::text) v[1] = (v[16] & 4) ? 3 : 0; }
            else if (v[2] == v[5]) v[1] = (v[16] & 4) ? 3 : 0;
        } else if (v[0] == 3) { if (v[2] == v[6]) v[1] = 0; }
    }
    if (idle) { for (auto& v : boxes_) v = {}; boxes_on_ = false; queue(10, 0); }
}

// ------------------------------------------------------------------------------- palettes
void Field::load_slot(int slot, std::optional<doja::assets::PalettedImage> img) {
    psrc_[std::size_t(slot)] = std::move(img);
    pimg_[std::size_t(slot)].reset();
    if (!psrc_[std::size_t(slot)]) { mpal::unload(pbank_, slot); return; }
    mpal::load(pbank_, slot, psrc_[std::size_t(slot)]->image.palette, int(psrc_[std::size_t(slot)]->jar_colours));
    pbank_.dirty[std::size_t(slot)] = true;
}
const Image* Field::slot_image(int slot) const {
    if (slot < 0 || slot >= mpal::slots || !psrc_[std::size_t(slot)]) return nullptr;
    auto& bank = const_cast<mpal::Bank&>(pbank_);
    if (!pimg_[std::size_t(slot)] || bank.dirty[std::size_t(slot)]) {
        const auto& pal = bank.pal[std::size_t(slot)];
        pimg_[std::size_t(slot)] = doja::assets::render_paletted(*psrc_[std::size_t(slot)], pal ? &*pal : nullptr);
        bank.dirty[std::size_t(slot)] = false;
    }
    return &*pimg_[std::size_t(slot)];
}
void Field::load_sheets(bool force) {
    for (int k = 0; k < 2; ++k) {
        if (!force && psrc_[std::size_t(59 + k)]) continue;
        load_slot(59 + k, std::nullopt);
        if (sheets_[std::size_t(k)] != -1 && !flag(2048)) load_slot(59 + k, doja::assets::tileset_paletted(chapter_, sheets_[std::size_t(k)], palettes_[std::size_t(k)]));
    }
}
void Field::palette_op(const Bytes& c) {                                    // ops 0x27..0x29
    psel_.charas.clear();
    for (const Chara& ch : charas_) psel_.charas.push_back({ch.w[0], ch.w[1], ch.w[18]});   // field_327 words 0, 1, 18
    psel_.sheets = {sheets_[0], sheets_[1]};
    if (psel_.refs.size() < 50) psel_.refs.assign(50, 0);                   // class_16.field_662: no field effects loaded
    mpal::run_op(pbank_, psel_, std::vector<std::uint8_t>(c.begin(), c.end()), op_);
}
} // namespace trainman::mfield
