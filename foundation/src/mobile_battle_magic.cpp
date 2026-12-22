// Battle layer 3b (part 2): magic — the cast (kind 2, method_767), the spell's resolution
// (kind 11, method_763: method_753 targets, method_716 hit checks, method_719 damage), its
// animation (kind 12, method_764 with method_754 / 755 and the target tints method_756..759),
// the scan (kind 14, method_768), the shakes (field_537 / 538, method_605..607) and the top
// message with a spell icon (method_593). Ported from the research decompile, cross-checked
// against the jar under FFOracle's JVM oracle.
#include "trainman/mobile_battle.hpp"

#include <algorithm>
#include <climits>

namespace trainman::mbattle {

// ---------------------------------------------------------------------------- helpers
int Battle::spell_cost(const Actor& a, const mdata::Magic& m) const {     // method_683
    if (m.f153 != 1 && m.f153 != 2) return 0;
    auto up = [&](int v, int k) {                                         // method_682
        if (!a.f683 || a.f687 != 0 || !a.f685) return v;
        return std::max(0, v * std::min(200, std::max(0, 100 + a.f685->mods[std::size_t(k)])) / 100);
    };
    auto down = [&](int v, int k) {                                       // method_681
        if (!a.f683 || a.f687 != 0 || !a.f685) return v;
        return std::max(0, v * std::min(100, std::max(0, 100 - a.f685->mods[std::size_t(k)])) / 100);
    };
    const int base = m.f154;
    int cost = down(up(base, 22), 7);
    if (base > 0) cost = std::max(1, cost);
    if (m.f150 == 1 || m.f150 == 2) cost = up(cost, 23);
    return cost;
}
void Battle::top_message_icon(const std::string& s, int icon) {           // method_593
    f578 = true;
    f579 = -1;
    top_text_ = s;
    top_icon_ = icon > 0 && icon < 27 ? icon : 0;
    top_dirty_ = true;
}
void Battle::shake_start(std::array<int, 7>& s, int x, int y, int period) {   // method_605
    s[0] = 1; s[3] = x; s[4] = y; s[6] = period; s[1] = 0; s[2] = 0; s[5] = 0;
}
void Battle::shake_stop(std::array<int, 7>& s) { s.fill(0); }              // method_606
void Battle::shake_step(std::array<int, 7>& s) {                         // method_607 (draws random numbers)
    if ((s[0] & 1) == 0) return;
    if (++s[5] < s[6]) return;
    const int sign = (s[0] & 2) == 0 ? 1 : -1;
    if (s[3] > 0) { const int bump = s[1] == 0 ? 1 : 0; s[1] = (math_.rand(s[3]) + bump) * sign; }
    if (s[4] > 0) { const int bump = s[2] == 0 ? 1 : 0; s[2] = (math_.rand(s[4]) + bump) * sign; }
    s[0] ^= 2;
    s[5] = 0;
}
void Battle::flash_fade_to(int colour, int a0, int a1, int frames, bool reverse) {   // method_602 / 601 on field_534
    auto& f = fx_->flash;
    f[0] |= 3;
    f[1] = colour; f[2] = colour; f[3] = a0; f[4] = a1;
    f[5] = f[6] = frames;
    if (reverse) f[0] |= 4; else f[0] &= -13;
}
void Battle::spell_targets(Actor& a, const mdata::Magic& m) {             // method_753
    const int mode = a.f776[std::size_t(a.f773)];
    if (a.f778 == 1 && (m.f164 & 512)) {                                  // a reflector draws the spell
        for (int k = 0; k < 13; ++k) {
            Actor& r = actors[std::size_t(k)];
            if ((r.f722 & 268435456) && r.f683 && (r.f721 & 192) == 0 && (r.f722 & 132096) == 0) {
                clear_targets(); f636 = 0; f637.fill(nullptr); f638 = 0; f639.fill(nullptr);
                add_target(&r, 0);
                f633 = 0;
                for (int j = 0; j < f634; ++j) f637[std::size_t(j)] = f635[std::size_t(j)];
                f636 = f634;
                clear_targets();
                hit_effect(25, r);
                f611 = 5; f610 |= 2;                                      // method_644(5)
                r.f723 |= 2057;
                r.f724 |= 1048576;
                return;
            }
        }
    }
    int flags = 0;
    if (m.f162 == 2 && (a.f687 != 0 || mode < 4)) {
        if (m.f163 & 64) flags = 2;
        if (m.f163 & 128) flags |= 4;
    }
    if (a.f687 == 0 && mode < 4) flags |= 1;
    else if (a.f687 == 1 && mode >= 4) flags |= 1;
    build_targets(mode, &a, a.f777[std::size_t(a.f773)], flags);
}
void Battle::spell_hits(Actor& a) {                                       // method_716
    sync_math();
    for (int k = 0; k < f636; ++k) {
        Actor* t = f637[std::size_t(k)];
        if (!math_.magic_hit(a, *t, false)) { t->f723 |= 2; continue; }
        const mdata::Magic& m = t_.magic.at(std::size_t(a.f779));
        bool reflected = false;
        if ((a.f722 & 4096) == 0 && (m.f164 & 1) && (t->f722 & 32)) {    // Reflect: bounce to the other side
            int flags = f633;
            if (m.f162 == 2) { if (m.f163 & 64) flags |= 2; if (m.f163 & 128) flags |= 4; }
            unsync_math();
            if (t->f687 == 0) random_target(1, flags); else if (t->f687 == 1) random_target(0, flags);
            if (f634 > 0)
                for (int j = 0; j < f636; ++j)
                    if (f637[std::size_t(j)]->f684 == t->f684) {
                        f637[std::size_t(j)]->f723 |= 4;
                        f639[std::size_t(j)] = f635[0];
                        clear_targets();
                        reflected = true;
                        break;
                    }
            if (!reflected) clear_targets();
            sync_math();
        }
        if (reflected) {
            Actor* r = f639[std::size_t(k)];
            sync_math();
            if (math_.magic_hit(a, *r, true)) r->f723 |= 1;
            else { r->f723 |= 2; r->f723 &= -5; }
        } else t->f723 |= 1;
    }
    unsync_math();
}
void Battle::spell_damage(Actor& a) {                                     // method_719
    sync_math();
    for (int k = 0; k < f636; ++k) {
        Actor* t = f637[std::size_t(k)];
        if (t->f723 & 4) t = f639[std::size_t(k)];
        if (t->f723 & 1) math_.magic_damage(a, *t);                       // method_720
    }
    math_.build_targets(&a);                                              // method_695
    unsync_math();
}
mfx::Effect* Battle::spell_effect(Actor& a, Actor& t, const mdata::Magic* m, int layer) {   // method_754
    if (!m) return nullptr;
    const int prio = (m->f170 & 2) ? 0 : 7;
    mfx::Effect* e = effect(4, m->f166[std::size_t(layer)] - 1, &a, &t, m->f167[std::size_t(layer)], prio);   // method_640
    if (layer == 0 && t.f687 == 0 && (m->f170 & 4) == 0) { if (!e) throw JavaException("null_effect"); e->eflags |= 10; }
    if ((f607 & 4) && (m->f170 & 4)) { if (!e) throw JavaException("null_effect"); e->eflags |= 10; }
    return e;
}
void Battle::target_tint(Actor& t, int colour, int delay) {               // method_758
    for (int slot : gfx[std::size_t(t.f684)].obj->pic.slots) {
        if (slot < 0) continue;
        mpal::blend(palettes, slot, colour, 128, 0, -1);
        mpal::fx_set(palettes, slot, 3, 0, 0, 0, t.f687 == 0 ? 18 : -1, 0, false, delay);
        t.f802 = true;
    }
}
void Battle::spell_animation(const mdata::Magic& m, Actor& a, bool tint_targets) {   // method_755
    if (f634 <= 0) return;
    bool group = false;
    int bounced = 0;
    for (int k = 0; k < f634; ++k) if (f635[std::size_t(k)]->f723 & 4) ++bounced;
    Actor& first = *f635[0];
    auto tint_all = [&] {                                                 // method_759
        if (!tint_targets || m.f168 <= 0) return;
        const int c = int(mfx::jar_colour(m.f168 - 1));
        for (int k = 0; k < f634; ++k) if (f635[std::size_t(k)]->f723 & 1008) target_tint(*f635[std::size_t(k)], c, 0);
    };
    if (!(first.f687 != 0 || m.f166[1] <= 0 || (f634 <= 1 && m.f166[0] > 0))) {
        if (bounced < f634) { spell_effect(a, first, &m, 1); tint_all(); }
        group = true;
    } else if (first.f687 == 1 && m.f166[2] > 0 && (f634 > 1 || m.f166[0] <= 0)) {
        if (bounced < f634) { spell_effect(a, first, &m, 2); tint_all(); }
        group = true;
    }
    int wait = 0;
    for (int k = 0; k < f634; ++k) {
        Actor& t = *f635[std::size_t(k)];
        if (t.f723 & 4) spell_effect(a, t, &t_.magic.at(21), 0);
        else if (!group && m.f166[0] > 0) {
            const int delay = wait;
            mfx::Effect* e = spell_effect(a, t, &m, 0);
            if (m.f170 & 8) { if (!e) throw JavaException("null_effect"); e->wait = wait; wait += 3; }
            if ((t.f723 & 1008) && tint_targets && m.f168 > 0) target_tint(t, int(mfx::jar_colour(m.f168 - 1)), delay);
        }
    }
}

// ---------------------------------------------------------------------------- kinds
void Battle::kind_cast(Actor& a) {                                        // method_767 (2)
    auto& r = action_row(a);
    enum { NONE, NEXT, TO_100 } out = NONE;
    switch (r[2]) {
    case 0: {
        if (a.f779 <= 0) { out = TO_100; break; }
        if (a.f778 == 1 && std::size_t(a.f779) < t_.magic.size() && t_.magic[std::size_t(a.f779)].f159[9] == 5) {
            const mdata::Magic& m = t_.magic[std::size_t(a.f779)];
            spell_targets(a, m);
            if (f636 > 0) { spell_hits(a); restore_targets(); spell_damage(a); }
            r[2] = 100;
            return;
        }
        ++r[2];
        if (!a.f800) { flash_actor(a); f611 = 6; f610 |= 2; return; }
        [[fallthrough]];
    }
    case 1: {
        if (!a.f800) tint(a);
        gfx[std::size_t(a.f684)].obj->pic.play(0);
        if (a.f778 != 2 && a.f778 != 3 && a.f778 != 4) {
            if (a.f779 <= 0) { out = NEXT; break; }
            if (std::size_t(a.f779) >= t_.magic.size()) { out = TO_100; break; }
            const mdata::Magic& m = t_.magic[std::size_t(a.f779)];
            if (!m.name.empty()) top_message_icon(m.name, m.f150 <= 3 ? m.f150 + 24 - 1 : 0);
            if (!scripting()) {
                if (!spell_allowed(a, a.f779)) { out = TO_100; break; }
                if (a.f687 == 0 && (a.f724 & 134217728) == 0) {
                    const int cost = spell_cost(a, m);
                    bool paid;
                    switch (m.f153) {
                    case 0: paid = true; break;
                    case 1: case 2: if (a.f696 >= cost) { a.f696 -= cost; paid = true; } else paid = false; break;
                    default: paid = false; break;
                    }
                    if (!paid) { r[2] = 400; return; }
                }
            } else if (a.f687 == 1 && !spell_allowed(a, a.f779)) { out = TO_100; break; }
            if (a.f804 && a.f800 && m.f150 > 0 && m.f150 < 17) { effect(3, m.f150 - 1, &a, nullptr); f610 |= 8; }   // method_635(3, ...)
            a.f738 = a.f738 * m.f157 / 100;
            if (m.f166[3] > 0) { a.f753 = 1; a.f754 = m.f166[3] - 1; a.f755 = m.f167[3]; }
            out = NEXT;
            break;
        }
        a.f780 = a.f779;                                                  // an item
        const mdata::Item* it = math_.item(a.f780);
        if (it) {
            switch (a.f778) {
            case 2: a.f779 = it->f263; if (it->f269 & 64) f609 |= 2; top_message(it->name, -1); break;
            case 3: a.f779 = it->f267; top_message(t_.magic.at(std::size_t(a.f779)).name, -1); break;
            case 4: a.f779 = it->f268; top_message(t_.magic.at(std::size_t(a.f779)).name, -1); break;
            default: break;
            }
            if (!cannot_act(a)) {
                if (!scripting() && a.f687 == 0) {
                    const int count = g_.items.at(std::size_t(g_.item_side)).at(std::size_t(a.f780));   // field_1009
                    if (count <= 0 && a.f685->equip[0] != a.f780 && a.f685->equip[1] != a.f780) { r[2] = 500; return; }
                    if (it->f266 & 16) mparty::Progression(t_, g_).add_item(a.f780, -1);   // class_20.method_888(item, -1)
                }
                if (a.f804) { gfx[std::size_t(a.f684)].obj->pic.play(8); f611 = 10; f610 |= 2; }
                out = NEXT;
                break;
            }
        }
        out = TO_100;
        break;
    }
    case 2: {
        const mdata::Magic& m = t_.magic.at(std::size_t(a.f779));
        if (m.f150 == 0 && a.f800) gfx[std::size_t(a.f684)].obj->pic.play(0);
        if (a.f778 == 2) gfx[std::size_t(a.f684)].obj->pic.play(0);
        pose(a);
        if (m.f159[10] <= 0) { push_action(a, 11); r[2] = 100; return; }
        if (!script_start(1, &a, 4, m.f159[10])) { r[2] = 100; return; }
        out = TO_100;
        break;
    }
    case 100:
        if (f609 & 131072) f578 = false;
        end_action(a);
        return;
    case 400:
        gfx[std::size_t(a.f684)].obj->pic.play(8);
        top_message(sys(269), 24);
        f610 |= 256;
        [[fallthrough]];
    case 500:
        out = TO_100;
        break;
    default:
        return;
    }
    if (out == NEXT) ++r[2];
    else if (out == TO_100) r[2] = 100;
}

void Battle::kind_spell(Actor& a) {                                       // method_763 (11)
    auto& r = action_row(a);
    if (a.f779 <= 0) { end_action(a); return; }
    const mdata::Magic& m = t_.magic.at(std::size_t(a.f779));
    switch (r[2]) {
    case 0:
        switch (m.f159[9]) {
        case 10: f609 |= 131072; push_action(a, 32); ++r[2]; return;
        case 11: push_action(a, 33); r[2] = 200; return;
        case 12:
            f611 = 10; f610 |= 2;
            for (int k = 5; k < 13; ++k) {
                Actor& o = actors[std::size_t(k)];
                if (o.f683 && (o.f721 & 128) && (o.f723 & 67108864)) { o.f694 = o.f693; revive(o); }
            }
            r[2] = 200;
            return;
        case 13:
            spell_targets(a, m);
            restore_targets();
            for (int k = 0; k < f634; ++k) { f635[std::size_t(k)]->f723 |= 1; f635[std::size_t(k)]->f758 |= 16; }
            r[2] = 200;
            return;
        default:
            ++r[2];
            break;
        }
        [[fallthrough]];
    case 1:
        spell_targets(a, m);
        if (f636 <= 0) { f611 = 8; f610 |= 2; r[2] = 100; return; }
        spell_hits(a);
        restore_targets();
        spell_damage(a);
        field_magic_end(false);
        restore_targets();
        push_action(a, 12);
        ++r[2];
        return;
    case 2:
        clear_targets();
        for (int k = 0; k < f636; ++k) {
            if ((f637[std::size_t(k)]->f723 & 4) == 0) continue;
            int j = 0;
            while (j < f634 && (f637[std::size_t(j)] == nullptr || f637[std::size_t(k)]->f684 != f635[std::size_t(j)]->f684)) ++j;
            if (j == f634) { f635[std::size_t(f634)] = f639[std::size_t(k)]; ++f634; }
        }
        if (f634 > 0) push_action(a, 12);
        r[2] = 100;
        return;
    case 100:
        sync_math(); math_.build_targets(&a); unsync_math();              // method_695
        if (m.f159[9] == 6) push_action(a, 14);
        r[2] = 200;
        return;
    case 200:
        sync_math(); math_.build_targets(nullptr); unsync_math();         // method_725(true)
        f592 = true; f593 = true;
        end_action(a);
        if (f609 & 131072) f578 = false;
        return;
    default: return;
    }
}

void Battle::kind_spell_show(Actor& a) {                                  // method_764 (12)
    auto& r = action_row(a);
    const mdata::Magic* m = a.f779 >= 0 && std::size_t(a.f779) < t_.magic.size() ? &t_.magic[std::size_t(a.f779)] : nullptr;
    switch (r[2]) {
    case 0:
        if (!m || (a.f722 & INT_MIN)) { end_action(a); return; }
        if (m->f170 & 1) { flash_fade_to(0, 0, 128, 5, false); f610 |= 16; }
        if (m->f169[0] > 0 && m->f169[1] > 0 && m->f169[2] > 0) {
            const bool hold = m->f169[1] == 2;
            const int c = int(mfx::jar_colour(m->f169[0] - 1));
            const int a0 = m->f150 == 3 ? 104 : 0, a1 = m->f150 == 3 ? 192 : 128;
            flash_fade_to(c, a0, a1, m->f169[2], hold);
            if (!hold) f610 |= 16;
        }
        if (f634 <= 0) { r[2] = 100; return; }
        ++r[2];
        return;
    case 1:
        spell_animation(*m, a, true);
        f610 |= 8;
        if (m->f170 & 256) shake_start(f538, 1, 0, 1);
        if (m->f170 & 512) shake_start(f537, 2, 0, 2);
        r[2] = 100;
        return;
    case 100: {
        auto& f = fx_->flash;
        if (m->f150 == 3) { flash_fade_to(0, 0, 128, 6, false); f[5] = 0; }
        else {
            f[0] &= -50;
            if (f[0] & 2) { f[0] |= 3; f[0] &= -13; f[3] = std::max(f[3], f[4]); f[4] = 0; f[5] = f[6]; }
        }
        f610 |= 16;
        f[0] &= -49;                                                      // method_603
        if (m->f168 > 0)
            for (int k = 0; k < f634; ++k) if (f635[std::size_t(k)]->f723 & 1) tint(*f635[std::size_t(k)]);
        if (m->f170 & 256) shake_stop(f538);
        if (m->f170 & 512) shake_stop(f537);
        ++r[2];
        return;
    }
    case 101:
        if (m->f150 != 3) fx_->flash[0] &= -64;                           // method_604
        end_action(a);
        return;
    default: return;
    }
}

void Battle::kind_scan(Actor& a) {                                        // method_768 (14)
    auto& r = action_row(a);
    if (r[2] == 0) {
        if (f634 > 0 && (f635[0]->f723 & 1)) {
            Actor& t = *f635[0];
            t.f723 |= 2048;
            top_message(t.f717 != 0 ? std::string("????" "/????") : std::to_string(t.f694) + "/" + std::to_string(t.f693), 24);
            f610 |= 256;
            r[3] = 0;
            ++r[2];
            return;
        }
        end_action(a);
    } else if (r[2] == 1) {
        const int weak = f635[0]->f709[1];
        if (weak == 0) { top_message(sys(271), 24); f610 |= 256; end_action(a); return; }
        while (r[3] <= 8) {
            if (weak & (1 << r[3])) { top_message(sys(272 + r[3]), 24); f610 |= 256; ++r[3]; return; }
            ++r[3];
        }
        end_action(a);
    }
}

}  // namespace trainman::mbattle
