#include "trainman/mfi_dispatch.hpp"
#include <iostream>
#include <limits>
using namespace trainman::doja;
void need(bool valid) { if (!valid) throw std::runtime_error("gate_contract_failed"); }
template<class F> void reject(F action) {
    bool threw = false; try { action(); } catch (const std::runtime_error&) { threw = true; } need(threw);
}
int main() {
    try {
        NoteGates gates;
        auto actions = gates.note(0, 0, 60, 80, 10);
        need(actions.size() == 1 && actions[0].on);
        need(gates.note(5, 0, 60, 120, 10).empty());
        need(gates.advance(10).empty());
        actions = gates.note(15, 0, 60, 90, 2);
        need(actions.size() == 2 && !actions[0].on && actions[0].velocity == 80 && actions[0].tick == 15);
        need(actions[1].on && actions[1].velocity == 90);
        actions = gates.advance(17); need(actions.size() == 1 && actions[0].tick == 17 && !gates.active());
        need(gates.note(17, 1, 60, 1, 0).size() == 1);
        actions = gates.advance(17); need(actions.size() == 1 && !actions[0].on);
        gates.note(18, 0, 60, 1, 10); gates.note(18, 1, 60, 2, 5);
        actions = gates.advance(30); need(actions.size() == 2 && actions[0].tick == 23 && actions[1].tick == 28);
        reject([&] { gates.advance(29); });
        reject([&] { gates.note(30, 64, 60, 1, 1); });
        reject([&] { gates.note(30, 1, 256, 1, 1); });
        reject([&] { gates.note(30, 1, 60, 128, 1); });
        reject([&] { gates.note(30, 1, 60, 1, std::numeric_limits<std::uint64_t>::max()); });
        NoteGates limited(1); limited.note(0, 0, 1, 1, 10);
        reject([&] { limited.note(0, 1, 1, 1, 1); });
        need(limited.note(0, 0, 1, 2, 5).empty());
        actions = limited.advance(5); need(actions.size() == 1 && actions[0].velocity == 1);
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
