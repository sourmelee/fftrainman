// Battle layer 3 (part 1): actions and their presentation — class_16's scheduler dispatch, the
// Fight action (method_765), a monster's turn (method_770), the damage step (method_762), the
// return home (method_761), the damage display and commit blocks of method_553 case 1
// (field_592 / field_595), and the actor helpers they use. Ported from the research decompile,
// cross-checked against the original jar under FFOracle's JVM oracle (tools/trainman/
// verify_battle.py --trace); comments name the jar's methods.
#include "trainman/mobile_battle.hpp"

#include <algorithm>
#include <climits>

namespace trainman::mbattle {

// ---------------------------------------------------------------------------- Math hand-off
void Battle::sync_math() {
    math_.selected.assign(f637.begin(), f637.begin() + std::max(0, std::min(f636, 13)));
    math_.cover = f639;
    math_.targets.assign(f635.begin(), f635.begin() + std::max(0, std::min(f634, 13)));
    math_.flags = f609;
    math_.side = f539;
    math_.field_magic = f597;
    math_.speed = f605;
}
void Battle::unsync_math() {
    f634 = int(std::min<std::size_t>(math_.targets.size(), 13));
    f635.fill(nullptr);
    for (int k = 0; k < f634; ++k) f635[std::size_t(k)] = math_.targets[std::size_t(k)];
    f639 = math_.cover;
    f609 = math_.flags;
    f539 = math_.side;
    f597 = math_.field_magic;
}

// ---------------------------------------------------------------------------- action stacks
void Battle::end_action(Actor& a) {                                       // method_739
    for (int k = 0; k < 13; ++k) {
        if (f649[std::size_t(k)] != a.f684) continue;
        drop_action(a);
        if (!a.f793) { f649[std::size_t(k)] = -1; --f648; f609 &= -65537; }   // the flag: the jar build
        return;
    }
}
void Battle::clear_action(Actor& a) {                                     // method_686
    a.f772 = 0; a.f773 = 0; a.f774 = 0; a.f778 = 0; a.f779 = -1; a.f780 = -1;
    for (int k = 0; k < 4; ++k) { a.f775[std::size_t(k)] = 0; a.f776[std::size_t(k)] = 0; a.f777[std::size_t(k)] = nullptr; }
}
void Battle::reset_turn(Actor& a) {                                       // method_673
    a.f723 &= -3670017;
    a.f722 &= 1073679359;
    a.f724 &= -2114451681;
    a.f718 = 100; a.f719 = 0; a.f720 = 0; a.f812 = 0;
    clear_action(a);
    std::vector<Actor*> keep;                                             // field_646: the command queue without a
    for (int k = 0; k < 13; ++k) {
        if (f640 == f641) break;
        Actor* q = f642[std::size_t(f640)];
        f642[std::size_t(f640)] = nullptr;
        f640 = (f640 + 1) % 13;
        if (!q) break;
        if (q->f684 != a.f684) keep.push_back(q);
    }
    for (Actor* q : keep) command_queue(*q);
    keep.clear();
    for (int k = 0; k < 13; ++k) {                                        // and the ready queue
        Actor* q = ready_pop();
        if (!q) break;
        if (q->f684 != a.f684) keep.push_back(q);
    }
    for (Actor* q : keep) ready_push(*q);
}
void Battle::finish_action(Actor& a) {                                    // method_740
    a.f722 &= 1073679359;
    a.f724 &= -2114451681;
    a.f808 = true; a.f809 = false;
    a.f718 = 100; a.f719 = 0; a.f720 = 0;
    clear_action(a);
    gfx[std::size_t(a.f684)].attack = nullptr;
    end_action(a);
    if (a.f806) start_turn(a);
    pose(a);
}

// ---------------------------------------------------------------------------- effects
mfx::Effect* Battle::effect(int bank, int entry, Actor* a, Actor* t, int variant, int prio) {   // method_636
    mfx::Obj* base = a ? gfx[std::size_t(a->f684)].obj : nullptr;
    mfx::Obj* target = t ? gfx[std::size_t(t->f684)].obj : nullptr;
    return fx_->start(bank, entry, base, target, variant, prio, a ? a->f750 : -1);
}
mfx::Effect* Battle::status_effect(int entry, Actor& a) {                 // method_638
    mfx::Effect* e = effect(0, entry, &a, nullptr);
    if (f607 & 4) { if (!e) throw JavaException("null_effect"); e->eflags |= 10; }
    return e;
}
mfx::Effect* Battle::hit_effect(int entry, Actor& a) {                    // method_639 (method_635)
    mfx::Effect* e = effect(1, entry, &a, a.f777[0]);
    if (a.f687 == 1) { if (!e) throw JavaException("null_effect"); e->eflags |= 2; }
    return e;
}
mfx::Effect* Battle::number_effect(Actor& a, bool hp) {                   // method_727
    if (hp && (a.f723 & 16) == 0) return nullptr;
    if (!hp && (a.f723 & 32) == 0) return nullptr;
    int v = hp ? a.f726 : a.f728;
    int row = hp ? 16 : 32;
    if ((a.f723 & 48) == 0) return nullptr;
    mfx::Effect* e = status_effect(0, a);
    if (e && a.f687 == 1) { e->eflags |= 512; e->margin_x = 24; e->margin_y = 8; }
    if (!e) throw JavaException("null_effect");                          // var11.field_449
    if (v > 0) row += 8; else v = -v;
    int scale = 10, digits = 1;
    for (; v >= scale; ++digits) scale *= 10;
    scale /= 10;
    const int n = int(e->objs.size());
    int shift = (n << 2) - (digits << 2);
    if (f607 & 4) shift = -shift;
    for (int k = 0; k < n; ++k) {
        mfx::Obj* o = e->objs[std::size_t(k)];
        if (!o) throw JavaException("null_object");
        o->clone = true;
        if (k < digits) {
            const int d = v / scale % 10;
            o->pic.bind(0, 1);                                            // btl_system.bmp
            o->pic.set_rect(d << 3, row, 8, 8);
            o->pic.rect_locked = true;
            o->pic.ox = shift;
            scale /= 10;
        } else {
            o->pic.bind(0, -1);
        }
    }
    return e;
}
void Battle::swing(Actor& a) {                                            // method_750
    int entry = 0, variant = 0;
    if (a.f721 & 32) entry = 0;
    else if (a.f721 & 16) entry = 1;
    else {
        entry = a.f749 + 2;
        if (a.f747[std::size_t(a.f749)] != 0)
            if (const mdata::Item* it = math_.item(a.f746[std::size_t(a.f749)])) {
                entry = (it->f275[15] << 1) + a.f749 + 2;
                variant = it->f275[17];
            }
    }
    ActorGfx& g = gfx[std::size_t(a.f684)];
    // The jar reuses its target counter (var9) for the inner loop over the effect's objects.
    for (int k = 0; k < f634; ++k) {
        Actor* t = f635[std::size_t(k)];
        g.attack = effect(2, entry, &a, t, variant, prio_of(a));
        mfx::Effect* e = g.attack;
        const bool mirror = a.f687 == 0 ? (g.obj->flags & 4096) != 0 : (g.obj->flags & 4096) == 0;
        if (mirror) {
            if (!e) throw JavaException("null_effect");
            e->eflags |= 10;
            for (k = 0; k < int(e->objs.size()); ++k) if (e->objs[std::size_t(k)] == g.obj) e->lflags[std::size_t(k)] |= 4;
        }
    }
}
void Battle::impact(Actor& a, bool all) {                                 // method_751
    int entry = 0, variant = -1;
    if ((a.f721 & 48) == 0 && a.f750 != 0)
        if (const mdata::Item* it = math_.item(a.f750)) { entry = it->f275[16] - 1; variant = it->f275[17]; }
    if (entry < 0) return;
    for (int k = 0; k < f634; ++k) {
        Actor* t = f635[std::size_t(k)];
        if (!all && (t->f723 & 1008) == 0) continue;
        mfx::Effect* e;
        if (f665) e = effect(f666, f667, &a, t, f668, 7);
        else e = effect(4, entry, &a, t, variant, 7);                    // method_640
        ActorGfx& g = gfx[std::size_t(a.f684)];
        if (g.attack && fx_->live(g.attack)) { if (!e) throw JavaException("null_effect"); g.attack->chain(e); }
        if (t->f687 == 0) { if (!e) throw JavaException("null_effect"); e->eflags |= 10; }
    }
}
void Battle::flash_actor(Actor& a) {                                      // method_760
    for (int slot : gfx[std::size_t(a.f684)].obj->pic.slots)
        if (slot >= 0) mpal::fx_set(palettes, slot, 5, -1, 192, 1, -1, 1, false, 0);
}
void Battle::tint(Actor& a) {                                             // method_659
    if (!a.f683) return;
    const bool party = a.f687 == 0 || a.f800;
    a.f802 = false;
    for (int slot : gfx[std::size_t(a.f684)].obj->pic.slots) {
        if (slot < 0 || slot >= mpal::slots) continue;
        // A slot without an image (only synthetic test chapters lack the pictures; retail battles
        // load them all) has no palette: the jar's arraycopy would throw there, the port skips it.
        if (!palettes.base[std::size_t(slot)]) continue;
        mpal::base_to_current(palettes, slot);
        mpal::fx_clear(palettes, slot);
        if ((a.f721 & 128) == 0) {
            if (a.f721 & 64) mpal::tint(palettes, slot, -8355712, 48, 0, -1);
            else if (a.f722 & 2) mpal::blend(palettes, slot, -1, 64, 0, -1);
            else {
                if (a.f721 & 256) mpal::blend(palettes, slot, -16777216, 32 + 96 * a.f761[18] / 20, 0, -1);
                else if (!party && (a.f721 & -8241) != 0) {
                    int c = -1;
                    if (a.f721 & 4096) c = -8372224; else if (a.f721 & 2048) c = -16744320; else if (a.f721 & 512) c = -65536;
                    else if (a.f721 & 8) c = -8355840; else if (a.f721 & 4) c = -16777216; else if (a.f721 & 16384) c = -8388480;
                    else if (a.f721 & 3) c = -16744448;
                    if (c != -1) mpal::blend(palettes, slot, c, 64, 2, -1);
                }
                int c = -16777216;
                if (a.f722 & 67108864) c = -65281; else if (a.f724 & 4) c = -16711681; else if (a.f722 & 8) c = -256;
                else if (a.f722 & 32) c = -16711936; else if (a.f722 & 64) c = -16744448; else if (a.f722 & 128) c = -65536;
                if (c != -16777216) { mpal::fx_set(palettes, slot, 5, c, 96, 1, -1, 6, false, 0); continue; }
                c = -16777216;
                if (a.f737 > 16) c = -65536; else if (a.f737 < 16) c = -1; else if (a.f739 > 32) c = -16711681;
                else if (a.f740 < 32) c = -16711808; else if (a.f742 < 32) c = -256; else if (a.f739 < 32) c = -16744320;
                else if (a.f740 > 32) c = -16744448; else if (a.f742 > 32) c = -8355840;
                if (c != -16777216) mpal::fx_set(palettes, slot, 5, c, 160, 1, 1, 6, false, 0);
            }
        }
        mpal::show(palettes, slot);
    }
}
void Battle::release_stand(Actor& a) {                                    // method_743
    ActorGfx& g = gfx[std::size_t(a.f684)];
    if (!g.stand) return;
    if (fx_->live(g.stand)) {
        for (mfx::Obj* o : g.stand->objs) if (o && !o->actor) o->f55 = false;
        g.stand->alive = false;
        g.stand->kept = false;
        fx_->stop(g.stand);                                               // method_629
    }
    g.stand = nullptr;
}
void Battle::hide_overlay(Actor& a) {                                     // method_660
    gfx[std::size_t(a.f684)].overlay.set_flag(32);
    release_stand(a);
    a.f794 = false;
}
bool Battle::home(Actor& a, int frames, bool keep_facing) {               // method_745
    mfx::Obj& o = *gfx[std::size_t(a.f684)].obj;
    if (a.f687 == 0 && (a.f721 & 1024)) { a.f723 |= 32768; o.anchor(180, a.f814); }
    else { if (a.f687 == 0) a.f723 &= -32769; o.anchor(a.f813, a.f814); }
    const bool moved = walk_to(a, o.ax, o.ay, frames, 0);
    if (!keep_facing) {
        if ((a.f723 & 32768) == 0 && (a.f687 != 1 || (a.f721 & 1024) == 0)) o.clear_flag(16);
        else o.set_flag(16);
    }
    return moved;
}

// ---------------------------------------------------------------------------- status and death
void Battle::end_timer663(Actor& a) {                                     // method_663 (661)
    if (a.f724 & 4) { a.f724 &= -5; a.f761[21] = 0; a.f761[22] = 0; release_stand(a); a.f753 = a.f754 = a.f755 = 0; }
}
void Battle::end_timer664(Actor& a) { if (a.f724 & 8) { a.f724 &= -9; a.f761[23] = 0; a.f761[24] = 0; } }      // method_664
void Battle::end_timer665(Actor& a) { if (a.f724 & 16) { a.f724 &= -17; a.f761[25] = 0; a.f761[26] = 0; } }    // method_665
bool Battle::petrify_step(Actor& a, int step) {                           // method_729
    if ((a.f721 & 256) == 0) {
        a.f761[18] = 0;
        a.f721 |= 256;
    } else {
        a.f761[18] += step;
        if (a.f761[18] >= 20) {
            a.f721 &= -257;
            if (a.f687 == 1) kill(a, true);
            else {
                clear_status(a);                                          // method_662
                reset_turn(a);                                            // method_673
                a.f721 |= 64;                                             // stone
            }
            return true;
        }
    }
    a.f761[17] = atb_length(a) * 5 / 4;                                   // method_732(a, 17)
    return false;
}
void Battle::cancel_charge(Actor& a) {                                    // method_811 (812 .. 815)
    if (a.f722 & 51642368) { if (a.f722 & 33554432) a.f812 = 0; a.f722 &= -51642369; }
    a.f722 &= -524289;
    a.f761[19] = 0;
    if (a.f722 & 2097152) { a.f812 = 0; a.f792 = 0; a.f722 &= -2097153; release_stand(a); a.f753 = a.f754 = a.f755 = 0; }   // 812 (661)
    a.f722 &= -8388609;                                                   // 813
    a.f724 &= -257;                                                       // 814
    a.f722 &= -268435457;                                                 // 815
    a.f724 &= -1048577;
}
void Battle::clear_status(Actor& a) {                                     // method_662
    a.f768 = 0;
    cancel_charge(a);
    end_timer663(a); end_timer664(a); end_timer665(a);
    a.f721 &= -32528;
    Math::dispel(a);                                                      // method_718
    if (a.f687 == 1) a.f721 &= -49;
    a.f722 &= 4390912;
    a.f723 &= 67141632;
    a.f718 = 100; a.f719 = 0; a.f720 = 0;
    for (int k = 0; k < 44; ++k) a.f761[std::size_t(k)] = 0;
    auto_status(a);                                                       // method_819
}
void Battle::reward(Actor& a) {                                           // method_670 (+ 669)
    if (a.f687 != 1) return;
    const auto& slot = t_.monsters.at(std::size_t(a.f686)); if (!slot) throw JavaException("null_monster"); const mdata::Monster& m = *slot;
    f619 = f620 = f621 = f622 = f623 = 0;
    for (int k = 0; k < 5; ++k) {
        const Actor& p = actors[std::size_t(k)];
        if (!p.f683 || p.f687 != 0 || (p.f721 & 192) || !p.f685) continue;
        f619 += p.f685->mods[11]; f620 += p.f685->mods[10]; f621 += p.f685->mods[12];
        f622 += p.f685->mods[13]; f623 += p.f685->mods[14];
    }
    f614 = std::min(9999999, f614 + m.f483);
    f615 = std::min(9999999, f615 + m.f484);
    f616 = std::min(999, f616 + m.f485);
    const int chance = m.f492 << 8;
    if (chance > 0 && chance + chance * f622 / 100 >= math_.rand(65280)) {
        int total = 0;
        for (int k = 0; k < 2; ++k) { total += m.f493[std::size_t(k)]; if (k == 1 && f623 > 0) total += m.f493[1] * f623 / 100; }
        int r = math_.rand(total + 1);
        for (int k = 0; k < 2; ++k) {
            r -= m.f493[std::size_t(k)];
            if (k == 1 && f623 > 0) r -= m.f493[std::size_t(k)] * f623 / 100;
            if (r > 0) continue;
            const int item = m.f494[std::size_t(k)];
            if (item > 0)
                for (int j = 0; j < 10; ++j) {
                    if (j == f624) { f625[std::size_t(j)] = item; ++f626[std::size_t(j)]; ++f624; return; }
                    if (f625[std::size_t(j)] == item) { ++f626[std::size_t(j)]; return; }
                }
            return;
        }
    }
}
void Battle::vanish(Actor& a) {                                           // method_672
    if (a.f687 != 1) return;
    a.f721 |= 128;
    mfx::Picture& pic = gfx[std::size_t(a.f684)].obj->pic;
    if (!a.f800) pic.set_flag(32); else pic.play(9);
    pic.special = 0; pic.special_t = 0;                                   // method_839
    pic.atw = {0, 0, 0, 0}; pic.clear_flag(64);                           // method_837
}
void Battle::kill(Actor& a, bool hooks) {                                 // method_667
    if (a.f807) return;
    if (hooks && script_hook(3, a.f688) && (a.f724 & 512) == 0) { a.f723 |= 268435456; return; }
    if (a.f687 == 1) {
        if ((a.f723 & 262144) == 0 && (a.f724 & 524288) == 0) {
            if ((a.f721 & 128) == 0) reward(a);
            a.f724 &= -524289;
        }
        if (gfx[std::size_t(a.f684)].obj->pic.flags & 32) { end_action(a); vanish(a); }
        else if (!a.f800 && (a.f723 & 65536)) queue_action(a, 27, false);
        else if (!a.f800 && (a.f723 & 131072)) queue_action(a, 23, false);
        else if (!a.f800 && (a.f717 & 4) && (a.f723 & 262144) == 0) queue_action(a, 25, false);
        else queue_action(a, 24, false);
        --f613;
        f608 |= 16384;
    }
    a.f694 = 0;
    clear_status(a);
    a.f721 |= 128;
    if (a.f687 == 0) party_sprite(a);                                     // method_647
    reset_turn(a);
    start_turn(a);
}
void Battle::revive(Actor& a) {                                           // method_666
    a.f721 &= -129;
    if (a.f687 == 1) { ++f613; f608 |= 16384; queue_action(a, 22, false); }
    else { a.f812 = 0; queue_action(a, 16, false); }
    clear_status(a);
    low_hp(a);
    if (a.f687 == 0) party_sprite(a);
    reset_turn(a);
    start_turn(a);
}
void Battle::after_ko(Actor& a) {                                         // method_657
    if (!a.f683 || a.f687 != 0 || (a.f723 & 16384) == 0) return;
    sound_requests.push_back({7, 17});                                            // class_1.method_38(17)
    party_sprite(a);
    a.f723 &= -16385;
}
void Battle::reshape(Actor& a, int model, int palette, bool restart) {    // method_658
    if (!a.f683 || a.f687 != 1 || (a.f723 & 16384) == 0) return;
    monster_picture(a, model, palette, true);                             // method_649
    if (gfx[std::size_t(a.f684)].body[1] && gfx[std::size_t(a.f684)].body[0])
        gfx[std::size_t(a.f684)].body[1]->flags = gfx[std::size_t(a.f684)].body[0]->flags;
    if (a.f797 <= 0) queue_action(a, 21, false); else push_action(a, 21);
    a.f796[std::size_t(a.f797)][2] = restart ? 0 : 100;
    a.f723 &= -16385;
}
void Battle::field_magic_end(bool wait) {                                 // method_817
    if (f597 <= 0) return;
    const mdata::Magic& m = t_.magic.at(std::size_t(f597));
    f539[14] = m.f161;
    f539[15] = m.f159[4];
    f539[16] = m.f159[5] * f605 << 4;
    static constexpr int colours[8] = {2, 4, 5, 1, 0, 3, 25, 7};       // field_521
    for (int k = 0; k < 8; ++k) if (f539[14] & (1 << k)) background_tint(int(mfx::jar_colour(colours[k])), 128, 10, false);   // method_610
    if (wait) { f611 = 10; f610 |= 2; }
    f597 = 0;
}

// ---------------------------------------------------------------------------- case 1 blocks
bool Battle::show_damage() {                                              // field_592
    bool any = false;
    for (int k = 0; k < 13; ++k) {
        Actor& a = actors[std::size_t(k)];
        if (!a.f683 || (a.f723 & 2048)) continue;
        bool shown = false;
        if ((a.f723 & 8) && (a.f726 < 0 || a.f728 < 0) && (a.f722 & 2) == 0) {
            hide_overlay(a);
            a.f801 = true;
            mfx::Effect* e = hit_effect(a.f687 == 0 ? 0 : 1, a);
            if (gfx[std::size_t(k)].obj->flags & 4096) { if (!e) throw JavaException("null_effect"); e->eflags |= 2; }
            shown = true;
        }
        int wait = 0;
        if ((a.f723 & 536870912) == 0 && (a.f723 & 3) && (a.f721 & 192) == 0 && (a.f732 & 128) == 0 && (a.f733 & 128) == 0) {
            if (a.f723 & 16) {
                mfx::Effect* e = number_effect(a, true);
                shown = true;
                if (e) wait = e->rec.duration;
            } else if ((a.f723 & 2) || (a.f723 & 1008) == 0) {
                mfx::Effect* e = status_effect(1, a);                     // miss
                if (e && a.f687 == 1) { e->eflags |= 512; e->margin_x = 24; e->margin_y = 8; }
                if (!e || e->objs.empty() || !e->objs[0]) throw JavaException("null_object");
                e->objs[0]->clone = true;
                e->objs[0]->pic.bind(0, 1);
                shown = true;
            }
            if (a.f723 & 32) {
                mfx::Effect* e = number_effect(a, false);
                shown = true;
                if (e) { e->wait = wait; wait += e->wait; }
            }
        }
        if ((a.f723 & 536870912) == 0 && (a.f723 & 1073741824)) {
            mfx::Effect* e = status_effect(2, a);
            if (e && a.f687 == 1) { e->eflags |= 512; e->margin_x = 24; e->margin_y = 8; }
            if (!e) throw JavaException("null_effect");
            for (mfx::Obj* o : e->objs) { if (!o) throw JavaException("null_object"); o->clone = true; o->pic.bind(0, 1); }
            e->wait = wait;
            shown = true;
        }
        if (shown && a.f793) any = true;
    }
    for (Actor& a : actors) {
        if (!a.f683) continue;
        if (a.f723 & 3) {
            a.f727 += a.f726; a.f729 += a.f728; a.f731 |= a.f730; a.f733 |= a.f732;
            a.f726 = a.f728 = a.f730 = a.f732 = 0;
            a.f723 &= -1610616832;
            a.f723 |= 1024;
            if ((f609 & 3) == 0 && (a.f723 & 1026)) a.f723 |= 8388608;
        }
        if (a.f724 & INT_MIN) { a.f722 &= -524289; a.f724 &= INT_MAX; a.f761[19] = 0; }
        if (a.f724 & 1048576) { a.f722 &= -268435457; a.f724 &= -1048577; a.f724 &= -1048577; }   // method_815
    }
    f609 &= -3;
    if (any) f610 |= 8;
    f592 = false;
    f594 = false;
    return f593 && any;
}

bool Battle::apply_damage() {                                             // field_595
    const int saved = f647;
    bool any = false;
    for (int k = 0; k < 13; ++k) {
        Actor& a = actors[std::size_t(k)];
        // The jar build sends an absent actor or one without bit 10 straight to the clearing
        // tail below (the research decompile's structure skips it).
        if (a.f683 && (a.f723 & 1024) != 0) {
            a.f801 = false;
            pose(a);
            const int before = a.f721;
            bool acted = false;
            a.f727 += a.f726; a.f729 += a.f728; a.f731 |= a.f730; a.f733 |= a.f732;
            a.f726 = a.f728 = a.f730 = a.f732 = 0;
            bool result;
            if (a.f723 & 65536) {
                kill(a, true);
                pose(a);
                result = true;
            } else {
                result = false;
                bool done = false;
                if (a.f727 != 0) {
                    a.f694 += a.f727;
                    if (a.f810) { a.f694 = a.f811; a.f811 = 0; }
                    a.f810 = false;
                    if (a.f727 < 0) { a.f758 |= 512; ++a.f760; if (a.f694 <= 0) a.f694 = 0; }
                    else if (a.f694 > a.f693) a.f694 = a.f693;
                }
                if (a.f729 != 0) {
                    a.f696 += a.f729;
                    if (a.f696 < 0) a.f696 = 0; else if (a.f696 > a.f695) a.f696 = a.f695;
                }
                if (a.f731 != 0) {
                    const int cure = a.f721 & a.f731;
                    if ((cure & 128) == 0) {
                        int b;
                        if ((b = cure & 64)) a.f721 &= ~(b | 256);
                        if ((b = cure & 320)) a.f721 &= ~b;
                        if ((b = cure & 24588)) a.f721 &= ~b;
                        if ((b = cure & 1536)) { a.f721 &= ~b; reset_turn(a); }
                        if (cure & 3) a.f721 &= -4;
                        if ((b = cure & 4096)) { a.f721 &= ~b; a.f761[5] = 0; a.f761[31] = 0; reset_turn(a); }
                        if ((b = cure & 2048)) { a.f721 &= ~b; a.f761[32] = 0; a.f761[33] = 0; reset_turn(a); }
                        if ((b = cure & 48)) { a.f721 &= ~b; a.f723 |= 16384; }
                    } else {
                        if ((a.f723 & INT_MIN) == 0 && a.f687 != 1)
                            a.f694 += std::max(a.f693 / 16 + math_.rand(std::max(0, a.f693 / 16)), 1);
                        else a.f694 = a.f693;
                        if (a.f694 > a.f693) a.f694 = a.f693;
                    }
                }
                if (a.f733 != 0 && (a.f721 & 192) == 0 && a.f694 > 0) {
                    bool stop = false;
                    if (a.f733 & 128) a.f694 = 0;
                    else if (a.f733 & 64) {
                        if (a.f687 == 1) a.f694 = 0;
                        else { clear_status(a); reset_turn(a); a.f721 |= 64; }
                    } else if ((a.f733 & 256) && [&] {                       // method_729
                                   if ((a.f721 & 256) == 0) { a.f761[18] = 0; a.f721 |= 256; }
                                   else {
                                       a.f761[18] += 5;
                                       if (a.f761[18] >= 20) {
                                           a.f721 &= -257;
                                           if (a.f687 == 1) kill(a, true);
                                           else { clear_status(a); reset_turn(a); a.f721 |= 64; }
                                           return true;
                                       }
                                   }
                                   a.f761[17] = atb_length(a) * 5 / 4;      // method_732(a, 17)
                                   return false;
                               }()) {
                        if (a.f687 == 1) { a.f694 = 0; stop = true; }
                    } else {
                        int b;
                        if ((b = a.f733 & 24588)) {
                            a.f721 |= b;
                            if (b & 8) { if (a.f722 & 2097152) { a.f812 = 0; a.f792 = 0; a.f722 &= -2097153; release_stand(a); a.f753 = a.f754 = a.f755 = 0; }
                                         a.f722 &= -268435457; a.f724 &= -1048577; }   // 812, 815
                        }
                        if ((b = a.f733 & 1536)) {
                            a.f721 |= b;
                            cancel_charge(a);                                 // method_811
                            int self = a.f789 == &a ? 1 : 0;
                            if (b & 1024) a.f761[34] = self + 8 + math_.rand(3) - 1;
                            else if (b & 512) a.f761[35] = self + 8;
                            const bool chosen = (a.f723 & 3670016) != 0;      // asked before the turn is taken back
                            reset_turn(a);
                            if (chosen) auto_command(a);
                        }
                        if (a.f733 & 3) {
                            a.f721 |= a.f733 & 3;
                            if (a.f721 & 2) a.f721 &= -2;
                            a.f761[10] = atb_length(a) * 5 / 4;               // method_732(a, 10)
                        }
                        if ((b = a.f733 & 6144)) {
                            cancel_charge(a);                                 // method_811
                            if (b & 4096) { a.f761[5] = atb_length(a) / 4; a.f761[31] = -25600; }
                            if (b & 2048) { a.f761[32] = atb_length(a) / 4; a.f761[33] = -25600; }
                            a.f721 |= b;
                            reset_turn(a);
                        }
                        if ((b = a.f733 & 48)) {
                            a.f721 ^= b;
                            a.f723 |= 16384;
                            if (a.f721 & 32) { if (a.f722 & 2097152) { a.f812 = 0; a.f792 = 0; a.f722 &= -2097153; release_stand(a); a.f753 = a.f754 = a.f755 = 0; }
                                               a.f722 &= -268435457; a.f724 &= -1048577; }
                        }
                    }
                    if (stop) { result = true; done = true; }
                }
                if (!done) {
                    if (before & 128) {
                        if (a.f694 > 0) { revive(a); result = true; }
                    } else if (before & 64) {
                        if ((a.f721 & 64) == 0) {
                            a.f812 = 0;
                            start_turn(a);
                            low_hp(a);
                            queue_action(a, 16, false);
                            if ((a.f723 & 16384) && a.f687 == 0) after_ko(a);
                            result = true;
                        }
                    } else {
                        low_hp(a);
                        if (a.f694 <= 0) { kill(a, true); acted = true; }
                        else if (a.f723 & 16384) {
                            if (a.f687 == 0) {
                                after_ko(a);
                                if (a.f721 & 48) cancel_charge(a);            // method_811
                                acted = true;
                            } else if (a.f687 == 1) {
                                int model = 0, palette = 0;
                                const int shape = a.f721 & 48;
                                if (a.f722 & 65536) model = 66;
                                else if (shape & 32) model = 82;
                                else if (shape & 16) model = 83;
                                else { const auto& slot = t_.monsters.at(std::size_t(a.f686)); if (!slot) throw JavaException("null_monster"); const mdata::Monster& m = *slot; model = m.f495; palette = m.f496; }
                                reshape(a, model, palette, true);
                                if (a.f793 && !a.f795) { a.f795 = true; ++f541; }   // method_737
                                acted = true;
                            }
                        }
                        for (int s = 0; s < 18; ++s)
                            if (a.f734 & (1 << s)) apply_timed(a, s, a.f735[std::size_t(s)]);
                        auto_status(a);                                       // method_819
                        if (a.f723 & 4096) {
                            if (--a.f761[30] <= 0) a.f761[28] = 0;
                            a.f723 &= -4097;
                        }
                        if (a.f736 > 0) {
                            const mdata::Magic& m = t_.magic.at(std::size_t(a.f736));
                            if (m.f159[1] >= 5 && m.f159[1] <= 8) a.f761[28] = 1 + (m.f159[1] - 5);
                            a.f761[29] = m.f161;
                            a.f761[30] = m.f159[4];
                            a.f722 |= 4194304;
                        }
                        if (!a.f793) {
                            if ((a.f721 & 192) == 0) queue_action(a, 16, true);
                            else pose(a);
                            acted = true;
                        }
                        result = acted;
                    }
                }
            }
            if (result) any = true;
        }
        a.f725 = a.f726 = a.f727 = a.f728 = a.f729 = a.f730 = a.f731 = a.f732 = a.f733 = a.f734 = 0;
        if (k < 18) a.f735[std::size_t(k)] = 0;                           // the jar clears field_735[actor index]
        a.f736 = 0;
        a.f723 &= 1610412032;
    }
    field_status();                                                       // method_816
    field_magic_end(true);                                                // method_817
    f647 = saved;
    if (any && f596) f610 |= 8;
    f595 = false;
    return any;
}

// ---------------------------------------------------------------------------- the actions
void Battle::act(Actor& a) {
    auto& row = action_row(a);
    if (row[0] >= 0 && row[0] < 64) ++kinds_run[std::size_t(row[0])];
    switch (row[0]) {
    case 0:
        end_action(a);
        start_turn(a);
        a.f812 = 0;
        pose(a);
        break;
    case 1: kind_fight(a); break;
    case 2: kind_cast(a); break;
    case 11: kind_spell(a); break;
    case 12: kind_spell_show(a); break;
    case 14: kind_scan(a); break;
    case 13: kind_cover(a); break;
    case 21: kind_transform(a); break;
    case 22: kind_appear(a); break;
    case 23:
        top_message(sys(270), 24);
        f610 |= 256;
        queue_action(a, (a.f717 & 4) ? 25 : 24, false);                  // method_735
        break;
    case 29: kind_revive_all(a); break;
    case 32: kind_self_destruct(a); break;
    case 33: kind_pass_on(a); break;
    case 3:
        gfx[std::size_t(a.f684)].obj->pic.play(1);
        f611 = 2; f610 |= 2;                                              // method_644(2)
        a.f722 |= 1048576;
        end_action(a);
        break;
    case 4:
        if ((a.f721 & 1216) == 0 && (a.f722 & 134144) == 0) {
            a.f716 = (a.f716 + 1) & 1;
            if (a.f687 != 1) a.f813 = a.f716 == 0 ? 200 : 220;           // method_656
            home(a, 3, false);
            f610 |= 4;
            end_action(a);
        }
        break;
    case 5: case 6: case 7: case 8: case 9: case 19: case 20: case 28: case 30: case 31:
        break;
    case 10: kind_party(a); break;
    case 15:
        top_message(sys(268), 24);
        f610 |= 256;
        end_action(a);
        break;
    case 16: kind_return(a); break;
    case 17: kind_damage(a); break;
    case 18: kind_monster(a); break;
    case 24: {                                                            // method_773: defeated (red fade out)
        auto& r = action_row(a);
        mfx::Picture& pic = gfx[std::size_t(a.f684)].obj->pic;
        switch (r[2]) {
        case 0:
            if (a.f800) { r[2] = 100; break; }
            for (int slot : pic.slots) if (slot >= 0) mpal::fx_set(palettes, slot, 2, -65536, 192, 0, -1, 8, false, 0);
            f611 = 3; f610 |= 2;                                          // method_644(3)
            if (a.f723 & 262144) { sound_requests.push_back({7, 11}); a.f723 &= -262145; } else sound_requests.push_back({7, 14});
            ++r[2];
            break;
        case 1: pic.tween_alpha(255, 0, 8); r[2] = 100; break;
        case 2: if (pic.flags & 128) { r[2] = 100; break; } [[fallthrough]];
        case 100: end_action(a); vanish(a); break;
        default: break;
        }
        break;
    }
    case 25: {                                                            // method_774: defeated (sinking)
        auto& r = action_row(a);
        mfx::Picture& pic = gfx[std::size_t(a.f684)].obj->pic;
        if (r[2] == 0) {
            r[3] = pic.rh / 2;
            for (int slot : pic.slots) if (slot >= 0) mpal::fx_set(palettes, slot, 2, -65536, 192, 0, -1, r[3], false, 0);
            pic.tween_alpha(255, 0, r[3]);
            pic.special = 4; pic.special_t = 0;                           // method_838(4)
            sound_requests.push_back({7, 15});
            ++r[2];
        } else if (r[2] == 1) {
            if (--r[3] <= 0) { sound_requests.push_back({7, 0}); end_action(a); vanish(a); }
        }
        break;
    }
    case 27: {                                                            // method_775: defeated (darkening)
        auto& r = action_row(a);
        mfx::Picture& pic = gfx[std::size_t(a.f684)].obj->pic;
        if (r[2] == 0) {
            for (int slot : pic.slots) if (slot >= 0) mpal::fx_set(palettes, slot, 1, -16777216, 160, 0, -1, 20, false, 0);
            pic.special = 1; pic.special_t = 0;
            pic.tween_alpha(255, 0, 20);
            sound_requests.push_back({7, 45});
            ++r[2];
        } else if (r[2] == 1) {
            if (pic.special_t >= 20) { end_action(a); vanish(a); }
        }
        break;
    }
    case 26:
        end_action(a);
        reward(a);
        vanish(a);
        break;
    default: {
        if (row[0] < 0 || row[0] > 33) break;
        static const char* names[34] = {"", "", "magic action", "", "", "", "", "", "", "", "party action", "action 11",
                                        "action 12", "cover", "action 14", "", "", "", "", "", "", "transform", "appear",
                                        "flee", "defeat", "defeat (fade)", "", "defeat (script)", "", "action 29", "",
                                        "", "action 32", "action 33"};
        unported(names[row[0]]);
        stop_ = Stop::action;
        ready_ = a.f684;
        break;
    }
    }
}

void Battle::kind_monster(Actor& a) {                                     // method_770
    auto& row = action_row(a);
    switch (row[2]) {
    case 0:
        push_action(a, f671);
        ++row[2];
        return;
    case 1:
        if (action_index(a) >= 0) {
            auto& r = action_row(a);
            r.fill(0);
            r[0] = 17;
        }
        return;
    default: return;
    }
}

void Battle::kind_damage(Actor& a) {                                      // method_762
    auto& row = action_row(a);
    switch (row[2]) {
    case 0:
        ++row[2];
        sync_math(); math_.build_targets(nullptr); unsync_math();           // method_725(true): method_695(null)
        f592 = true; f593 = true;
        return;
    case 1:
        ++row[2];
        f610 |= 8;
        f595 = true; f596 = true;                                         // method_728(true)
        return;
    case 2:
        ++row[2];
        if (a.f804 && a.f805 && home(a, -1, false)) { f610 |= 4; return; }
        [[fallthrough]];
    case 3:
        f578 = false;
        finish_action(a);
        return;
    default: return;
    }
}

void Battle::kind_return(Actor& a) {                                      // method_761
    auto& row = action_row(a);
    switch (row[2]) {
    case 0:
        ++row[2];
        if (home(a, -1, true)) { f610 |= 4; return; }
        [[fallthrough]];
    case 1:
        end_action(a);
        pose(a);
        return;
    default: return;
    }
}

void Battle::kind_fight(Actor& a) {                                       // method_765
    auto& r = action_row(a);
    bool tail = false;
    switch (r[2]) {
    case 0:
        ++r[2];
        if (!a.f800) { flash_actor(a); f611 = 6; f610 |= 2; return; }
        break;
    case 1: break;
    case 2:
        fx_->flash[0] &= -49;                                             // method_603(field_534)
        ++r[2];
        [[fallthrough]];
    case 3:
        if ((a.f723 & 134217728) == 0 && a.f725 != 0) {
            while (r[4] < 15) {
                const int bit = 1 << r[4];
                if (a.f725 & bit) {
                    const std::string s = sys(299 + r[4]);
                    if (!s.empty()) { top_message(s, 24); f610 |= 256; }
                    if (bit & 192) { r[2] = 5; return; }
                    ++r[4];
                    return;
                }
                ++r[4];
            }
            a.f725 = 0;
        }
        ++r[2];
        [[fallthrough]];
    case 4:
        if (r[5] >= 0 && a.f800) {
            Actor& t = actors.at(std::size_t(r[5]));
            if (t.f793 && !t.f795) { t.f795 = true; ++f541; }             // method_737
            r[5] = -1;
            return;
        }
        ++r[2];
        [[fallthrough]];
    case 5:
        tail = true;
        break;
    case 500:
        f610 |= 8;
        if (r[5] >= 0 && a.f800) {
            Actor& t = actors.at(std::size_t(r[5]));
            if (t.f793 && !t.f795) { t.f795 = true; ++f541; }
            r[5] = -1;
        }
        ++r[2];
        return;
    case 501: {                                                           // the counter-attack
        Actor& c = *f637[0];
        c.f724 |= 268435456;
        top_message(bem(c.f761[41]), -1);
        c.f723 &= -8388609;
        gfx[std::size_t(c.f684)].obj->pic.prio = prio_of(c);
        mfx::Obj& o = *gfx[std::size_t(c.f684)].obj;                      // method_746(c, -1)
        if (c.f687 == 0) o.anchor((c.f723 & 32768) ? 200 : 180, c.f814); else o.anchor(c.f813, c.f814);
        walk_to(c, o.ax, o.ay, -1, -1);
        f610 |= 4;
        c.f723 |= 16777216;
        f609 |= 512;
        c.f772 = 1;
        c.f776[0] = a.f687 == 1 ? 4 : 0;
        c.f777[0] = &a;
        c.f773 = 0; c.f774 = 1; c.f778 = 0;
        queue_action(c, 10, false);
        end_action(a);
        return;
    }
    default: return;
    }

    if (!tail) {
        if (!a.f800) tint(a);
        r[4] = 0;
        r[5] = -1;
        if (r[3] == 0) build_targets(a.f776[std::size_t(a.f773)], &a, a.f777[std::size_t(a.f773)], 0);
        if (f636 <= 0) { end_action(a); return; }
        math_.select_hand(&a, r[3]);                                      // method_749
        if ((a.f723 & 134217728) == 0) {                                  // a party member steps in front (cover)
            Actor* first = f637[0];
            f638 = 0; f639.fill(nullptr);                                 // method_689
            bool cover = false;
            if ((first->f722 & 536870912) && !(a.f687 == 0 || first->f687 != 0 || (first->f721 & 192) || (first->f722 & 3072))) {
                for (int k = 0; k < 5; ++k) {
                    Actor& p = actors[std::size_t(k)];
                    if (!p.f683 || p.f684 == a.f684 || p.f684 == first->f684 || (p.f721 & 7920) || (p.f722 & 3074) || !p.f685) continue;
                    if (math_.rand(100) < p.f685->mods[2]) {
                        bool free = true;
                        for (int j = 0; j < f636; ++j) if (&p == f637[std::size_t(j)]) { free = false; break; }
                        if (free) {
                            if (!f639[0]) { f639[0] = &p; ++f638; }
                            else if (f639[0]->f694 < p.f694) f639[0] = &p;
                        }
                    }
                }
                cover = f638 > 0;
            }
            if (cover) {
                const int keep = f647;
                f639[0]->f787 = &a;
                f639[0]->f788 = f637[0];
                f637[0] = f639[0];
                queue_action(*f637[0], 13, false);
                if (!a.f800) { Actor& t = *f637[0]; if (t.f793 && !t.f795) { t.f795 = true; ++f541; } }
                else { f647 = keep; r[5] = f637[0]->f684; }
            }
        }
        Actor* t0 = f637[0];
        if (f636 == 1 && (t0->f724 & 256) && (t0->f721 & 32) == 0 && a.f687 != t0->f687 && (f609 & 512) == 0 &&
            (t0->f723 & 16777216) == 0) {
            t0->f724 |= 268435456;
            if (math_.rand(100) <= t0->f761[27]) {                        // the target evades and counters
                top_message(bem(t0->f761[41]), -1);
                gfx[std::size_t(a.f684)].obj->pic.play(0);
                f634 = 1;
                f635[0] = t0;
                if (a.f800) swing(a);
                impact(a, true);
                gfx[std::size_t(t0->f684)].obj->pic.prio = 7;
                hit_effect(21, *t0);
                f610 |= 8;
                r[2] = 500;
                return;
            }
        }
        const int h1 = a.f747[1], h0 = a.f747[0];
        if ((a.f721 & 48) == 0 && (a.f724 & 2048) && (a.f723 & 150994944) == 0) {   // a critical hit
            const int chance = ((h1 != 0 || h0 != 0) && (h1 == 0 || h0 != 0)) ? 5 : 3;
            if (math_.rand(99) < chance) {
                a.f722 |= 8192;
                a.f724 |= 1024;
                fx_->flash[0] |= 48; fx_->flash[7] = int(mfx::jar_colour(0)); fx_->flash[8] = fx_->flash[9] = 3; fx_->flash[10] = 2;   // method_600
            }
        }
        gfx[std::size_t(a.f684)].obj->pic.play(0);
        sync_math(); math_.normal_attack(a, false); unsync_math();        // method_711
        if (a.f800) swing(a);
        impact(a, false);
        f610 |= 8;
        a.f724 &= -1025;
        ++r[3];
        ++r[2];
        return;
    }
    // the end (method_725(true), then repeat for a second hand or finish)
    sync_math(); math_.build_targets(nullptr); unsync_math();
    f592 = true; f593 = true;
    Actor* t = f636 > 0 ? f637[0] : nullptr;
    if (f636 == 1 && t && (t->f724 & 256) && (t->f721 & 32) == 0 && a.f687 != t->f687 && (f609 & 512) == 0 &&
        (t->f723 & 16777216) == 0 && (t->f694 + t->f726 > 0 || (t->f732 & 7904) == 0))
        r[2] = 500;
    else if (a.f744 && r[3] <= 1) r[2] = 0;
    else end_action(a);
}

}  // namespace trainman::mbattle
