// The Mobile battle runtime, layer 1: start, setup, the entrance and the battle screen.
// Reimplemented from the research decompile (class_16 / class_17, method numbers in comments)
// and compared frame by frame with the original jar under FFOracle's JVM oracle
// (docs/trainman/BATTLE.md). Java int semantics as in mobile_battle_math.
#include "trainman/language.hpp"
#include "trainman/mobile_battle.hpp"
#include "trainman/sine.hpp"
#include <algorithm>
#include <functional>
#include <cmath>

namespace trainman::mbattle {
namespace {
std::uint32_t u32(const doja::Bytes& b, int o) {
    if (o < 0 || std::size_t(o) + 4 > b.size()) return 0;
    return std::uint32_t(b[std::size_t(o)]) << 24 | std::uint32_t(b[std::size_t(o) + 1]) << 16 | std::uint32_t(b[std::size_t(o) + 2]) << 8 | b[std::size_t(o) + 3];
}
int u16(const doja::Bytes& b, int o) { return o >= 0 && std::size_t(o) + 2 <= b.size() ? (int(b[std::size_t(o)]) << 8) | b[std::size_t(o) + 1] : 0; }
int s16(const doja::Bytes& b, int o) { const int v = u16(b, o); return v & 0x8000 ? v - 0x10000 : v; }
bool has_entry(const doja::Bytes& pack, int entry) {
    const int p = entry << 2;
    return entry >= 0 && std::size_t(p) + 8 <= pack.size() && std::int64_t(u32(pack, p + 4)) - std::int64_t(u32(pack, p)) > 0;
}
std::uint32_t rgb(int r, int g, int b) { return 0xFF000000u | std::uint32_t(r) << 16 | std::uint32_t(g) << 8 | std::uint32_t(b); }   // method_973
constexpr int kSpeed[6] = {30, 38, 45, 50, 56, 62};    // class_16.field_524 (battle speed setting)
constexpr int kMessage[6] = {8, 12, 16, 20, 24, 28};   // class_16.field_525 (message speed setting)
}  // namespace

Battle::Battle(const doja::assets::Chapter& chapter, const mdata::Tables& tables, mparty::GameState& state,
               doja::MobileRandom& rng, mui::JarImages jar)
    : chapter_(chapter), t_(tables), g_(state), rng_(rng), math_(&tables, &rng), jar_(jar) {
    if (const doja::Bytes* fx = chapter.find("btlefc.dat"))
        fx_ = std::make_unique<mfx::Engine>(*fx, chapter.find("btlanm.dat") ? *chapter.find("btlanm.dat") : doja::Bytes{});
    else fx_ = std::make_unique<mfx::Engine>(doja::Bytes{}, chapter.find("btlanm.dat") ? *chapter.find("btlanm.dat") : doja::Bytes{});
    effect_images_ = std::make_unique<mfx::ChapterImages>(chapter, *fx_);
    fx_->exists = [this](const mfx::ImageRef& r) { return effect_images_->exists(r); };
    try { weapons_ = chapter.section(13); } catch (const std::exception&) { weapons_.clear(); }   // boot §13 (class_20.field_1075)
    fx_->weapon = [this](int item, int anim) -> std::optional<std::pair<int, int>> {
        int img = 0, pal = 0;
        if (item > 0) if (const mdata::Item* it = math_.item(item)) { img = it->f275[11]; pal = it->f275[12]; }
        const int count = weapons_.size() >= 2 ? std::int16_t(weapons_[0] << 8 | weapons_[1]) : 0;
        if (anim < 0 || anim >= count) return std::nullopt;
        const std::size_t p = 2 + (std::size_t(anim) << 4);
        for (std::size_t k = 0; k < 16 && p + k < weapons_.size(); ++k) {
            const int v = weapons_[p + k];
            if (v == 0) break;
            if (v - 1 == img) return std::make_pair(img, pal);
        }
        return std::nullopt;
    };
    try { section15_ = chapter.section(15); } catch (const std::exception&) { section15_.clear(); }
    if (const doja::Bytes* bsc = chapter.find("bsc.dat")) bsc_ = *bsc;      // class_20.field_1072.field_519
    for (int k = 0; k < 13; ++k) { actors[std::size_t(k)].f684 = k; reset_actor(k); }
    for (auto& a : actors) math_.actors.push_back(&a);
    math_.members = g_.members.data(); math_.member_count = g_.members.size();                                         // class_20.field_993 (method_711's equipment flags)
}

void Battle::unported(const char* what) {
    if (std::find(unported_.begin(), unported_.end(), what) == unported_.end()) unported_.emplace_back(what);
}

// ---------------------------------------------------------------------------- start
void Battle::begin(const Start& s) {                                      // class_10.method_281
    f627 = 0;                                                             // method_668 (reward counters)
    f604 = 0; f607 = 0;
    f601 = s.args[1]; f602 = s.args[2]; f603 = s.args[4];
    if ((s.args[6] & 1) == 0) f607 |= 16;                                 // escape not allowed
    if (s.args[6] & 2) f604 |= 2;
    if (f603 == s.args[5]) f604 |= 4;                                     // the field BGM continues
    if (s.fixed_party) { f607 |= 8; f604 |= 8; }
    f600 = s.args[0];
    switch (s.args[3]) { case 1: f607 |= 1; break; case 2: f607 |= 2; break; case 3: f607 |= 4; break; default: break; }
    begin(f600, f601, f602, f603, f604, f607);
}
void Battle::begin(int formation, int bg, int palette, int bgm, int flags604, int flags607) {
    f600 = formation; f601 = bg; f602 = palette; f603 = bgm; f604 = flags604; f607 = flags607;
    f682 = formation;                                                     // method_810
    f542 = 0; f543.fill(-1);                                              // method_654
    f680.reset(); f681 = 0;
    const doja::Bytes* form = chapter_.find("form.bin");
    const int at = form ? u16(*form, formation << 1) : 0;
    if (form && at != 0) {
        int p = at;
        f681 = s16(*form, p); p += 2;
        const int n = (*form).at(std::size_t(p++));
        for (int k = 0; k < n; ++k) {
            const int id = s16(*form, p), x = s16(*form, p + 2), y = s16(*form, p + 4), fl = (*form).at(std::size_t(p + 6));
            p += 7;
            if (f542 < 8) { const int q = f542 << 2; f543[std::size_t(q)] = id; f543[std::size_t(q) + 1] = x; f543[std::size_t(q) + 2] = y; f543[std::size_t(q) + 3] = fl; ++f542; }
        }
        const int fixed = (*form).at(std::size_t(p++));
        if (fixed) {
            std::array<std::array<int, 2>, 5> rows{};
            for (auto& r : rows) r = {-1, 0};
            for (int k = 0; k < fixed; ++k) {
                const int slot = (*form).at(std::size_t(p++));
                if (slot >= 5) throw JavaException("fixed_party_slot_index");   // field_680[slot]
                const int member = (*form).at(std::size_t(p++));
                const int script = s16(*form, p); p += 2;
                rows[std::size_t(slot)] = {member, script};
            }
            f680 = rows;
        }
    }
    // method_551: the battle's queues, stacks, flags and vars
    f541 = 0; f641 = f643 = f644 = 0;
    f642.fill(nullptr); f645.fill(nullptr);
    clear_targets(); f636 = 0; f637.fill(nullptr); f638 = 0; f639.fill(nullptr);
    f670 = -1;
    for (auto& fr : f673) { fr.v.fill(-1); fr.v[6] = 255; }
    f674.fill(false); f675.fill(0); f678.fill(false);
    f647 = -1; f648 = 0; f649.fill(-1);
    f539.fill(0);
    f640 = 0;
    f679 = return_mode;                                                   // class_20.field_900
    finished_ = false; learned_.clear(); result_rows_.clear(); result_paint_ = false; frame_fills_.clear(); list_paints_.clear();
    f535.fill(0); f536.fill(0); f531 = false; f532 = f533 = 0;
    f529 = false; f530 = {};
    f554 = f573 = f578 = f580 = f592 = f594 = f595 = f596 = false;
    f553 = f563 = f564 = f581 = true;
    f597 = 0; f665 = false;
    f565 = 0; f566.fill(-1); f567.fill(false); f568.fill(0); f571.fill(-1); f572.fill(false);
    f558 = nullptr;                                                       // field_559 keeps its last value
    f579 = f614 = f615 = f616 = f617 = f618 = 0;
    if (g_.f977 != 1) for (auto& m : g_.members) m.f237 = -1;
    for (auto& m : g_.members) m.f239.fill(-1);
    if (f681 > 0 && !script_hook(4, f681)) f681 = 0;
    f545 = f546 = 0;
    ready_ = -1;
    stop_ = Stop::none;
    error_.clear();
    unported_.clear();
}

// ---------------------------------------------------------------------------- actors
void Battle::reset_actor(int slot) {                                      // class_17.method_820
    Actor& a = actors[std::size_t(slot)];
    const int keep = a.f684;
    a = Actor{};
    a.f684 = keep;
    a.f745 = -1; a.f746 = {-1, -1};
    a.f718 = 100; a.f738 = 100; a.f739 = 32; a.f740 = 32; a.f741 = 100; a.f742 = 32; a.f743 = 100;
    a.f688 = -1; a.f764.fill(-1); a.f767.fill(-1);
    a.f779 = -1; a.f780 = -1; a.f790 = -1; a.f791 = -1;
    a.f794 = true; a.f799 = -1;
    a.f804 = a.f805 = a.f806 = a.f808 = true;
    ActorGfx& g = gfx[std::size_t(slot)];
    g.obj = nullptr; g.body = {nullptr, nullptr};
    g.second.reset(); g.overlay.reset();
}
int Battle::prio_of(const Actor& a) const { return a.f684 >= 0 && a.f684 < 5 && a.f687 == 0 ? 2 + a.f684 : 1; }   // method_645
void Battle::anim(mfx::Picture& pic, int bank, int entry) {               // method_633
    const doja::Bytes& d = fx_->btlanm;
    const int b = int(u32(d, bank << 2));
    pic.load(d, b + int(u32(d, b + (entry << 2))));
}
bool Battle::load_sheet(int slot, int sheet, int palette) {               // method_646
    const doja::Bytes* chpk = chapter_.find("chpk.dat");
    if (!chpk) return false;
    const int entry = has_entry(*chpk, sheet) ? sheet : 2;
    std::optional<doja::assets::PalettedImage> img;
    try { img = doja::assets::pack_entry_paletted(*chpk, mfx::jar_entry(*chpk, entry), palette); } catch (const std::exception&) {}
    set_slot(slot, std::move(img));
    return slots_[std::size_t(slot)].valid;
}
bool Battle::load_monster_image(int slot, int model, int palette) {       // method_655
    if (model >= 512) { load_sheet(slot, model - 512, palette); return true; }
    if (const doja::Bytes* ene = chapter_.find("ene.dat")) {
        std::optional<doja::assets::PalettedImage> img;
        try { img = doja::assets::pack_entry_paletted(*ene, mfx::jar_entry(*ene, model), palette); } catch (const std::exception&) {}
        set_slot(slot, std::move(img));
    }
    return true;
}
void Battle::member_stats(Actor& a, int member) {                         // method_651
    mparty::MemberStatus& m = g_.members[std::size_t(member)];
    a.f685 = &m;
    a.f692 = m.level + 1;
    a.f693 = m.totals[0]; a.f695 = m.totals[1]; a.f697 = m.totals[2];
    a.f698 = m.totals[4]; a.f699 = m.totals[5]; a.f700 = m.totals[6]; a.f701 = m.totals[7];
    a.f703 = m.totals[8]; a.f704 = m.totals[9]; a.f705 = m.totals[10]; a.f706 = m.totals[11]; a.f707 = m.totals[12];
    a.f708 = m.totals[3];
    for (int k = 0; k < 5; ++k) a.f709[std::size_t(k)] = m.f221[std::size_t(k)];
    for (int k = 0; k < 3; ++k) a.f710[std::size_t(k)] = m.f222[std::size_t(k)];
    a.f711 = m.f223; a.f712 = 0; a.f713 = m.f224; a.f714 = 0; a.f715 = m.f225;
}
void Battle::party_actor(Actor& a, int member) {                          // method_652
    if (member < 0) return;
    mparty::MemberStatus& m = g_.members[std::size_t(member)];
    ActorGfx& g = gfx[std::size_t(a.f684)];
    g.obj = fx_->new_obj();
    g.obj->actor = true;
    a.has_sprite = true;
    a.f683 = true; a.f687 = 0; a.f686 = member;
    a.f814 = 70 + a.f684 * 25;
    mparty::Progression(t_, g_).job_status(m, false);                     // class_20.method_907(member, false)
    member_stats(a, member);
    a.f694 = m.hp; a.f696 = m.mp; a.f721 = m.condition;
    a.f737 = 16; a.f739 = 32; a.f740 = 32; a.f742 = 32;
    a.f716 = m.row;
    low_hp(a);                                                            // method_703
    abilities(a);                                                         // method_653
    party_sprite(a);                                                      // method_647
    tint(a);                                                              // method_659
    if (a.f721 & 1) a.f761[10] = atb_length(a) * 5 / 4;                   // method_732(a, 10)
    anim(g.overlay, 6, 0);                                                // method_633(f819, 6, 0)
    g.overlay.bind(0, 1);
    g.overlay.prio = prio_of(a);
    g.overlay.set_flag(32);
    hands(a);                                                             // method_650
}
void Battle::party_sprite(Actor& a) {                                     // method_647 + method_648
    if (a.f687 != 0) return;
    const mparty::MemberStatus& m = *a.f685;
    a.f800 = true;
    mfx::Picture& pic = gfx[std::size_t(a.f684)].obj->pic;
    const int slot = 5 + a.f684;
    const int current = a.f689 << 24 | a.f691 << 16 | a.f690;
    const int status = a.f721 & 48;
    int animation, sheet, palette = m.gfx_palette;
    if (status & 32) { animation = 3; sheet = 2; }
    else if (status & 16) { animation = 0; sheet = 4; }
    else if (m.custom_gfx) { animation = m.f195; sheet = m.f193; palette = m.f194; }
    else {
        const mdata::Job& job = t_.jobs.at(std::size_t(m.job));
        animation = job.f245.at(std::size_t(m.f173));
        sheet = job.f244.at(std::size_t(m.f173));
        if (sheet <= 0 || (a.f721 & 128)) { animation = m.gfx_base; sheet = m.sheet; palette = m.palette; }
    }
    const int want = animation << 24 | palette << 16 | sheet;
    if (want == current) return;
    if (load_sheet(slot, sheet, palette)) anim(pic, 0, animation);
    pic.bind(0, slot);
    a.f689 = int(std::uint32_t(want) >> 24); a.f690 = want & 65535; a.f691 = (want >> 16) & 255;
    pic.prio = prio_of(a);
    pic.rw = 16; pic.rh = 24;
    if (f607 & 4) pic.set_flag(1);
}
void Battle::monster_picture(Actor& a, int model, int palette, bool second) {   // method_649
    ActorGfx& g = gfx[std::size_t(a.f684)];
    mfx::Picture* pic = second ? g.body[1] : g.body[0];
    int slot = 10 + ((a.f684 - 5) << 1);
    if (is_second(a, pic)) ++slot;                                        // the two take turns: a monster can change more than once
    load_monster_image(slot, model, palette);
    a.f690 = model; a.f691 = palette;
    pic->reset();
    if (a.f800) {
        anim(*pic, 0, a.f689);
        pic->rw = pic->bounds(0); pic->rh = pic->bounds(1);
        anim(g.overlay, 6, 0);
        g.overlay.bind(0, 1);
        g.overlay.prio = prio_of(a);
        g.overlay.set_flag(32);
    } else {
        pic->rect_locked = true;
        const Image* img = slot_image(slot);
        pic->set_rect(0, 0, img ? int(img->width) : 0, img ? int(img->height) : 0);
    }
    if (f607 & 4) pic->set_flag(1);
    pic->bind(0, slot);
    pic->prio = prio_of(a);
    if (second) pic->flags = g.obj->pic.flags;
}
void Battle::monster_actor(int index) {                                   // method_553 case 0, the f543 loop
    const int q = index << 2;
    Actor& a = actors[std::size_t(index + 5)];
    ActorGfx& g = gfx[std::size_t(index + 5)];
    const int id = f543[std::size_t(q)], x = f543[std::size_t(q) + 1], y = f543[std::size_t(q) + 2], flags = f543[std::size_t(q) + 3];
    reset_actor(index + 5);
    a.f683 = true;
    g.obj = fx_->new_obj();
    g.obj->actor = true; g.obj->clone = true;                             // field_53, field_54
    a.has_sprite = true;
    a.f687 = 1; a.f686 = id; a.f688 = id;
    a.f813 = x; a.f814 = y;
    if (id < 0 || std::size_t(id) >= t_.monsters.size() || !t_.monsters[std::size_t(id)]) throw JavaException("monster_record_missing");
    const mdata::Monster& r = *t_.monsters[std::size_t(id)];
    a.f692 = r.f480; a.f694 = r.f482;
    a.f701 = r.f486[0]; a.f702 = r.f486[1]; a.f703 = r.f486[2]; a.f704 = r.f486[3];
    a.f705 = r.f486[4]; a.f706 = r.f486[5]; a.f707 = r.f486[6]; a.f708 = r.f486[9];
    a.f737 = 16; a.f739 = 32; a.f740 = 32; a.f741 = r.f486[7]; a.f742 = 32; a.f743 = r.f486[8];
    a.f697 = a.f698 = a.f692;
    a.f699 = a.f700 = r.f486[11];
    a.f717 = r.f486[12] & 6;
    a.f693 = a.f694; a.f695 = a.f694 / 8; a.f696 = a.f695;
    const int spread = r.f486[10] - r.f486[9];
    if (spread > 0) a.f708 += math_.rand(spread + 1);
    a.f709[0] = 0;
    for (int k = 1; k < 5; ++k) a.f709[std::size_t(k)] = r.f486[std::size_t(14 + k - 1)];
    a.f710[1] = a.f710[0] = r.f486[13]; a.f710[2] = 0;
    a.f711 = r.f487; a.f712 = r.f488; a.f713 = r.f489; a.f714 = r.f490; a.f715 = r.f491;
    if (a.f715 & 1) a.f721 |= 8192;
    if (r.f486[12] & 1) a.f723 |= 8192;
    if (r.f493[2] <= 0 || r.f494[2] <= 0) a.f724 |= 2;
    if (r.f484 <= 0) a.f724 |= 1;
    int model, palette;
    if (flags & 2) { a.f722 |= 65536; model = 66; palette = 0; }
    else { model = r.f495; palette = r.f496; }
    a.f689 = r.f497 - 1;
    if (r.f497 > 0) a.f800 = true;
    g.body = {&g.obj->pic, &g.second};
    monster_picture(a, model, palette, false);
    a.f813 += g.obj->pic.rw / 2;
    a.f814 += g.obj->pic.rh / 2;
    f627 += r.f484;
    if (flags & 1) {                                                      // hidden until it appears
        a.f694 = 0;
        a.f723 |= 67108864;
        if (a.f687 == 1) {                                                // method_672
            a.f721 |= 128;
            if (!a.f800) g.obj->pic.set_flag(32); else g.obj->pic.play(9);
            // method_839 / 837 (picture clocks): no effect on a fresh picture
        }
    } else ++f613;
    hands(a);
    auto_status(a);
}
void Battle::hands(Actor& a) {                                            // method_650
    int kinds = 0;
    if (a.f687 == 0) { a.f746[0] = a.f685->equip[0]; a.f746[1] = a.f685->equip[1]; }
    else {
        const mdata::Monster& r = *t_.monsters.at(std::size_t(a.f686));
        a.f746[0] = r.f498; a.f746[1] = r.f499;
    }
    a.f747 = {0, 0};
    std::array<const mdata::Item*, 2> held{};
    for (int k = 0; k < 2; ++k) {
        const mdata::Item* it = math_.item(a.f746[std::size_t(k)]);
        if (!it) throw JavaException("item_null");                        // class_20.method_935(id).field_258
        if (it->f258 <= 0 || it->f258 >= 16) it = nullptr;
        if (it) kinds |= 1 << it->f258;
        held[std::size_t(k)] = it;
    }
    a.f745 = 0;
    if (kinds) {
        a.f744 = held[0] && held[1];
        for (int k = 0; k < 2; ++k)
            if (held[std::size_t(k)]) { a.f747[std::size_t(k)] = held[std::size_t(k)]->f258; a.f745 |= 1 << k; }
    } else if (a.f687 == 0) { a.f744 = false; a.f745 = 1 << a.f685->hand; }
    else { a.f744 = false; a.f745 = 1; }
}
void Battle::abilities(Actor& a) {                                        // method_653
    if (a.f686 < 0) return;
    const mparty::MemberStatus& m = g_.members[std::size_t(a.f686)];
    a.f764.fill(-1); a.f765.fill(false);
    if ((a.f724 & 1073741824) == 0) {
        int n = 0;
        for (int k = 0; k < 64; ++k) {
            const int id = m.f236[std::size_t(k)];
            if (id != 0 && id < 64) { a.f764[std::size_t(n++)] = id; a.f765[std::size_t(id)] = (m.ability_selection & (1 << k)) == 0; }
        }
    } else unported("mimic");
}
void Battle::auto_status(Actor& a) {                                      // method_819
    for (int k = 0; k < 18; ++k) if (a.f715 & (1 << k)) apply_timed(a, k, 10);
}
void Battle::timed(Actor& a, int k, int time, bool force) {               // method_731
    const int v = f605 * time;
    if (v > a.f761[std::size_t(k)] || force) a.f761[std::size_t(k)] = v;
}
bool Battle::apply_timed(Actor& a, int k, int time) {                     // method_730
    bool changed = false;
    if (a.f714 & (1 << k)) return false;
    switch (k) {
    case 0: if (a.f713 & 8192) return false; a.f721 |= 8192; return true;
    case 1: changed = a.f737 < 24; a.f737 = 24; timed(a, 1, time, changed); return changed;
    case 2: changed = a.f737 > 8; a.f737 = 8; timed(a, 1, time, changed); return changed;
    case 4: if (!(a.f722 & 128)) { a.f722 |= 128; a.f761[6] = f605; changed = true; } a.f761[7] = time; return changed;
    case 5: if (!(a.f722 & 64)) { a.f722 |= 64; a.f761[8] = (f605 << 4) / 6; changed = true; } a.f761[9] = time; return changed;
    case 6: changed = a.f739 < 40; a.f739 = 40; timed(a, 2, time, changed); return changed;
    case 7: changed = a.f739 > 24; a.f739 = 24; timed(a, 2, time, changed); return changed;
    case 8: changed = a.f740 > 24; a.f740 = 24; timed(a, 3, time, changed); return changed;
    case 9: changed = a.f740 < 40; a.f740 = 40; timed(a, 3, time, changed); return changed;
    case 10: changed = a.f742 > 24; a.f742 = 24; timed(a, 4, time, changed); return changed;
    case 11: changed = a.f742 < 40; a.f742 = 40; timed(a, 4, time, changed); return changed;
    case 12: changed = (a.f722 & 4) != 0; a.f722 |= 4; a.f761[11] = std::max(2, time); return changed;
    case 13: changed = (a.f722 & 32) != 0; a.f722 |= 32; timed(a, 12, time, changed); return changed;
    case 14: changed = (a.f722 & 8) != 0; a.f722 |= 8; timed(a, 13, time, changed); return changed;
    case 15: changed = (a.f722 & 16) != 0; a.f722 |= 16; timed(a, 14, time, changed); return changed;
    case 17:
        if (!(a.f722 & 1) || a.f761[16] > std::min(99, time)) {
            a.f722 |= 1; a.f761[15] = (f605 << 4 << 1) / 5; a.f761[16] = std::min(99, time);
        }
        return true;
    case 3:                                                               // stop
        a.f722 |= 2;
        timed(a, 0, time, false);                                         // method_731
        reset_turn(a);                                                    // method_673
        cancel_charge(a);                                                 // method_811 (813 / 814 again: no-ops)
        return true;
    case 16:                                                              // a fresh turn
        reset_turn(a);
        cancel_charge(a);
        end_timer663(a); end_timer664(a); end_timer665(a);
        start_turn(a);                                                    // method_674
        return true;
    default: return false;
    }
}
bool Battle::low_hp(Actor& a) {                                           // method_703
    const int before = a.f722;
    if (a.f694 <= a.f693 / 8) a.f722 |= 536870912; else a.f722 &= ~536870912;
    return before != a.f722;
}
int Battle::atb_length(const Actor& a) const {                            // method_702
    return std::max(1, std::max(1, f631 * f605 / std::max(1, const_cast<Math&>(math_).stat(a, -1, 6))) << 4);
}
void Battle::start_turn(Actor& a) {                                       // method_674
    if ((a.f723 & 16777216) == 0 || (f609 & 512) == 0) {
        if (a.f724 & 4) { if (--a.f761[21] <= 0) end_timer663(a); }
        a.f723 &= -3670017;
        a.f768 = 0;
        a.f769 = std::max(1, atb_length(a) * a.f738 / 100);
        a.f738 = 100;
        if (a.f724 & 8) { if (--a.f761[23] <= 0) end_timer664(a); }
        if (a.f724 & 16) { if (--a.f761[25] <= 0) end_timer665(a); }
        if (a.f721 & 1024) {                                              // confusion wears off
            if (--a.f761[34] <= 0) {
                a.f721 &= -1025;
                if (!a.f793 && (a.f721 & 192) == 0) queue_action(a, 16, true);   // method_734(a, 16, true)
            }
        }
        if (a.f721 & 512) { if (--a.f761[35] <= 0) a.f721 &= -513; }
    }
}
void Battle::drop_action(Actor& a) {                                      // method_738
    action_row(a).fill(0);
    --a.f797;
    if (a.f797 < 0) {
        a.f793 = false;
        if (a.f795) { a.f795 = false; --f541; }
    }
}
std::array<int, 8>& Battle::action_row(Actor& a) {                         // field_796[field_797]
    if (a.f797 < 0 || a.f797 >= 8) throw JavaException("ArrayIndexOutOfBounds: field_796[field_797]");
    return a.f796[std::size_t(a.f797)];
}
void Battle::pose(Actor& a) {                                             // method_742
    ActorGfx& g = gfx[std::size_t(a.f684)];
    mfx::Obj& o = *g.obj;
    mfx::Picture& pic = o.pic;
    int anim_id = a.f812;
    bool shield = false, stand = true;
    if (a.f722 & 131072) { anim_id = 10; if (a.f721 & 48) anim_id = 0; }
    if (a.f801) return;
    if ((a.f723 & 32768) == 0 && (a.f687 != 1 || (a.f721 & 1024) == 0)) o.clear_flag(4096);
    else { o.set_flag(4096); shield = true; }
    o.clear_flag(16);
    if ((a.f721 & 7872) || (a.f722 & 2)) shield = true;
    if (!a.f793) {
        a.f803 = false;
        if (a.f721 & 128) { anim_id = 9; stand = false; }
        else if ((a.f721 & 22863) || (a.f722 & 536870913)) { anim_id = 3; stand = true; }
        else if ((a.f722 & 328204288) || (a.f724 & 256)) { anim_id = 1; stand = false; }
        if (a.f687 == 0 && (a.f722 & 2) == 0 && (a.f722 & 131072) == 0 && (f608 & 1) && !shield) {
            a.f803 = true; o.set_flag(16); anim_id = 13; stand = false;
        }
    }
    if (a.f722 & 2) {
        // method_743 (the actor's own looping effect) has nothing to release at layer 1
        if (anim_id == 9 || anim_id == 3) pic.play(anim_id);
        pic.set_flag(16);
        stand = false;
    } else { pic.play(anim_id); pic.clear_flag(16); }
    if (a.f724 & 16777216) { g.overlay.set_flag(32); a.f794 = false; return; }   // method_660
    if (a.f793 || !a.f683) return;
    if (!a.f802) tint(a);                                                 // method_659: the status colours
    if (a.f687 == 1 && (a.f722 & 4) && a.f761[11] > 0) {              // method_838
        pic.flags |= 4096; pic.special = 2 + std::min(a.f761[11], 2) - 1; pic.special_t = 0;
    }
    if (a.f687 == 0 || a.f800) {
        int overlay = -1;
        if ((a.f721 & 128) == 0 && (a.f722 & 1) == 0) {
            if (a.f721 & 4096) overlay = 4; else if (a.f721 & 2048) overlay = 2; else if (a.f721 & 512) overlay = 10;
            else if (a.f721 & 8) overlay = 1; else if (a.f721 & 16384) overlay = 6; else if (a.f721 & 4) overlay = 0;
            else if (a.f721 & 2) overlay = 9; else if (a.f721 & 1) overlay = 8; else if (a.f722 & 536870912) overlay = 7;
            else if (a.f721 & 256) overlay = 5; else if (a.f721 & 1024) overlay = 3;
        }
        if ((a.f722 & 4) && a.f761[11] > 0) { pic.flags &= ~4096; pic.special = 2 + std::min(a.f761[11], 2) - 1; pic.special_t = 0; }
        else { pic.special = 0; pic.special_t = 0; }                      // method_839
        if (overlay >= 0 && !a.f803) {
            g.overlay.play(overlay); g.overlay.clear_flag(32);
            if (a.f687 == 1) g.overlay.set_flag(2);
        } else g.overlay.set_flag(32);
        a.f794 = true;
    }
    (void)stand;   // the actor's standing effect (field_753, method_636) is a layer-2 effect
}
bool Battle::walk_to(Actor& a, int x, int y, int frames, int then) {      // method_744
    mfx::Obj& o = *gfx[std::size_t(a.f684)].obj;
    const int dx = o.px - x;
    if ((dx == 0 && o.py - y == 0) || (a.f722 & 1024)) return false;
    if (frames == -1) frames = std::abs(dx) / 10;
    if (frames > 0) {
        o.move(x, y, frames, then);
        if (a.f687 == 0 || a.f800) {
            const bool left = (o.flags & 4096) == 0 ? dx < 0 : dx >= 0;
            if (left) o.set_flag(16); else o.clear_flag(16);
        }
        o.pic.play(13);
    } else {
        o.place(x, y);
        if (then >= 0) o.pic.play(then);
    }
    return true;
}
void Battle::enter(Actor& a, int frames) {                                // method_745(a, frames, true)
    mfx::Obj& o = *gfx[std::size_t(a.f684)].obj;
    if (a.f687 == 0 && (a.f721 & 1024)) { a.f723 |= 32768; o.anchor(180, a.f814); }
    else { if (a.f687 == 0) a.f723 &= -32769; o.anchor(a.f813, a.f814); }
    walk_to(a, o.ax, o.ay, frames, 0);
}

// ---------------------------------------------------------------------------- method_553
void Battle::update(std::uint32_t pressed, std::uint32_t held) {
    read_keys(pressed, held);
    if (!error_.empty() || finished_) return;
    frame_fills_.clear();
    labels.clear();
    volume_key_ = false;
    try {
        if (f545 != 4) ++f598;
        labels.set(0, 0);
        if (f545 != f546) { f545 = f546; f547 = 0; f548 = 0; }
        if (f545 == 0) setup();
        else if (f545 == 1) frame();
        else if (f545 == 2) { if (!waits()) result_window(); }
        else if (f545 == 3) end_battle();
        else if (f545 == 4) { labels.set(0, 1); volume_key_ = true; if (k886_ & 4194305) { sound_requests.push_back({1, 10}); f546 = 1; f545 = 1; } }   // the pause (key 0 / soft 2 resume)
        mpal::step_fades(palettes);                                       // class_2.method_53 (the main loop)
        (void)pressed;
    } catch (const std::exception& e) {
        error_ = e.what();
    }
}

void Battle::setup() {                                                    // method_553 case 0
    f598 = 0; f599 = 0;
    for (int k = 0; k < 13; ++k) reset_actor(k);
    const doja::Bytes* bem_file = chapter_.find("bem.dat");                // field_527 = method_934("bem.dat")
    if (!bem_file) { error_ = "bem.dat missing"; return; }
    bem_.clear();                                                         // class_20.method_934: s16 count, u8-length strings
    {
        const doja::Bytes& b = *bem_file;
        std::size_t p = 2;
        const int n = b.size() >= 2 ? s16(b, 0) : 0;
        for (int k = 0; k < n; ++k) {
            if (p >= b.size()) throw JavaException("bem_truncated");
            const std::size_t len = b[p];
            const std::size_t z = std::min(p + 1 + len, b.size());
            bem_.push_back(z == p + 1 + len ? doja::assets::cp932_to_utf8(b.data() + p + 1, len) : std::string());   // new String() fails: ""
            bem_.back() = lang::tr(lang::battle, bem_.back());
            if (lang::active() && bem_.back().find('\n') != std::string::npos) bem_.back() = lang::wrap(bem_.back(), 34);   // the window at the bottom
            p += 1 + len;
        }
    }
    f608 = f609 = f628 = f629 = f630 = f610 = f611 = 0;
    f605 = kSpeed[std::clamp(g_.battle_speed, 0, 5)];
    f606 = kMessage[std::clamp(g_.message_speed, 0, 5)];
    math_.speed = f605;
    f612 = 0;
    if (!f680) {
        for (int k = 0; k < 5; ++k) {
            const int member = g_.member_at(k);
            if (member != -1) { party_actor(actors[std::size_t(k)], member); ++f612; }
        }
    } else {
        auto rows = *f680;
        for (int r = 0; r < 5; ++r) {
            if (rows[std::size_t(r)][0] == -1) continue;
            for (int k = 0; k < 5; ++k) {
                if (g_.member_at(k) != -1 && g_.member_at(k) == rows[std::size_t(r)][0]) {
                    party_actor(actors[std::size_t(k)], g_.member_at(k));
                    actors[std::size_t(k)].f688 = rows[std::size_t(r)][1];
                    rows[std::size_t(r)][0] = -1;
                    f607 |= 8; ++f612;
                    break;
                }
            }
        }
        for (int r = 0; r < 5; ++r) {
            const int member = rows[std::size_t(r)][0];
            if (member == -1) continue;
            Actor* a = &actors[std::size_t(r)];
            if (a->f683) a = free_place();
            if (!a) continue;
            join(a->f684, member);
            party_actor(*a, member);
            a->f688 = rows[std::size_t(r)][1];
            f607 |= 8; ++f612;
        }
    }
    f613 = 0;
    for (int k = 0; k < f542; ++k) monster_actor(k);
    bool boss = false;
    int n = 0, level_e = 0;
    for (int k = 5; k < 13; ++k) if (actors[std::size_t(k)].f683) { if (actors[std::size_t(k)].f717) boss = true; ++n; level_e += actors[std::size_t(k)].f692; }
    if (n > 0) level_e /= n;
    level_e = std::max(level_e, 1);
    n = 0;
    int level_p = 0;
    for (int k = 0; k < 5; ++k) if (actors[std::size_t(k)].f683) { ++n; level_p += actors[std::size_t(k)].f692; }
    if (n > 0) level_p /= n;
    level_p = std::max(level_p, 1);
    if (!boss && (f607 & 15) == 0) {                                      // the pre-emptive / back-attack rolls
        const int bar = std::max(225, 239 + (level_p - level_e) / 4);
        const int roll = math_.rand(256);
        if (roll >= bar) {
            if (math_.rand(256) >= 191) {
                f607 |= 4;
                for (int k = 0; k < 5; ++k)
                    if (actors[std::size_t(k)].f683 && actors[std::size_t(k)].f685->mods[9] > 0 && math_.rand(100) < actors[std::size_t(k)].f685->mods[9]) { f607 &= -5; break; }
            } else {
                f607 |= 2;
                for (int k = 0; k < 5; ++k)
                    if (actors[std::size_t(k)].f683 && actors[std::size_t(k)].f685->mods[8] > 0 && math_.rand(100) < actors[std::size_t(k)].f685->mods[8]) { f607 &= -3; break; }
            }
        } else if (roll >= 224) f607 |= 1;
    }
    fx_->party_left = (f607 & 4) != 0;                                    // method_624 reads field_607 bit 2 for new objects
    const int ratio = std::min(std::max(64, (level_e << 8) / level_p), 512);
    f630 = f605 * ratio / 256;
    if (f607 & 6) f628 = f613;
    // method_608: the background picture (bganm.dat entry, bg.dat images in slots 3..)
    bg_.reset();
    load_background(f601, f602);
    buffer_dirty_ = true;                                                 // method_609 / 701 / 699 into buffer 0
    if (f681 > 0 && script_hook(0, f681))                                // the formation script's init hook, once per actor
        for (Actor& a : actors) if (a.f683 && script_start(0, &a, 0, f681)) script_run();
    const bool back = (f607 & 4) != 0;
    for (int k = 0; k < 5; ++k) {
        Actor& a = actors[std::size_t(k)];
        if (!a.f683) continue;
        mfx::Obj& o = *gfx[std::size_t(k)].obj;
        if (f607 & 4) a.f716 = (a.f716 + 1) & 1;
        drop_action(a);
        a.f812 = 0;
        pose(a);
        gfx[std::size_t(k)].overlay.set_flag(32); a.f794 = false;       // method_660
        if (a.f687 != 1) a.f813 = a.f716 == 0 ? 200 : 220;                // method_656
        o.anchor(a.f813, a.f814);
        if ((a.f721 & 192) || (f607 & 128)) o.place(a.f813, a.f814);
        else if (f607 & 7) { o.place(a.f813, a.f814); if (f607 & 6) o.set_flag(16); }
        else { o.place(a.f813 + 64, a.f814); enter(a, 7); }
        if (back) { o.pic.set_flag(1); gfx[std::size_t(k)].overlay.set_flag(1); }
    }
    for (int k = 5; k < 13; ++k) {
        Actor& a = actors[std::size_t(k)];
        if (!a.f683) continue;
        mfx::Obj& o = *gfx[std::size_t(k)].obj;
        drop_action(a);
        o.anchor(a.f813, a.f814);
        o.place(a.f813, a.f814);
        if (!((a.f721 & 192) || (a.f722 & 65536) || a.f800) && (f607 & 7) && (f607 & 1)) o.set_flag(16);
        if (back) o.pic.set_flag(1);
    }
    for (auto& a : actors) if (a.f683) { auto_status(a); tint(a); }       // method_819, method_659
    f611 = 5; f610 |= 2;                                                  // method_644(5)
    f610 |= 4;
    overlap();                                                            // method_698
    n = 0;
    int speed = 0;
    for (int k = 0; k < 5; ++k) if (actors[std::size_t(k)].f683) { ++n; speed += actors[std::size_t(k)].f708; }
    if (n > 0) speed /= n;
    f631 = std::max(1, speed);
    for (auto& a : actors) {
        if (!a.f683) continue;
        start_turn(a);                                                    // method_674
        if ((a.f721 & 192) == 0) {
            if (f607 & 1) { if (a.f687 == 0) a.f768 = a.f769; else a.f769 <<= 1; }
            else if (f607 & 2) { if (a.f687 == 1) a.f768 = a.f769; }
            else a.f768 = math_.rand(8) * a.f769 / 24;
        }
    }
    sound_requests.push_back({0, f603});                                         // class_1.method_39
    f546 = 1;
    set_phase((f607 & 7) ? 0 : 1);
}

bool Battle::waits() {                                                    // method_642
    bool waiting = false;
    if ((f610 & 1) && f531) {                                             // method_643's key wait
        if (f533 <= 0 && (k888_ & std::uint32_t(f532))) { sound_requests.push_back({1, 1}); f531 = false; f610 &= ~1; }
        else { --f533; waiting = true; }
    }
    if (f610 & 2) { if (f611 > 0) { --f611; waiting = true; } else f610 &= ~2; }
    if (f610 & 4) { if (fx_->any_moving()) waiting = true; else f610 &= ~4; }
    if (f610 & 8) { if (fx_->running()) waiting = true; else f610 &= ~8; }   // method_630
    if (f610 & 16) { if (fx_->flash[0] & 17) waiting = true; else f610 &= ~16; }   // field_534
    if (f610 & 32) { if (f536[0] & 17) waiting = true; else f610 &= ~32; }   // field_536
    if (f610 & 256) { if (f578) waiting = true; else f610 &= ~256; }      // the top message
    if (f610 & 512) { if (f580 && !f581) waiting = true; else f610 &= ~512; }   // the bottom message
    if (f610 & 1024) { if (f529) waiting = true; else f610 &= ~1024; }    // field_529 (background fade)
    return waiting;
}
void Battle::escape_keys(bool& skip) {                                    // case 1's held-key block
    skip = false;
    if (f549 != 2) return;
    if ((k885_ & 520) && !f580) {                                         // class_20.method_1057(520): escape
        if ((f608 & 1) == 0) {
            f629 = 0;
            f608 |= 1;
            for (int k = 0; k < 5; ++k) {
                Actor& a = actors[std::size_t(k)];
                if (a.f683 && !a.f793 && (a.f721 & 192) == 0) pose(a);
            }
            return;
        }
        bool busy;
        if (!f592 && !f594) {
            busy = f681 <= 0 ? f647 >= 0 : f647 > 0;
            if (!busy)
                for (int k = 0; k < 13; ++k)
                    if (f649[std::size_t(k)] >= 0 && actors[std::size_t(f649[std::size_t(k)])].f793) { busy = true; break; }
        } else busy = true;
        if (busy) return;
        auto cannot = [&] {
            if (!f578 && (f608 & 2) == 0) { f608 |= 2; top_message(sys(255), -1); }
        };
        if (!party_can_act()) { cannot(); return; }
        if (f628 <= 0 && (f609 & 4) == 0) {
            if ((g_.f974 == 0 && f573) || (f554 && g_.f974 == 0 && (f608 & 65536))) return;
            if (!party_can_act()) { cannot(); return; }
            if (++f629 >= f630) set_phase(5);
        }
    } else if (f608 & 1) {
        if (f608 & 2) f578 = false;
        f608 &= -4;
        for (int k = 0; k < 5; ++k) {
            Actor& a = actors[std::size_t(k)];
            if (a.f683 && !a.f793 && (a.f721 & 192) == 0) pose(a);
        }
        skip = true;
    }
}
void Battle::frame() {                                                    // method_553 case 1
    bool skip = false;
    escape_keys(skip);
    if (!skip && stop_ == Stop::none && !waits()) {
        bool rest = true;
        if (f592 && show_damage()) rest = false;
        if (rest && !(f595 && apply_damage())) {
            // The scheduler: the newest work runs — queued actions, else the top script frame —
            // and only with no work the phase.
            int top = -1;
            bool work = false;
            for (int k = 0; k < 13; ++k) {
                const int s = f649[std::size_t(k)];
                if (s < 0) continue;
                Actor& a = actors[std::size_t(s)];
                const int pri = action_row(a)[1];
                if (top < pri) { top = pri; work = true; }
            }
            for (int k = 0; k <= f670; ++k) if (top < f673[std::size_t(k)].v[2]) { top = f673[std::size_t(k)].v[2]; work = true; }
            if (top < f647) f647 = top;
            if (work) {
                bool acted = false;
                if (f648 > 0)
                    for (int k = 0; k < 13; ++k) {
                        const int s = f649[std::size_t(k)];
                        if (s < 0) continue;
                        Actor& a = actors[std::size_t(s)];
                        if (action_row(a)[1] < f647) continue;
                        if (!a.f683) end_action(a);
                        else if (f541 <= 0 || a.f795) {
                            acted = true;
                            act(a);
                            if (stop_ != Stop::none) break;
                        }
                    }
                if (!acted && !script_run() && ((f609 &= -65537) & 131072)) { f609 &= -131073; end_check(); }
            } else {
                if (f608 & 16384) f608 = (f608 & -16385) | 32768;
                switch (f549) {
                case 0:
                    if (f607 & 1) top_message(sys(265), 24);
                    else if (f607 & 2) top_message(sys(266), 24);
                    else if (f607 & 4) top_message(sys(267), 24);
                    f610 |= 256;
                    set_phase(1);
                    break;
                case 1:
                    for (auto& a : actors) if (a.f683) pose(a);
                    set_phase(2);
                    break;
                case 2: atb(); break;
                case 3: victory(); break;
                case 4: defeat(); break;
                case 5: escape(); break;
                case 6: fade_out(); break;
                case 7: warp_out(); break;
                default: break;
                }
            }
        }
    }
    if (f580) bottom_step();                                              // method_597
    else if (f553 && f549 == 2 && stop_ == Stop::none) {
        if (f554) command_menu();                                         // method_582
        else {
            Actor* q = command_pop();
            if (q && can_act(*q) && (q->f723 & 524288)) open_command(*q);   // method_571
        }
    }
    if (f578) top_tick();                                                 // method_594
    // method_562: floating members and the overlays' clocks
    for (int k = 0; k < 13; ++k) {
        Actor& a = actors[std::size_t(k)];
        if (!a.f683) continue;
        mfx::Picture& pic = gfx[std::size_t(k)].obj->pic;
        pic.oy = 0;
        if (a.f687 == 0 && (a.f721 & (8192 | 192)) == 8192 && (a.f722 & 1024) == 0 && a.f794) {   // floating: up and down
            const int wave = sine(((f598 + a.f684 * 3) % 20 << 8) / 20), high = std::min(6, pic.rh / 8);
            a.f815 = ((wave + 256) << 3) / 1024;
            pic.oy = (wave * high >> 8) - high - 3;
        }
        if ((a.f721 & 192) == 0 && (a.f722 & 1024) == 0 && (pic.flags & 32) == 0 && a.f794) {
            mfx::Picture& ov = gfx[std::size_t(k)].overlay;
            ov.x = pic.x; ov.y = pic.y; ov.ox = pic.ox; ov.oy = pic.oy;
            ov.tick();
            if (gfx[std::size_t(k)].obj->flags & 4096) ov.flags |= 2; else ov.flags &= ~2;
        }
    }
    for (mfx::Effect* e : f530) {                                         // an effect of the background runs here, and once more with all others: twice as fast
        if (!e || !fx_->live(e)) continue;
        e->update();                                                      // method_543
        for (mfx::Obj* o : e->objs) if (o) o->update();                   // method_84
    }
    fx_->step();                                                          // method_631 / 626 / 632 and field_534
    for (const auto& snd : fx_->sounds) sound_requests.push_back({7, snd.second});   // class_12's sound events: class_1.method_38
    fx_->sounds.clear();
    shake_step(f538);                                                     // method_607 (538, then 537)
    shake_step(f537);
    background_step();                                                    // field_529: method_609
    mfx::fade_tick(f535);                                                 // method_598(field_535), (field_536)
    mfx::fade_tick(f536);
    mpal::step_fx(palettes);                                              // class_2.method_75
    if (k886_ & 1) { sound_requests.push_back({1, 10}); f546 = 4; f545 = 4; }   // key 0: the pause
}

// ---------------------------------------------------------------------------- drawing
void Battle::set_slot(int slot, std::optional<doja::assets::PalettedImage> img) {   // class_2.method_45
    Slot& s = slots_[std::size_t(slot)];
    s.src = std::move(img);
    s.valid = s.src.has_value();
    if (!s.valid) { mpal::unload(palettes, slot); return; }
    s.img = doja::assets::render_paletted(*s.src);
    mpal::load(palettes, slot, s.src->image.palette, int(s.src->jar_colours));
    palettes.dirty[std::size_t(slot)] = false;
}
const Image* Battle::slot_image(int slot) const {
    if (slot == 0) return jar_.icon_all;
    if (slot == 1) return jar_.btl_system;
    if (slot >= 0 && slot < int(slots_.size())) {
        Slot& s = slots_[std::size_t(slot)];
        if (!s.valid) return nullptr;
        auto& bank = const_cast<mpal::Bank&>(palettes);
        if (bank.dirty[std::size_t(slot)]) {                              // a palette effect changed the DoJa palette
            s.img = doja::assets::render_paletted(*s.src, bank.pal[std::size_t(slot)] ? &*bank.pal[std::size_t(slot)] : nullptr);
            bank.dirty[std::size_t(slot)] = false;
        }
        return &s.img;
    }
    if (effect_images_ && fx_ && fx_->slots.count(slot)) return (*effect_images_)(slot);
    return nullptr;
}
void Battle::overlap() {                                                  // method_698
    for (int k = 5; k < 13; ++k) {
        Actor& a = actors[std::size_t(k)];
        if (!a.f683 || (a.f721 & 192)) continue;
        const mfx::Picture& p = gfx[std::size_t(k)].obj->pic;
        const int x2 = a.f813 + p.rw / 2, top = a.f814 - p.rh / 2, bottom = top + p.rh - 1;
        a.f716 = 0;
        for (int j = 5; j < 13; ++j) {
            const Actor& b = actors[std::size_t(j)];
            if (j == k || !b.f683 || (b.f721 & 192)) continue;
            const mfx::Picture& q = gfx[std::size_t(j)].obj->pic;
            const int bx = b.f813 + q.rw / 2, bt = b.f814 - q.rh / 2, bb = bt + q.rh - 1;
            if (x2 < bx && bottom > bt && top < bb) { a.f716 = 1; break; }
        }
    }
}
void Battle::enemy_window(mui::Painter& p) {                              // method_701
    overlap();
    for (auto& g : f660) g = {-1, 0};
    int hidden = 0, groups = 0;
    for (int k = 5; k < 13; ++k) {
        const Actor& a = actors[std::size_t(k)];
        if (!a.f683 || (a.f721 & 192)) continue;
        if (a.f722 & 65536) { ++hidden; continue; }
        for (auto& g : f660) {
            if (g[0] == a.f686) { ++g[1]; break; }
            if (g[0] == -1) { g[0] = a.f686; ++g[1]; ++groups; break; }
        }
    }
    if (hidden > 0) {
        if (groups >= 5) throw JavaException("enemy_groups_index");      // field_660[5]: the jar throws
        f660[std::size_t(groups)] = {223, hidden};
    }
    p.window(0, 184, 117, 136);
    p.colour(0xFFFFFFFFu);
    int row = 0;
    for (const auto& g : f660) {
        if (g[0] == -1) continue;
        const int y = 194 + row * 25 + 1;
        const auto& rec = g[0] >= 0 && std::size_t(g[0]) < t_.monsters.size() ? t_.monsters[std::size_t(g[0])] : std::nullopt;
        if (rec) p.text(rec->name, 6, y, 9);
        if (g[1] > 1) p.number(g[1], 112, y);
        ++row;
    }
}
void Battle::party_window(mui::Painter& p) {                              // method_699
    p.window(117, 184, 123, 136);
    p.record(413);
    p.record(414);
    for (int k = 0; k < 5; ++k) {
        const int y = 194 + k * 25 + 1;
        p.colour(0xFF808080u);
        p.line(119, y - 2, 236, y - 2);
        const Actor& a = actors[std::size_t(k)];
        if (!a.f683) continue;
        p.colour(0xFFFFFFFFu);
        p.text(g_.members[std::size_t(a.f686)].name, 122, y, 9);
        p.system(187, y + 12 + 1, 0, 64, 48, 7);
    }
}
bool Battle::load_background(int bg, int palette) {                       // method_608
    const doja::Bytes* bganm = chapter_.find("bganm.dat");
    const doja::Bytes* bgd = chapter_.find("bg.dat");
    if (!bganm) return false;
    if (bg < 0 || bg >= int(u32(*bganm, 0) / 4) - 1) return false;
    if (!bgd || !has_entry(*bganm, bg)) return false;                     // an empty entry stops the phone's program
    bg_.reset();
    bg_.load(*bganm, int(u32(*bganm, bg << 2)));
    for (int k = 0; k < bg_.n_images && k < 2; ++k) {
        bg_.bind(k, -1);
        const int id = bg_.ids[std::size_t(k)];
        if (id >= 0 && has_entry(*bgd, id)) {
            std::optional<doja::assets::PalettedImage> img;
            try { img = doja::assets::pack_entry_paletted(*bgd, id, palette); } catch (const std::exception&) {}
            set_slot(k + 3, std::move(img));
            bg_.bind(k, k + 3);
        }
    }
    f539[14] = f539[15] = f539[16] = 0;
    return true;
}
void Battle::draw_background(Image& target) {                             // method_609
    mfx::Canvas cv{target};
    cv.fill(0, 0, 240, 184, 0, 0, 0, 255);
    Image area(240, 184, 0xFF000000u);
    mfx::Canvas clip{area};
    if (!bg_.slots.empty()) mfx::draw_picture(clip, bg_, [&](int s) { return slot_image(s); });
    for (unsigned y = 0; y < 184; ++y)
        std::copy_n(area.pixels.begin() + std::ptrdiff_t(y * 240), 240, target.pixels.begin() + std::ptrdiff_t(y * target.width));
}
void Battle::draw_setup_buffer(const field::PanelFont& font) {
    buffer0_ = Image(256, 336, 0xFF000000u);                              // filled black at case 0
    draw_background(buffer0_);
    mui::Painter p(buffer0_, font, jar_, &section15_);
    enemy_window(p);
    party_window(p);
    buffer_dirty_ = false;
}
void Battle::draw(Image& screen, const field::PanelFont& font) {           // method_554 / 555 (state 1)
    if (screen.width != 240 || screen.height != 320) screen = Image(240, 320, 0xFF000000u);
    if (buffer_dirty_ && f546 != 0) draw_setup_buffer(font);
    if (f545 == 0 || f545 == 3) return;                                   // method_554 cases 0 and 3 draw nothing
    if (result_paint_) {                                                  // method_556 case 0, into buffer 1
        mui::Painter b(buffer1_, font, jar_, &section15_);
        b.fill(0, 0, 240, 320, 0xFF000000u);
        b.window(0, 0, 240, 24); b.window(0, 24, 240, 80);
        b.text(sys(264), 120, 6, 10, 0xFFFFFFFFu);
        for (const ResultRow& r : result_rows_) {
            const mdata::Item& it = t_.items.at(std::size_t(r.item));
            const int kind = it.f258 == 24 ? 26 : it.f258 == 25 ? 0 : it.f258;   // class_20.field_873
            b.colour(0xFFFFFFFFu);
            if (kind > 0 && kind < 27) b.icon(r.x, r.y + 2, 8 * (kind - 1), r.below_99 ? 8 : 16, 8, 8);
            b.text(it.name, r.x + 8, r.y, 9, 0xFFFFFFFFu);
            b.number(r.count, r.x + 116, r.y);
        }
        result_paint_ = false;
        top_dirty_ = true;
    }
    if (!buffer1_ready_) {                                                // case 0's four windows in buffer 1 (method_989)
        mui::Painter b(buffer1_, font, jar_, &section15_);
        b.window(0, 0, 92, 136); b.window(92, 0, 72, 50); b.window(0, 136, 240, 24); b.window(0, 296, 240, 36);
        buffer1_ready_ = true;
        top_dirty_ = true;
    }
    for (const ListPaint& lp : list_paints_) {                            // buffer 1, in the order the update painted it
        mui::Painter b(buffer1_, font, jar_, &section15_);
        switch (lp.op) {
        case 1: b.fill(0, 160, 240, 136, 0xFF000000u); break;            // method_577
        case 2: b.window(0, 160, 240, 96); b.window(0, 256, 240, 40); break;   // method_578
        case 3:                                                           // method_579
            b.window(0, 160, 240, 26); b.window(0, 186, 240, 70); b.window(0, 256, 240, 40);
            if (!lp.name.empty()) b.text(lp.name, 8, 167, 9, 0xFFFFFFFFu);
            break;
        case 4:                                                           // method_580: the party target window
            b.fill(0, 160, 240, 136, 0xFF000000u);
            b.window(0, 160, 160, 136); b.window(160, 160, 80, 136);
            b.record(433, 0, 160); b.record(434, 0, 160);
            for (int k = 0; k < 5; ++k) {
                const int y = 170 + k * 25 + 1;
                b.colour(0xFF808080u);
                b.line(2, y - 2, 156, y - 2); b.line(162, y - 2, 236, y - 2);
                const Actor& m = actors[std::size_t(k)];
                if (m.f683 && m.f685) b.text(m.f685->name, 6, y, 9, 0xFFFFFFFFu);
            }
            break;
        case 5: b.window(0, 160, 240, 136); bottom_pen_ = 16; break;      // method_595
        case 6:                                                           // method_597: one character
            b.text(lp.name, bottom_pen_, lp.y, 9, lp.colour);
            bottom_pen_ += b.width(lp.name);
            break;
        case 7: bottom_pen_ = 16; break;
        case 8: b.window(0, 160, 240, 136); break;
        default: break;
        }
        top_dirty_ = true;
    }
    list_paints_.clear();
    {                                                                     // buffer 0's battle area at field_537's shake offset
        const int ox = (f537[0] & 1) ? f537[1] : 0, oy = (f537[0] & 1) ? f537[2] : 0;
        for (int y = 0; y < 184; ++y) {
            const int sy = y - oy;
            for (int x = 0; x < 240; ++x) {
                const int sx = x - ox;
                // Uncovered by the shake: the display keeps the previous frame's pixels (no clear).
                if (sx >= 0 && sx < 240 && sy >= 0 && sy < 184) screen.pixels[std::size_t(y) * 240 + std::size_t(x)] = buffer0_.pixels[std::size_t(sy) * 256 + std::size_t(sx)];
            }
        }
    }
    // class_0's queue: replayed priority by priority, in the order queued.
    std::vector<std::pair<int, std::function<void()>>> q;
    auto add = [&](int prio, std::function<void()> fn) { q.emplace_back(prio, std::move(fn)); };
    mfx::Canvas cv{screen};
    for (const Fill& f : frame_fills_) add(f.prio, [&cv, f] { cv.fill(f.x, f.y, f.w, f.h, 0, 0, 0, 255); });   // queued by update()
    auto fade = [&](const std::array<int, 11>& arr, int h, int prio) {   // method_599
        if (const auto c = mfx::fade_fill(arr)) { const auto v = *c; add(prio, [&cv, v, h] { cv.fill(0, 0, 240, h, v[0], v[1], v[2], v[3]); }); }
    };
    mui::Painter p(screen, font, jar_, &section15_);
    const auto images = [&](int s) { return slot_image(s); };
    auto copy1 = [&](int sx, int sy, int dx, int dy, int w, int h) {      // method_16(1, ...): a region of buffer 1
        for (int y = 0; y < h; ++y)
            std::copy_n(buffer1_.pixels.begin() + std::ptrdiff_t((sy + y) * 240 + sx), w, screen.pixels.begin() + std::ptrdiff_t((dy + y) * 240 + dx));
    };
    for (const mfx::Effect* e : f530) {                                   // method_555: drawn at once behind everything, and again from the queue
        if (!e || !fx_->live(e)) continue;
        for (const mfx::Obj* o : e->objs) if (o) mfx::draw_picture(cv, o->pic, images);
    }
    if (const auto f = fx_->flash_fill()) {                               // method_599(field_534, 184, 0)
        const auto c = *f;
        add(0, [&cv, c] { cv.fill(0, 0, 240, 184, c[0], c[1], c[2], c[3]); });
    }
    std::vector<const mfx::Picture*> overlays;
    for (int k = 0; k < 13; ++k) {
        const Actor& a = actors[std::size_t(k)];
        if (!a.f683 || (a.f721 & 192) || (a.f722 & 1024)) continue;
        if (gfx[std::size_t(k)].obj->pic.flags & 32) continue;
        if ((gfx[std::size_t(k)].overlay.flags & 32) == 0 && overlays.size() < 16) overlays.push_back(&gfx[std::size_t(k)].overlay);
        const mfx::Picture& pic = gfx[std::size_t(k)].obj->pic;
        const int left = ((pic.flags & 1) ? 240 - pic.x : pic.x) - pic.rw / 2;
        if ((a.f722 & 1) && !a.f793) {                                    // the count of a death sentence
            const int x = left + (a.f687 == 1 ? pic.rw / 2 - 8 : 0), y = pic.y + pic.oy - pic.rh / 2 - (a.f687 == 1 ? 8 : 0);
            const int tens = a.f761[16] / 10 % 10, ones = a.f761[16] % 10;
            if (tens > 0) add(7, [&p, x, y, tens] { p.system(x, y, tens << 3, 16, 8, 8); });
            add(7, [&p, x, y, ones] { p.system(x + 8, y, ones << 3, 16, 8, 8); });
        }
        if (a.f687 == 0 && (a.f721 & 8192)) {                             // the shadow of a floating member
            const int y = pic.y + pic.rh / 2 - 3;
            add(0, [&p, left, y] { p.system(left, y, 16, 51, 16, 2); });
        }
    }
    for (const mfx::Picture* pic : fx_->draw_list()) add(pic->prio, [&cv, pic, &images] { mfx::draw_picture(cv, *pic, images); });   // method_627
    for (const mfx::Picture* ov : overlays) add(ov->prio, [&cv, ov, &images] { mfx::draw_picture(cv, *ov, images); });
    fade(f535, 184, 11);
    if (f580) {
        add(9, [&] { copy1(0, 160, 0, 184, 240, 136); });                 // method_16(1, 0, 184, 0, 160, 240, 136, 9)
        if (!f581 && (f590 || (f582_set && f583 >= int(f582.size())))) {
            const int y = 311 + f587 / 4 % 2;
            add(9, [&p, y] { p.colour(0xFFFFFFFFu); p.icon(226, y, 26, 49, 12, 7); });   // class_0.method_19(0 (icon_all), 226, y, 26, 49, 12, 7, 9)
        }
    } else {
        if (f608 & (8192 | 32768)) {                                      // method_699 / 701 into buffer 0
            mui::Painter b0(buffer0_, font, jar_, &section15_);
            if (f608 & 8192) { party_window(b0); f608 &= -8193; }
            if (f608 & 32768) { enemy_window(b0); f608 &= -32769; }
        }
        // The timed states' icons under a member's name (layout records first .. first + 17); each
        // blinks once less than a second is left (method_700). class_0.method_25 at (0, dy).
        const auto state_icons = [&](const Actor& a, int first, int dy) {
            const auto shown = [&](int left) { return left >= f605 || f598 % 2 != 0; };
            const auto icon = [&](int k) { add(9, [&p, k, first, dy] { p.record(first + k, 0, dy); }); };
            const auto& t = a.f761;
            if (a.f739 != 32 && shown(t[2])) icon(a.f739 < 32 ? 1 : 0);
            if (a.f740 != 32 && shown(t[3])) icon(a.f740 > 32 ? 3 : 2);
            if (a.f742 != 32 && shown(t[4])) icon(a.f742 > 32 ? 5 : 4);
            if (a.f722 & 2) { if (shown(t[0])) icon(8); }
            else if (a.f737 != 16 && shown(t[1])) icon(a.f737 < 16 ? 7 : 6);
            if ((a.f722 & 32) && shown(t[12])) icon(9);
            if ((a.f722 & 128) && shown(t[7] / 4 * f605)) icon(10);
            if (t[28] > 0)
                for (int k = 0; k < 8; ++k)
                    if (t[29] & 1 << k) { icon(14 + t[28] - 1); if (k < 3) icon(11 + k); else icon((first == 415 ? 522 : 527) - first + k - 3); break; }
        };
        if ((f608 & 65536) == 0) {
            add(9, [&] {
                for (unsigned y = 184; y < 320; ++y)                      // method_16(0, 0, 184, 0, 184, 240, 136, 9)
                    std::copy_n(buffer0_.pixels.begin() + std::ptrdiff_t(y * 256), 240, screen.pixels.begin() + std::ptrdiff_t(y * 240));
            });
            for (int k = 0; k < 5; ++k) {
                const Actor& a = actors[std::size_t(k)];
                if (!a.f683) continue;
                const int y = 194 + k * 25 + 1;
                std::uint32_t colour = 0xFFFFFFFFu;
                if (a.f721 & 128) colour = 0xFFFF0000u;
                else if (a.f722 & 536870912) colour = rgb(242, 101, 34);
                const std::string hp = std::to_string(a.f694), mp = std::to_string(a.f696);
                add(9, [&p, hp, y, colour] { p.text(hp, 212, y, 12, colour); });
                add(9, [&p, mp, y, colour] { p.text(mp, 236, y, 12, colour); });
                state_icons(a, 415, k * 25);
                int w = (a.f723 & 3145728) == 0 ? std::min(42, a.f769 > 0 ? a.f768 * 42 / a.f769 : 0) : 42;
                if (w > 0) {
                    std::uint32_t c0, c1;
                    if (a.f768 >= a.f769 && (a.f723 & 3670016)) { c0 = rgb(40, 48, 144); c1 = rgb(248, 224, 0); }
                    else if (a.f737 > 16) { c0 = rgb(180, 24, 24); c1 = rgb(248, 48, 48); }
                    else if (a.f737 < 16) { c0 = rgb(16, 160, 160); c1 = rgb(40, 248, 248); }
                    else { c0 = rgb(208, 208, 208); c1 = rgb(248, 248, 240); }
                    add(9, [&p, w, y, c0] { p.fill(190, y + 15, w, 3, c0); });
                    add(9, [&p, w, y, c1] { p.fill(190, y + 16, w, 1, c1); });
                    if (a.f723 & 3145728) {                               // the command's own wait
                        const int w2 = a.f771 <= 0 ? 42 : std::min(42, a.f770 * 42 / a.f771);
                        if (w2 > 0) {
                            add(9, [&p, w2, y] { p.fill(190, y + 15, w2, 3, rgb(0, 248, 120)); });
                            add(9, [&p, w2, y] { p.fill(190, y + 16, w2, 1, rgb(248, 248, 248)); });
                        }
                    }
                }
            }
            if (f554 && f558 && f558->f685) {                             // the chooser's name, highlighted
                const int y = 194 + 25 * f558->f684 + 1;
                const std::string name = f558->f685->name;
                add(9, [&p, name, y] { p.text(name, 122, y, 0, 0xFF000000u); });
                add(9, [&p, name, y] { p.text(name, 121, y - 1, 0, rgb(248, 248, 0)); });
            }
        }
        if (f553 && f554 && f549 == 2) {
            bool party_window = false;
            if (f608 & 65536) add(9, [&] { copy1(0, 160, 0, 184, 240, 136); });   // buffer 1's list area over the HUD
            if ((f608 & 65536) && (f608 & 524288)) {
                party_window = true;
                for (int k = 0; k < 5; ++k) {
                    const Actor& a = actors[std::size_t(k)];
                    if (!a.f683) continue;
                    const int y = 194 + k * 25 + 1;
                    std::uint32_t colour = 0xFFFFFFFFu;
                    if (a.f721 & 128) colour = 0xFFFF0000u;
                    else if (a.f722 & 536870912) colour = rgb(242, 101, 34);
                    const std::string hp = std::to_string(a.f694), mhp = std::to_string(a.f693), mp = std::to_string(a.f696);
                    add(9, [&p, hp, y, colour] { p.text(hp, 94, y, 12, colour); });
                    add(9, [&p, y] { p.text("/", 94, y, 0, 0xFFFFFFFFu); });
                    add(9, [&p, mhp, y] { p.text(mhp, 124, y, 12, 0xFFFFFFFFu); });
                    add(9, [&p, mp, y] { p.text(mp, 152, y, 12, 0xFFFFFFFFu); });
                    state_icons(a, 435, k * 25);
                    static const int names[9][3] = {{0, 128, 287}, {1, 1, 295}, {0, 4096, 292}, {0, 2048, 291}, {0, 512, 289},
                                                    {0, 16384, 294}, {0, 1024, 290}, {0, 256, 288}, {1, 64, 338}};
                    for (const auto& n : names)
                        if ((n[0] ? a.f722 : a.f721) & n[1]) {
                            if (jar_.sysmes && std::size_t(n[2]) < jar_.sysmes->size()) { const std::string name = (*jar_.sysmes)[std::size_t(n[2])]; add(9, [&p, name, y] { p.text(name, 168, y, 0, 0xFFFFFFFFu); }); }
                            break;
                        }
                    int x = 168;
                    static const int state_marks[7][2] = {{64, 5}, {2, 7}, {1, 0}, {4, 1}, {8, 2}, {16, 3}, {32, 4}};
                    for (const auto& s : state_marks)                     // field_522: the lasting states' small icons
                        if (a.f721 & s[0]) { const int col = s[1] << 3; add(9, [&p, x, y, col] { p.icon(x, y + 13, col, 0, 8, 8); }); x += 8; }
                }
            }
            if (!party_window && (f557 == 1 || f557 == 2)) {
                add(9, [&p] { p.window(30, 184, 92, 136); });
                const int blink = f598 / 4 % 2;
                for (int i = 0; i < 7 && i + f568[1] < f565; ++i) {
                    const int c = f566[std::size_t(f568[1] + i)];
                    if (c < 0 || std::size_t(c) >= t_.commands.size()) continue;
                    const std::string name = t_.commands[std::size_t(c)].name;
                    const std::uint32_t colour = f567[std::size_t(c)] ? 0xFFFFFFFFu : 0xFF808080u;
                    const int y = 194 + i * 17;
                    add(9, [&p, name, y, colour] { p.text(name, 40, y, 0, colour); });
                }
                if (f557 == 1) {
                    if (!f573) {
                        const int row = f568[0] - f568[1];
                        add(10, [&p, row] { p.icon(24, 195 + row * 17, 8, 40, 16, 16); });   // method_963
                        add(9, [&p, blink] { p.icon(118, 308, 158 + blink * 12, 0, 6, 8); });
                    }
                    const bool up = f568[1] > 0, down = f568[1] + 7 < f565;        // method_576
                    const int ab = f598 / 6 % 2;
                    if (up) add(10, [&p, ab] { p.icon(76 - 4, 184, 64 + (ab << 4), 0, 8, 6); });
                    if (down) add(10, [&p, ab] { p.icon(76 - 4, 184 + 136 - 6, 72 + (ab << 4), 0, 8, 6); });
                } else {
                    add(9, [&] { copy1(92, 0, 92, 184, 72, 50); });
                    for (int i = 0; i < 2; ++i) {
                        const int c = row_commands[std::size_t(i)];
                        if (std::size_t(c) >= t_.commands.size()) continue;
                        const std::string name = t_.commands[std::size_t(c)].name;
                        const std::uint32_t colour = f567[std::size_t(c)] ? 0xFFFFFFFFu : 0xFF808080u;
                        add(9, [&p, name, i, colour] { p.text(name, 104, 194 + i * 17, 0, colour); });
                    }
                    if (!f573) {
                        const int row = f568[2];
                        add(10, [&p, row] { p.icon(86, 194 + row * 17, 8, 40, 16, 16); });
                        add(9, [&p, blink] { p.icon(90, 222, 152 + blink * 12, 0, 6, 8); });
                    }
                }
            } else if (!party_window && f557 >= 3 && f557 <= 6 && f558) {
                draw_list(add, p);                                        // the list screens (states 3..6)
            }
            if (f573 && f577 <= 0 && (f574 & 32) == 0) {                  // method_591: the target cursor
                auto cursor = [&](int k, int alpha) {                     // method_590
                    if (alpha == 0) return;
                    const Actor& t = actors[std::size_t(k)];
                    if (!targetable(&t)) return;
                    const mfx::Obj& o = *gfx[std::size_t(k)].obj;
                    int x, y;
                    if (t.f687 == 1 && (t.f722 & 1024)) { x = o.ax; y = o.ay; }
                    else { x = std::max(6, o.pic.x - o.pic.rw / 2) + (f598 + t.f684) / 4 % 2; y = o.pic.y; }
                    if (t.f687 == 1) x += 4;
                    if (o.pic.flags & 1) add(10, [&p, x, y, alpha] { p.icon(240 - x - 2, y - 4, 8, 40, 16, 16, 1, alpha); });
                    else add(10, [&p, x, y, alpha] { p.icon(x - 16 + 2, y - 4, 8, 40, 16, 16, 0, alpha); });
                };
                switch (f575) {
                case 0: case 4: if (f576) cursor(f576->f684, 255); break;
                case 1: for (int k = 0; k < 5; ++k) cursor(k, 255 * ((f598 + k) % 3) / 2); break;
                case 5: for (int k = 5; k < 13; ++k) cursor(k, 255 * ((f598 + k) % 3) / 2); break;
                case 8: for (int k = 0; k < 13; ++k) cursor(k, 255 * ((f598 + k) % 3) / 2); break;
                case 9: if (f558) cursor(f558->f684, 255); break;
                case 11: {
                    int k = 0, end = 5;
                    if (f558 && f558->f687 == 1) { k = 8; end = 13; }
                    for (; k < end; ++k) if (f558 != &actors[std::size_t(k)]) cursor(k, 255 * ((f598 + k) % 3) / 2);
                    break;
                }
                default: break;
                }
            }
        }
        if (f554 && f558) {                                               // the chooser's marker above its head
            const mfx::Picture& pic = gfx[std::size_t(f558->f684)].obj->pic;
            if ((pic.flags & 32) == 0) {
                int x = pic.x + pic.ox;
                if (pic.flags & 1) x = 240 - x;
                const int mx = x - 9, my = pic.y + pic.oy - 21, frame = f555 / 3 % 3;
                add(9, [&p, mx, my, frame] { p.system(mx, my, frame << 4, 56, 16, 8); });
            }
        }
    }
    if (f578) {                                                           // method_592's window in buffer 1, at (0, 0)
        if (top_dirty_) {
            mui::Painter b(buffer1_, font, jar_, &section15_);
            b.window(0, 136, 240, 24);
            if (top_icon_ > 0) {                                          // method_593: icon + text, centred together
                const int w = b.width(top_text_) + 8, x = (240 - w) / 2;
                b.colour(0xFFFFFFFFu);
                if (jar_.icon_all) {
                    mui::Painter i(buffer1_, font, jar_, &section15_);
                    i.icon(x, 144, 8 * (top_icon_ - 1), 8, 8, 8);
                }
                b.text(top_text_, x + 8, 142, 9, 0xFFFFFFFFu);
            } else b.text(top_text_, 120, 142, 10, 0xFFFFFFFFu);
            top_dirty_ = false;
        }
        add(9, [&] { copy1(0, 136, 0, 0, 240, 24); });
    }
    fade(f536, 320, 11);
    if (f545 == 2) {                                                      // method_554 case 2: the treasure window
        add(11, [&] { copy1(0, 0, 0, 0, 240, 24); });
        add(11, [&] { copy1(0, 24, 0, 48, 240, 80); });
        if (f548 > 0) { const int a = f548; add(11, [&cv, a] { cv.fill(0, 0, 240, 320, 0, 0, 0, a); }); }
    } else if (f545 == 4) {                                               // case 4: the pause
        add(11, [&cv] { cv.fill(0, 0, 240, 320, 0, 0, 0, 160); });
        add(11, [&p] { p.window(97, 106, 46, 28); });                     // class_0.method_23
        const std::string text = sys(19);
        add(11, [&p, text] { p.text(text, 120, 114, 10, 0xFFFFFFFFu); });
    }
    std::stable_sort(q.begin(), q.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
    for (auto& op : q) op.second();
}
}  // namespace trainman::mbattle
