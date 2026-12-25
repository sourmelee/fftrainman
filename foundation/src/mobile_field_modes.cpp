// The Mobile field's frame loop: class_10.method_180's mode machine, the screens it opens
// (class_5, shops, saves, battles, the chapter end), choices, item selection, the field
// effects (ops 0x25 / 0x26 over class_16's engine) and the party / inventory commands.
// Names in comments are the decompile's; evidence: docs/trainman/MOBILE_FIELD_RUNTIME.md.
#include "trainman/mobile_field.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>

namespace trainman::mfield {
namespace {
int s16(const Bytes& b, std::size_t p) {
    if (p + 2 > b.size()) throw std::runtime_error("field_command_truncated");
    return std::int16_t(b[p] << 8 | b[p + 1]);
}
std::int32_t s32(const Bytes& b, std::size_t p) {
    if (p + 4 > b.size()) throw std::runtime_error("field_command_truncated");
    return std::int32_t(std::uint32_t(b[p]) << 24 | std::uint32_t(b[p + 1]) << 16 | std::uint32_t(b[p + 2]) << 8 | b[p + 3]);
}
const int step_x[8] = {0, 0, -1, 1, -1, -1, 1, 1}, step_y[8] = {-1, 1, 0, 0, -1, 1, -1, 1};   // field_324
const int transition_flags[4] = {8, 15, 15, 15};                            // field_430
int toward(int x0, int y0, int x1, int y1) {                                // method_255
    const int dx = x1 - x0, dy = y1 - y0;
    if (dx == 0) return dy < 0 ? 0 : 1;
    if (dy == 0) return dx < 0 ? 2 : 3;
    if (std::abs(dx) > std::abs(dy)) return dx < 0 ? 2 : 3;
    return dy < 0 ? 0 : 1;
}
}  // namespace

// ------------------------------------------------------------------------------- the frame
bool Field::update(const Input& in) {
    if (!error_.empty()) return false;
    try {
        if (ui_ || (!loaded() && !pending_)) return true;                   // class_5 / class_16 run instead
        input_ = in;
        ++updates_;
        bool group = false;
        if (mode_request_ != mode_) {                                       // method_194: enter the requested mode
            group = (mode_request_ & ~0xFFFF) != (mode_ & ~0xFFFF);
            previous_mode_ = mode_; mode_ = mode_request_; mode_owner_ = owner_request_;
            if (group && (mode_ & ~0xFFFF) == 0x30000) state.set_variable(0, c(40), mode_ & 0xFFFF);
        }
        soft_keys();                                                        // the label pass opens the frame (method_180, label1176)
        switch (mode_ & ~0xFFFF) {
        case 0x10000: {                                                     // 65536..65539: load a map
            if (!pending_) fail("map_load_without_target");
            const Transition t = *pending_;
            pending_.reset();
            if (const int other = state.other_chapter; other >= 0 && t.mode == 0) {   // a way of the open world
                state.other_chapter = -1;
                if (other != int(chapter_.chapter_id())) {
                    UiRequest r; r.kind = other_chapter; r.args[0] = other; r.resume = t; ui_ = r;
                    if (!at_hand || !at_hand(other, t.map)) { r.args[1] = 1; ui_ = r; }
                    break;
                }
            }
            auto clear_flags = [&](int bank) { for (auto& w : state.flags[std::size_t(bank)]) w = 0; };          // method_387
            auto clear_vars = [&](int bank) { for (auto& v : state.variables[std::size_t(bank)]) v = 0; };       // method_389
            switch (t.mode) {
            case 0: clear_flags(2); clear_vars(3); clear_vars(2); break;
            case 1: case 2: clear_flags(0); clear_vars(0); clear_vars(2); break;
            case 3: clear_vars(2); break;
            default: break;
            }
            load_map(t, group);
            frame_ = 0;                                                     // field_319 = 0
            if (t.mode == 2) queue(31, 0);
            state.set_variable(0, c(39), t.mode);                           // method_395(0, const[39], mode)
            sound_requests.push_back({5, 0, 0});                            // class_1.method_29 (after method_317)
            set_mode_request(0x20000, 0);
            break;
        }
        case 0x20000: mode_field(in); break;
        case 0x30000:                                                       // class_5 and the save screens
            if (mode_ == 200704) {
                state.control_flag(0, c(36), 1);
                queue(32, 0);
                refresh_leader();                                           // method_293
                set_mode_request(0x20000, 0);
            } else {
                static const int screens[7] = {menu, party_swap, shop, name_input, help, save, chapter_save};
                const int k = mode_ & 0xFFFF;
                if (k > 6) fail("menu_mode_" + std::to_string(mode_));
                ui_ = next_ui_ ? *next_ui_ : UiRequest{};
                next_ui_.reset();
                ui_->kind = screens[k];
                set_mode_request(200704, 0);
            }
            break;
        case 0x40000: mode_battle(); break;
        case 0x50000: mode_gate(); break;
        case 0x60000:                                                       // the field stands still while something ends
            if (mode_ == 393216 || mode_ == 393217) set_mode_request(393472, 0);
            else if (mode_ == 393472) {
                bool busy_still = false;
                if (previous_mode_ == 393216) busy_still = bgm_playing;     // class_1.method_44
                else if (previous_mode_ == 393217) { update_message(in); busy_still = message_[0] != 0 && message_[0] != 4; }
                if (!busy_still) set_mode_request(397312, 0);
            } else { queue(34, 0); set_mode_request(0x20000, 0); }
            break;
        case 0x100000:                                                      // method_198: the chapter's end (class_20 state field_311)
            if (mode_ == 1052672) { UiRequest r; r.kind = chapter_end; r.args[0] = previous_mode_ & 0xFFFF; r.args[1] = gate_[2]; ui_ = r; }
            else set_mode_request(1052672, 0);
            break;
        default: fail("field_mode_" + std::to_string(mode_));
        }
        if (view_request_ != view_) {                                       // method_504
            view_ = view_request_;
            if (view_ == 1) {                                               // 3D: textures instead of the palette slots
                load_slot(59, std::nullopt); load_slot(60, std::nullopt);
                for (int k = 0; k < 32; ++k) load_slot(27 + k, std::nullopt);
            } else {                                                        // back to 2D: fresh slots, fresh palettes
                load_sheets(true);
                for (int k = 0; k < 32; ++k)
                    if (pictures_[std::size_t(k)][0] != -1) {
                        std::optional<doja::assets::PalettedImage> img;
                        try { img = doja::assets::pack_entry_paletted(chapter_.require("chpk.dat"), mfx::jar_entry(chapter_.require("chpk.dat"), pictures_[std::size_t(k)][0]), pictures_[std::size_t(k)][1]); } catch (const std::exception&) {}
                        load_slot(27 + k, std::move(img));
                    }
            }
        }
        mpal::step_fades(pbank_);                                        // class_2.method_53 (the main loop, after the mode)
    } catch (const std::exception& e) {
        error_ = e.what();
        return false;
    }
    return true;
}

void Field::soft_keys() {                                                   // the label pass: method_1060(left, right)
    softkeys_ = {0, 0};
    volume_key_ = (mode_ & ~0xFFFF) == 0x60000;                             // class_20.method_863: soft key 1 is the volume key
    if ((mode_ & ~0xFFFF) != 0x20000 || frame_ <= 0) return;
    if (mode_ == 0x20000) {
        if (menu_enabled() && charas_[0].w[29] != 4 && !blocking_event()) softkeys_[1] = 4;
        if (!flag(2048) && filter_event(29) && charas_[0].w[30] == 1) softkeys_[0] = 17;   // method_422
    } else if (mode_ == 131329) softkeys_[1] = (choice_[1] & 1) ? 1 : 0;
    else if (mode_ == 131330) softkeys_[1] = 1;
    volume_key_ = softkeys_[0] == 0;
}

bool Field::floor_damage() const {                                          // method_419
    const Chara& p = charas_[0];
    if ((p.w[18] & 64) != 64 || !(attribute(p.w[2], p.w[3], p.w[4]) & 16)) return false;
    for (int k = 0; k < 5; ++k) { const int m = party.member_at(k); if (m >= 0 && !(party.members[std::size_t(m)].condition & 8384)) return true; }
    return false;
}
bool Field::poison_step() {                                                 // method_417 / method_418
    if (!filter_event(33)) return false;
    const int steps = state.variable(0, c(47)), every = c(132);
    if (steps < every || every == 0 || steps % every != 0) return false;
    for (int k = 0; k < 5; ++k) { const Member* m = party.at(k); if (m && !(m->condition & 192) && (m->condition & 1)) return true; }
    return false;
}

void Field::mode_field(const Input& in) {                                   // modes 131072..131330
    const Chara& pl = charas_[0];
    const bool confirm = (in.pressed & keys::confirm) != 0;
    if (mode_ == 0x20000 && pl.w[30] == 1 && !blocking_event()) stood_ = {pl.w[2], pl.w[3], pl.w[4], pl.w[23] & 3};
    {
        const bool stepped = queued(19, 0);
        for (int i = 0; i < map_count_; ++i) {
            const Event& e = events_[std::size_t(i)];
            const int k = e.kind();
            if ((k != 6 && k != 7 && k != 8) || pl.w[2] != e.rec[46] || !appears(e)) continue;
            if (pl.w[3] >= e.rec[2] && pl.w[3] < e.rec[2] + e.rec[4] && pl.w[4] >= e.rec[3] && pl.w[4] < e.rec[3] + e.rec[5]) {
                queue(28, e.id());
                if (stepped) queue(27, e.id());
                if (confirm) queue(29, e.id());
            }
        }
    }
    update_visibility();
    bool clear = true;
    for (int i = 0; i < int(events_.size()) && !leaving(); ++i) clear = run_event(i, clear);
    trigger_count_ = 0;
    update_shake();
    if (timer_flags_ & 2) {                                                 // the event timer
        if (timer_flags_ & 1) {
            const int top = s32(constants_, 94);
            timer_ = std::min(std::max(timer_ + ((timer_flags_ & 4) ? 1 : -1), 0), top);
            if (timer_ == 0 || timer_ == top) timer_flags_ &= ~1;
        }
        if ((timer_flags_ & 8) && ++timer_show_ == 15) timer_flags_ = (timer_flags_ & ~8) | 1;
    }
    update_fade();
    effects_update();
    mpal::step_fx(pbank_);                                                  // class_2.method_75
    update_charas(in);
    update_message(in);
    update_boxes(in);
    if (show_name_ && ((in.pressed & 6226292u) || (queued(19, 0) && state.variable(0, c(47)) == c(134)))) show_name_ = false;
    update_camera();
    update_far();
    if (view_ == 1) {
        auto run = [&](std::array<int, 5>& a, int trigger) {                // method_506 / 508
            if (a[3] >= a[4]) return;
            const int t = ++a[3], p = std::min(std::max(t - 1, 0), a[4] - 1), d = a[2] - a[1];
            a[0] = a[0] - p * d / a[4] + t * d / a[4];
            if (a[3] == a[4]) queue(trigger, 0);
        };
        run(tilt_, 24);
        run(zoom_, 33);
    }
    floor_flash_ = false;
    if (mode_ == 0x20000) {
        if (!busy(pl) && pl.w[29] != 4 && !blocking_event() && mode_ == mode_request_) {   // method_421
            if (queued(19, 0)) {
                if (floor_damage()) {
                    floor_flash_ = true;
                    for (int k = 0; k < 5; ++k)
                        if (Member* m = party.at(k); m && !(m->condition & 8384)) {
                            sound_requests.push_back({1, 13, 0});           // class_1.method_38
                            member_hp(m, -std::max(m->hp / std::max(c(131), 1), 1), false);
                        }
                }
                if (poison_step()) {
                    floor_flash_ = true;
                    for (int k = 0; k < 5; ++k)
                        if (Member* m = party.at(k); m && !(m->condition & 192) && (m->condition & 1)) {
                            sound_requests.push_back({1, 13, 0});
                            member_hp(m, -std::max(m->totals[0] / std::max(c(130), 1), 1), false);
                        }
                }
            }
            if (pl.w[30] == 1) {                                            // method_236: standing
                if (confirm) {                                              // talk
                    const int L = pl.w[2], dx = step_x[pl.w[23]], dy = step_y[pl.w[23]];
                    int x = pl.w[3] + dx, y = pl.w[4] + dy;
                    if (attribute(L, x, y) & 32) { x = wrap_x(L, x, dx); y = wrap_y(L, y, dy); }   // across a counter
                    if (const Event* e = region_event(L, x, y)) {
                        queue(30, e->id());
                        if (Chara* o = find_chara(e->id()); o && (o->w[18] & 1)) set_facing(*o, toward(o->w[3], o->w[4], pl.w[3], pl.w[4]), false);
                    }
                } else if (in.pressed & keys::soft1) {
                    if (!flag(2048) && filter_event(29)) set_mode_request(196613, 0);
                } else if ((in.pressed & keys::soft2) && menu_enabled()) set_mode_request(196608, 0);
            }
        }
    } else if (mode_ == 135168) set_mode_request(1048576, 0);
    else {
        bool stay = true;
        if (mode_ == 131329) {                                              // a choice
            if (confirm) { sound_requests.push_back({1, 1, 0}); queue(7, choice_[2]); message_[1] = 0; stay = false; }
            else if ((in.pressed & keys::soft2) && (choice_[1] & 1)) { sound_requests.push_back({1, 1, 0}); queue(7, choice_[3]); message_[1] = 0; stay = false; }
            else if (in.repeat & (keys::up | keys::down)) {
                sound_requests.push_back({1, 1, 0});
                const int n = std::max(choice_[3], 1);
                choice_[2] = (choice_[2] + ((in.repeat & keys::up) ? -1 : 1) + n) % n;
            }
        } else if (mode_ == 131330) {                                       // item selection
            int row = -1;
            const int item = bag_input();
            if (item != -1) {
                row = item == choice_[4] ? 0 : 1;
                if (row == 0 && !(tables().items.at(std::size_t(item)).f269 & 8)) mparty::Progression(tables(), party).add_item(item, -choice_[5]);
            } else if (in.pressed & keys::soft2) row = 1;
            if (row != -1) { queue(7, row); stay = false; }
        } else if (!leaving()) {
            const std::size_t owner = std::size_t(std::clamp(mode_owner_, 0, int(depth_.size()) - 1));
            stay = !depth_.empty() && (stacks_[owner][0][3] == 3 || depth_[owner] > 1);   // also for an event that was stopped while it waited
        }
        if (!stay) set_mode_request(0x20000, 0);
    }
    ++frame_;                                                               // field_319
}

void Field::mode_battle() {                                                 // modes 262144..266240
    switch (mode_) {
    case 262144: {
        transition_ = 0;
        const int region = state.variable(5, 1);
        if (transition_ < encounter_[1]) {
            if (region >= 0 && region <= 1) sound_requests.push_back({1, 8, 0});
            set_mode_request(262145, 0);
        } else set_mode_request(262146, 0);
        break;
    }
    case 262145:
        if (++transition_ >= encounter_[1]) set_mode_request(262146, 0);
        star_.clear();                                                      // the star of type 2 is painted with the game's Random (method_181)
        if (encounter_[0] == 2)
            for (int k = 0; k < 2 * c(128); ++k) star_.push_back(rng_.rand(int(std::sqrt(128.0f) * 10.0f) / 2));
        break;
    case 262146:
        ui_ = next_ui_ ? *next_ui_ : UiRequest{};
        ui_->kind = battle;
        next_ui_.reset();
        set_mode_request(262400, 0);
        break;
    case 262400: set_mode_request(266240, 0); break;
    default:                                                                // 266240: back to the field, load mode 3
        request_map(map_id_, -1, 0, 0, 0, 3, true);
        queue(8, 0);
    }
}

// The chapter gate (modes 327680..331776). On the handset it asks the server whether the next
// chapter is bought and downloads it; there is no server any more, so the gate opens when the
// chapter it names is the one running (id 1 is the prologue's own package) and otherwise ends
// the way a declined download does (ENHANCEMENT, the outcomes are method_436's).
void Field::mode_gate() {
    if (mode_ == 327680) { set_mode_request(327681, 0); return; }
    if (mode_ == 327681) {
        const bool here = gate_[3] == 1 || gate_[2] <= 1 || gate_[2] == int(chapter_.chapter_id()) || (gate_[3] >= 3 && at_hand && at_hand(gate_[2], -1));
        gate_[0] = here ? 9 : gate_[3] == 2 ? 6 : 8;
        set_mode_request(331776, 0);
        return;
    }
    queue(11, 0);
    int next = 1048576;                                                     // method_436
    if (gate_[0] == 9) next = gate_[3] <= 2 ? 0x20000 : gate_[3] == 5 ? 1048579 : 1048578;
    else if (gate_[0] == 8) next = 0x20000;
    set_mode_request(next, 0);
}

int Field::bag_input() {                                                    // method_875
    const int n = int(bag_.size()), shown = std::min(n - bag_top_, 10);
    int& cur = bag_cursor_; int& top = bag_top_;
    const auto beep = [&] { sound_requests.push_back({1, 1, 0}); };
    const auto clamp_end = [&] { if (top + cur >= n) cur = n - top - 1; };
    if (input_.pressed & keys::confirm) { beep(); return bag_.at(std::size_t(top + cur)); }
    if (input_.repeat & keys::left) {
        if (cur > 0) { beep(); --cur; }
        else if (top - 1 > 0) { beep(); ++cur; top -= 2; }
    } else if (input_.repeat & keys::right) {
        if (cur + 1 < shown) { beep(); ++cur; }
        else if (top < n - 10) { beep(); --cur; top += 2; clamp_end(); }
    } else if (input_.repeat & keys::up) {
        if (cur - 1 > 0) { beep(); cur -= 2; }
        else if (top - 1 > 0) { beep(); top -= 2; }
    } else if (input_.repeat & keys::down) {
        if (cur + 2 < shown) { beep(); cur += 2; }
        else if (top < n - 10) { beep(); top += 2; clamp_end(); }
    }
    return -1;
}

// ------------------------------------------------------------------------------- for the menu
bool Field::exit_allowed() const {                                          // method_415, class_20.method_1118 / 1119 (boot section 9)
    if (!flag(256)) return false;
    const Bytes b = chapter_.section(9);
    std::size_t p = 4;
    const auto u = [&](int size) { int v = 0; for (int k = 0; k < size && p < b.size(); ++k) v = v << 8 | b[p++]; return size == 1 ? int(std::int8_t(v)) : size == 2 ? int(std::int16_t(v)) : v; };
    const int count_size = u(1), id_size = u(1), rows_size = u(1), groups = u(1);
    for (int g = 0; g < groups; ++g)
        for (int n = u(count_size), k = 0; k < n; ++k) {
            const int id = u(id_size);
            u(rows_size);
            if (id == dungeon_[0]) return true;
        }
    return false;
}
void Field::use_event(int event) {
    state.control_flag(0, c(35), 1);
    state.control_flag(0, c(37) + event, 1);
    run_filter(24);
    if (const int i = event_index(c16(12) | c(23)); i >= 0) push_frame(i, 0, events_[std::size_t(i)].kind() == 5, i, 0);
}
void Field::put_member(int slot, int member) { const Member* m = party.at(slot); set_slot(slot, member, m ? m->row : 0); }
void Field::swap_members(int a, int b) {
    if (a < 0 || a >= 5 || b < 0 || b >= 5) return;
    const int first = party.member_at(a), second = party.member_at(b);
    set_slot(a, -1, 0); set_slot(b, -1, 0);
    put_member(a, second); put_member(b, first);
}

// ------------------------------------------------------------------------------- queries
std::int32_t Field::item_query(int id, int group, int sel) const {          // method_411
    if (id < 0 || id >= 640) return 0;
    if (group == 3) {
        const auto& order = party.item_order[std::size_t(party.item_side)];
        (void)order;                                                        // field_1010[id] == -1 never holds
        return party.items[std::size_t(party.item_side)][std::size_t(id)];
    }
    if (group == 0) return sel == 0 ? id : 0;
    if (std::size_t(id) >= tables().items.size()) return 0;
    const auto& it = tables().items[std::size_t(id)];
    switch (group) {
    case 1: return it.f258;
    case 2: return sel == 0 ? it.f260 : sel == 1 ? it.f259 : sel == 2 ? it.f273 : 0;
    case 4: return sel >= 0 && sel < 4 ? it.f270[std::size_t(sel)] : 0;
    case 5: return sel >= 0 && sel < 9 ? it.f275[std::size_t(sel)] : 0;
    case 6: return it.f276 >> ((sel << 5) & 31);
    default: return 0;
    }
}
std::int32_t Field::member_query(int member, int group, int sel) const {    // method_407 target 4 (method_401)
    if (group == 5) {
        if (member < 0 || member >= 20 || sel < 0 || sel >= 128) return 0;
        return party.members[std::size_t(member)].ability_bits[std::size_t(sel / 8)] >> (sel % 8) & 1;
    }
    if (member < 0 || member >= 20) return 0;
    const Member& m = party.members[std::size_t(member)];
    const std::size_t job = std::size_t(std::clamp(m.job, 0, 19));
    switch (group) {
    case 0: return sel == 0 ? m.id : 0;
    case 1: return sel == 0 ? m.job_level[job] : sel == 1 ? m.job : sel == 2 ? m.job_points[job] : 0;
    case 2: {
        static const int total[17] = {-1, 0, 1, -1, -1, 7, 8, 9, 10, 11, 12, 2, 4, 6, 5, 3, -1};
        if (sel == 0) return m.level + 1;
        if (sel == 3) return m.hp;
        if (sel == 4) return m.mp;
        if (sel == 16) return m.condition;
        return sel > 0 && sel < 16 ? m.totals[std::size_t(total[sel])] : 0;
    }
    case 3: return sel >= 0 && sel < 6 ? m.f232[std::size_t(sel)] : 0;
    case 4: return sel >= 0 && sel < 5 ? m.equip[std::size_t(sel)] : 0;
    case 6: return sel == 0 ? party.slot_of(member) : sel == 1 ? m.row : 0;
    default: return 0;
    }
}

// ------------------------------------------------------------------------------- commands
void Field::extra_command(const Bytes& c) {
    const int op = c.at(0);
    auto wait = [&](int kind, int arg, int mode, bool force) { op_[11] = 1; op_[12] = kind; op_[13] = arg; op_[14] = 1; op_[15] = mode; op_[16] = force ? 1 : 0; };
    auto screen = [&](int kind, int mode) { UiRequest r; r.kind = kind; next_ui_ = r; wait(20, 0, mode, true); };
    auto set_bit = [](auto& bits, int id, bool on) {
        const std::size_t k = std::size_t(id / 8);
        if (id < 0 || k >= bits.size()) return;
        if (on) bits[k] = std::uint8_t(bits[k] | 1 << id % 8); else bits[k] = std::uint8_t(bits[k] & ~(1 << id % 8));
    };
    const auto member_at = [&](int id) -> Member& { if (id < 0 || id >= 20) fail("member_out_of_range_" + std::to_string(id)); return party.members[std::size_t(id)]; };
    switch (op) {
    case 0x02:                                                              // the map name window
        if (c.at(1)) map_name_ = expand(raw_text(0, s16(c, 2)).text);        // shown and saved like the maps' own
        show_name_ = true;
        break;
    case 0x05: case 0x33: case 0x45: case 0x46: case 0x47: case 0x48: case 0x49: case 0x4a: case 0x4b: case 0x4c: case 0x4d: case 0x4e:
    case 0x52: case 0x56: case 0x58: case 0x59: case 0x5b: case 0x5d: case 0x5f: case 0x60: case 0x62: case 0x63: case 0x65: case 0x6a:
    case 0x0a: case 0x0f: case 0x19: case 0x1c: case 0x1d: case 0x1e: case 0x2d: case 0x44:
        break;                                                              // no operation in the jar (0x52 opens a web page)
    case 0x06: {                                                            // the event timer
        const int what = c.at(1);
        int v[2]; masked_s16(c, 4, 2, v);
        if (what == 0) {
            if (!(timer_flags_ & 1)) { timer_flags_ |= 8; timer_show_ = 0; }
            if (c.at(3)) timer_flags_ |= 4; else timer_flags_ &= ~4;
            timer_ = v[0] * 60 * 15 + v[1] * 15;
        } else if (what == 1) timer_flags_ &= ~1;
        else if (what == 2) timer_flags_ |= 1;
        if (c.at(2)) { timer_flags_ |= 2; break; }
        if (timer_flags_ & 8) timer_flags_ = (timer_flags_ & ~8) | 1;
        timer_flags_ &= ~2;
        break;
    }
    case 0x08: { int v[2]; masked_s16(c, 1, 2, v); mparty::Progression(tables(), party).add_item(v[0], v[1]); break; }
    case 0x09: {                                                            // equip
        const bool force = c.at(1) != 0;
        const int slot = c.at(2);
        int v[2]; masked_s16(c, 3, 2, v);
        const int who = v[0], item = v[1];
        if (who < 0 || who >= 20 || slot >= 5) break;
        Member& m = party.members[std::size_t(who)];
        mparty::Progression p(tables(), party);
        if (item == 0) { if (!p.unequip(slot, who) && force) m.equip[std::size_t(slot)] = 0; break; }
        if (p.equip(item, slot, who) || !force) break;
        p.add_item(item, -1);
        m.equip[std::size_t(slot)] = std::int16_t(item);
        const bool two = (tables().items.at(std::size_t(item)).f269 & 1) != 0;
        if (slot <= 1) {
            const int other = 1 - slot;
            const int held = m.equip[std::size_t(other)];
            if ((two || (held >= 0 && (tables().items.at(std::size_t(held)).f269 & 1))) && !p.unequip(other, who)) m.equip[std::size_t(other)] = 0;
        }
        break;
    }
    case 0x0b: {                                                            // give a member an unlocked job
        int v[2]; masked_s16(c, 1, 2, v);
        mparty::Progression p(tables(), party);
        if (v[0] >= 0 && v[0] < 20 && p.job_unlocked(v[1])) p.change_job(party.members[std::size_t(v[0])], v[1], true);
        break;
    }
    case 0x0c: {                                                            // a member's five battle commands, as they are
        const int who = c.at(1);
        if (who >= 20) break;
        Member& m = party.members[std::size_t(who)];
        for (int k = 0; k < 5; ++k) m.f236[std::size_t(k)] = c.at(std::size_t(2 + k));
        m.ability_selection &= 0x80;
        break;
    }
    case 0x0d: {                                                            // learn / forget an ability
        const int id = c.at(2), fl = c.at(3);
        mparty::Progression p(tables(), party);
        if (id >= 128) break;
        if (fl & 2) {                                                       // the whole side: everyone's status again
            set_bit(party.side_abilities[std::size_t(party.item_side)], id, fl & 1);
            for (int k = 0; k < party.member_count; ++k) p.job_status(party.members[std::size_t(k)], false);
        } else {                                                            // one member: the job's own abilities, then the status
            auto& m = member_at(c.at(1));
            set_bit(m.ability_bits, id, fl & 1);
            p.innate_slots(m, false);
            p.job_status(m, false);
        }
        break;
    }
    case 0x0e: {                                                            // learn / forget a spell
        const int id = s16(c, 2), fl = c.at(4);
        if (id < 0 || id >= 256) break;
        if (fl & 2) set_bit(party.side_magic[std::size_t(party.item_side)], id, fl & 1);
        else set_bit(member_at(c.at(1)).magic_bits, id, fl & 1);
        break;
    }
    case 0x17: {                                                            // the whole party
        for (int k = 0; k < 5; ++k) set_slot(k, -1, 0);
        for (int k = 0; k < 5; ++k) set_slot(k, std::int8_t(c.at(std::size_t(1 + 2 * k))), c.at(std::size_t(2 + 2 * k)));
        bool clear = true;                                                  // method_292
        for (int k = 0; k < 5; ++k) if (const Member* m = party.at(k)) clear &= !(m->condition & 192);
        if (!clear) for (int k = 0; k < 5; ++k) member_condition(party.at(k), 192, false, true);
        break;
    }
    case 0x1a: {                                                            // a member's field record and picture
        int v[3]; masked_s16(c, 1, 3, v);
        Member& m = member_at(v[0]);
        m.record = std::int8_t(v[1]); m.sheet = std::int8_t(v[2]);
        if (party.slot_of(v[0]) == party.member_at(party.leader_slot())) refresh_leader();   // a slot against a member, as the jar compares them
        break;
    }
    case 0x25: effect_start(c); break;
    case 0x26:                                                              // method_333 / 332
        for (auto& e : effects_)
            if (e.w[0] != 0 && !(e.w[2] & 2) && e.w[7] == c.at(1)) { effect_stop(e); break; }
        break;
    case 0x2f: {                                                            // patch cells
        const int w = c.at(1), h = c.at(2);
        int v[4]; masked_s16(c, 4, 4, v);
        const bool attributes = v[0] >= 2;
        const std::size_t L = std::size_t(v[0] % 2);
        for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) {
            const int x = v[1] + i, y = v[2] + j;
            if (x < 0 || y < 0 || x >= width_ || y >= height_) continue;
            if (!attributes) {
                if (!flag(1 << L) || cells_[L].empty()) continue;
                cells_[L].at(std::size_t(y * width_ + x)) = v[3];
            } else {
                if (!flag(65536 << L) || planes_[L].empty()) continue;
                auto& cell = planes_[L].at(std::size_t(y * (width_ / 2 + 1) + x / 2));
                const int shift = (x & 1) << 2;
                cell = std::uint8_t((cell & ~(15 << shift)) | (std::uint8_t(v[3]) << shift));
            }
        }
        break;
    }
    case 0x30: gil_window_ = c.at(1) != 0; break;
    case 0x31: show_name_ = false; gil_window_ = false; message_[1] = 0; break;      // method_298
    case 0x39: f301_ = c.at(1); break;
    case 0x3a: f298_ = c.at(1); break;
    case 0x3b: {                                                            // a yes / no question
        const int fl = c.at(3);
        set_message((fl & 1) ? 1 : 0, s16(c, 1), (fl & 4) ? 1 : 0, 0, this->c(109), 17, 6, true, false);   // method_309
        message_[3] |= 8;
        choice_ = {0, (fl & 8) ? 1 : 0, (fl & 2) ? 1 : 0, 2, choice_[4], choice_[5]};
        choice_rows_[0] = {0, op_[3] + 1};
        choice_rows_[1] = choice_rows_[2] = {0, s16(c, 4)};
        input_.pressed = input_.repeat = 0;                                 // method_1056
        wait(4, 0, 131329, true);
        break;
    }
    case 0x3c: {                                                            // a list of answers
        const int fl = c.at(1), n = c.at(2);
        if (n < 1 || n > 23) fail("choice_rows_" + std::to_string(n));
        message_[10] = fl & 1; message_[3] |= 8;                            // method_308
        choice_ = {1, (fl & 2) ? 1 : 0, 0, n, choice_[4], choice_[5]};
        for (int k = 0; k < n; ++k) choice_rows_[std::size_t(k)] = {s16(c, std::size_t(3 + 4 * k)), s16(c, std::size_t(5 + 4 * k))};
        choice_rows_[std::size_t(n)] = {-1, op_[3] + 1};
        input_.pressed = input_.repeat = 0;
        wait(5, 0, 131329, true);
        break;
    }
    case 0x3e: {                                                            // hand over an item
        bag_.clear(); bag_cursor_ = bag_top_ = 0;                           // method_868
        for (int id : party.item_order[std::size_t(party.item_side)]) if (id != 0) bag_.push_back(id);
        const int miss = s16(c, 3);
        if (bag_.empty()) { op_[4] = 0; op_[5] = 0; op_[6] = miss; break; } // method_470
        choice_[4] = s16(c, 1); choice_[5] = c.at(5);
        choice_rows_[0] = {0, op_[3] + 1}; choice_rows_[1] = {0, miss};
        wait(6, 0, 131330, true);
        break;
    }
    case 0x14:                                                              // who waits outside the party (method_282 / 283)
        party.f1005 = {};
        for (int k = 0; k < c.at(1); ++k) set_bit(party.f1005, c.at(std::size_t(2 + k)) < 20 ? c.at(std::size_t(2 + k)) : -1, true);
        break;
    case 0x15: set_bit(party.f1005, c.at(1) < 20 ? c.at(1) : -1, c.at(2) == 1); break;   // method_284
    case 0x16: screen(party_swap, 196609); next_ui_->args[0] = c.at(1); break;           // the party chooser (class_5.method_125; method_867 is never 0)
    case 0x4f: {                                                            // a shop (method_280)
        screen(shop, 196610);
        next_ui_->magic_shop = c.at(1) != 0;
        next_ui_->title = fetch(0, s16(c, 2)).text;
        next_ui_->args[0] = s16(c, 2);
        for (int k = 0; k < std::min(int(c.at(9)), 16); ++k) next_ui_->goods.push_back(s16(c, std::size_t(10 + 2 * k)));
        break;
    }
    case 0x51: screen(save, 196613); break;
    case 0x53: gate_ = {1, 1, -1, 1}; wait(10, 0, 327680, true); break;     // method_433
    case 0x54: op_[14] = 1; op_[15] = 1048576; op_[16] = 1; break;          // the chapter's end
    case 0x55: {                                                            // the chapter-end save
        int v[5]; masked_s16(c, 1, 5, v);
        screen(chapter_save, 196614);
        next_ui_->resume = Transition{v[0], v[1], v[2], v[3], v[4]};
        break;
    }
    case 0x5c: { Member& m = member_at(c.at(1)); if (c.at(2)) m.ability_selection |= 128; else m.ability_selection &= ~128; break; }
    case 0x61: gate_ = {1, 1, c.at(1), c.at(2) + 2}; wait(10, 0, 327680, true); break;   // method_434
    case 0x6f: mparty::Progression(tables(), party).merge_sides(); break;
    case 0x6d: set_bit(party.unlocked_jobs, c.at(2) < 20 ? c.at(2) : -1, c.at(3) & 1); break;
    case 0x70: {                                                            // menu rows on / off
        const int on = s16(c, 1), mask = s16(c, 3);
        for (int k = 0; k < 11; ++k) if (mask & (1 << k)) { if (on & (1 << k)) menu_rows |= 1 << k; else menu_rows &= ~(1 << k); }
        break;
    }
    case 0x71:                                                              // which side is playing
        if (c.at(1) & 1) { party.side = c.at(2) & 1; refresh_leader(); }
        if (c.at(1) & 2) party.item_side = c.at(3) & 1;
        break;
    case 0x73: {                                                            // hero job points (method_927)
        const int fl = c.at(1), who = indirect((fl & 4) != 0, c.at(2)), n = indirect((fl & 8) != 0, c.at(3));
        auto give = [&](Member& m) { if (m.chara_flags & 1) m.hero = std::max(0, std::min(255, m.hero + n)); };
        if (fl & 1) for (auto& m : party.members) give(m); else give(member_at(who));
        break;
    }
    case 0x76: screen(help, 196612); next_ui_->args = {c.at(2), c.at(3), c.at(1) ? 1 : 0}; break;
    case 0x78:                                                              // wait until the message closes
        if (message_[0] != 0 && message_[0] != 4) wait(c.at(1) ? 23 : 8, 0, c.at(1) ? 393217 : 131328, true);
        break;
    case 0x79: member_at(c.at(1)).name = fetch(0, s16(c, 2)).text; break;
    case 0x7a: {                                                            // patch a character's state
        static const int words[8] = {15, 12, 16, 24, 11, 10, 39, 27};
        int v[1]; masked_u8(c, 1, 1, v);
        const std::int32_t mask = s32(c, 3);
        const int bits = (mask & 524032) >> 8, values = (mask & 1073217536) >> 19;
        std::size_t p = 7;
        Chara* ch = find_chara(v[0]);
        if (!ch) break;
        for (int k = 0; k < 11; ++k) if (bits & (1 << k)) { if (values & (1 << k)) ch->w[18] |= 1 << k; else ch->w[18] &= ~(1 << k); }
        for (int k = 0; k < 8; ++k) if (mask & (1 << k)) {
            const int value = c.at(p++);
            if (k == 3) set_facing(*ch, value, (bits & 256) != 0); else ch->w[std::size_t(words[k])] = value;
        }
        break;
    }
    case 0x7b: {                                                            // the magic slots of a level (method_492)
        const int fl = c.at(1), n = indirect((fl & 8) != 0, s16(c, 3));
        auto put = [&](int k) {
            if (k < 0 || k >= 5) return;
            int& pool = party.memory_pool[std::size_t(k)];
            if (pool < 99) pool = std::min(99, pool + ((fl & 2) ? n - pool : n));
        };
        if (fl & 1) for (int k = 0; k < 5; ++k) put(k); else put(indirect((fl & 4) != 0, c.at(2)));
        break;
    }
    case 0x7c: {                                                            // a member's level (method_493, method_898)
        const int fl = c.at(1), n = indirect((fl & 8) != 0, s16(c, 3));
        auto put = [&](int id) {
            if (id < 0 || id >= 20) return;
            Member& m = party.members[std::size_t(id)];
            const int level = (fl & 2) ? n : m.level + 1 + n;
            mparty::Progression p(tables(), party);
            if (m.level != level - 1) { m.level = std::min(std::min(98, party.max_level - 1), std::max(0, level - 1)); m.exp = p.level_row(m.level, 3); }
            p.job_status(m, false);
            m.hp = std::min(m.totals[0], m.hp); m.mp = std::min(m.totals[1], m.mp);
        };
        if (fl & 1) for (int k = 0; k < 5; ++k) put(party.member_at(k)); else put(indirect((fl & 4) != 0, c.at(2)));
        break;
    }
    default: { char b[8]; std::snprintf(b, sizeof b, "0x%02x", op); fail("opcode_" + std::string(b) + "_not_implemented"); }
    }
}

// ------------------------------------------------------------------------------- diagnostics
std::vector<std::pair<std::string, std::vector<int>>> Field::observe() const {
    std::vector<std::pair<std::string, std::vector<int>>> out;
    auto put = [&](const std::string& name, const auto& values) { std::vector<int> v; for (auto x : values) v.push_back(int(x)); out.emplace_back(name, std::move(v)); };
    put("312", std::array<int, 1>{mode_}); put("350", std::array<int, 1>{map_id_}); put("332", std::array<int, 1>{camera_}); put("303", std::array<int, 1>{view_});
    for (std::size_t k = 0; k < charas_.size(); ++k) if (charas_[k].w[18] & 2048) {
        put("327." + std::to_string(k), charas_[k].w);
        put("331." + std::to_string(k), pictures_[std::size_t(std::max(charas_[k].w[1], 0))]);
        const Clock& t = charas_[k].clock;
        put("328." + std::to_string(k), std::array<int, 4>{t.anim, t.frame, t.acc, t.speed});
    }
    put("280", fade_); put("283", message_); put("288", std::array<int, 4>{choice_[0], choice_[1], choice_[2], choice_[3]});
    put("335", shake_); put("345", std::array<int, 8>{scroll_[0], scroll_[1], scroll_[2], scroll_[3], scroll_[20], scroll_[21], scroll_[22], scroll_[23]});
    for (std::size_t k = 0; k < 5; ++k) put("294." + std::to_string(k), boxes_[k]);
    put("421", tilt_); put("422", zoom_); put("387", depth_);
    std::vector<int> pcs;
    for (std::size_t i = 0; i < depth_.size(); ++i) for (int d = 0; d < depth_[i]; ++d) for (int k = 3; k < 7; ++k) pcs.push_back(stacks_[i][std::size_t(d)][std::size_t(k)]);
    put("386", pcs);
    static const int banks[5] = {361, 363, 362, 364, 365};
    for (std::size_t b = 0; b < 5; ++b) put(std::to_string(banks[b]), state.flags[b]);
    static const int vars[5] = {366, 368, 367, 369, 370};
    for (std::size_t b = 0; b < 5; ++b) put(std::to_string(vars[b]), state.variables[b]);
    for (std::size_t k = 0; k < effects_.size(); ++k) if (effects_[k].w[0]) put("281." + std::to_string(k), effects_[k].w);
    put("290", std::array<int, 3>{gil_window_, show_name_, 0});
    put("277", std::array<int, 3>{timer_flags_, timer_, timer_show_});
    put("998", party.slots[std::size_t(party.side)]); put("999", party.gil);
    for (int k = 0; k < 5; ++k) if (party.member_at(k) >= 0) {
        const Member& m = party.members[std::size_t(party.member_at(k))];
        put("993." + std::to_string(k), std::array<int, 9>{m.hp, m.mp, m.condition, m.level, m.exp, m.job, m.row, m.totals[0], m.totals[1]});
    }
    std::vector<int> bag;
    for (int id : party.item_order[std::size_t(party.item_side)]) if (id > 0) { bag.push_back(id); bag.push_back(party.items[std::size_t(party.item_side)][std::size_t(id)]); }
    put("1008", bag);
    put("rng", std::array<int, 1>{int(rng_.draws())});
    return out;
}

// ------------------------------------------------------------------------------- field effects
int Field::screen_x(int L, int v) const {                                   // method_201 / 203
    const int span = width_ << 4, at = scroll_[std::size_t(L)];
    return flag(0x1000000 << L) ? (v + span - at) % std::max(span, 1) : v - at;
}
int Field::screen_y(int L, int v) const {                                   // method_202 / 203
    const int span = height_ << 4, at = scroll_[std::size_t(L + 2)];
    return flag(0x4000000 << L) ? (v + span - at) % std::max(span, 1) : v - at;
}
void Field::effects_reset() {                                               // method_551, method_325
    for (auto& e : effects_) e = {};
    fx_images_.reset(); fx_.reset();
}
void Field::effect_start(const Bytes& c) {                                  // op 0x25, method_331
    const int bank = c.at(1), entry = c.at(2), id = c.at(3), prio = c.at(4), variant = c.at(5), ka = c.at(6), kb = c.at(10);
    int bits = c.at(14) | 1 << (ka << 2) << 4 | 1 << (kb << 2) << 5;
    int x0 = c.at(7), y0 = s16(c, 8), x1 = c.at(11), y1 = s16(c, 12), slot0 = -1, slot1 = -1;
    if (ka == 0) { const Chara* ch = find_chara(x0); if (!ch) { ghost("effect", x0); return; } slot0 = ch->w[20]; x0 = ch->w[21]; y0 = ch->w[22]; }
    if (kb == 0) { const Chara* ch = find_chara(x1); if (!ch) { ghost("effect", x1); return; } slot1 = ch->w[20]; x1 = ch->w[21]; y1 = ch->w[22]; }
    int used = 0;
    for (const auto& e : effects_) used += e.w[0] != 0;
    for (std::size_t k = 0; k < effects_.size(); ++k) {
        FieldEffect& e = effects_[k];
        if (e.w[0] != 0) continue;
        if (used >= 6) break;                                               // class_16's 13 actors, two to an effect
        if (!(bits & 12)) bits = 1;
        e.w = {1, int(k), bits, slot0, slot1, 2 * int(k), 2 * int(k) + 1, (bits & 2) ? 0 : id};
        if (bits & 256) { x0 = (x0 << 4) + 8; y0 = (y0 << 4) + 8; }
        if (bits & 512) { x1 = (x1 << 4) + 8; y1 = (y1 << 4) + 8; }
        if (!(bits & 4096)) { x0 = screen_x(0, x0); y0 = screen_y(0, y0); }
        if (!(bits & 8192)) { x1 = screen_x(0, x1); y1 = screen_y(0, y1); }
        if (!fx_) {
            fx_ = std::make_unique<mfx::Engine>(chapter_.require("btlefc.dat"), chapter_.require("btlanm.dat"));
            fx_images_ = std::make_unique<mfx::ChapterImages>(chapter_, *fx_);
            fx_->exists = [this](const mfx::ImageRef& ref) { return fx_images_->exists(ref); };
        }
        e.actors = {fx_->actor(x0, y0), fx_->actor(x1, y1)};
        e.effect = fx_->start(bank, entry, e.actors[0], e.actors[1], variant, prio);
        if (e.effect) e.effect->kept = !(bits & 2);
        if (bits & 1) { op_[11] = 1; op_[12] = 15; op_[13] = int(k); op_[14] = 1; op_[15] = 0x20100; op_[16] = 0; }
        return;
    }
}
void Field::effect_stop(FieldEffect& e) {                                   // method_332: the effect runs out on its own
    e.w[0] = 0;
    if (fx_ && fx_->live(e.effect)) e.effect->kept = false;
    e.effect = nullptr;
    e.actors = {};
}
void Field::effects_update() {
    if (!fx_) return;
    for (auto& e : effects_) {
        if (e.w[0] == 0) continue;
        for (std::size_t k = 0; k < 2; ++k)
            if ((e.w[2] & 4 << k) && (e.w[2] & 16 << k) && e.w[3 + k] >= 0) {
                const auto& w = charas_[std::size_t(e.w[3 + k])].w;
                e.actors[k]->anchor(screen_x(w[2], w[21]), screen_y(w[2], w[22]));
            }
    }
    fx_->step();
    for (const auto& s : fx_->sounds) sound_requests.push_back({1, s.second, 0});
    fx_->sounds.clear();
    for (std::size_t k = 0; k < effects_.size(); ++k) {
        FieldEffect& e = effects_[k];
        if (e.w[0] == 0) continue;
        const int now = !fx_->live(e.effect) ? 3 : e.effect->alive ? 1 : 2;  // method_326
        if (e.w[0] == 1) {
            if (now != 1) queue(16, int(k));
            e.w[0] = now;
        }
        if (now == 3) effect_stop(e);
    }
}
}  // namespace trainman::mfield
