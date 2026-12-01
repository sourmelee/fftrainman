#include "trainman/field_events.hpp"
#include <iostream>
using namespace trainman::field;
void need(bool valid) { if (!valid) throw std::runtime_error("field_event_contract_failed"); }
template<class F> void reject(F action) {
    bool threw=false; try { action(); } catch(const std::runtime_error&) { threw=true; } need(threw);
}
int main() {
    try {
        EventState state;
        state.control_flag(0,127,1); need(state.flag(0,127));
        state.control_flag(0,-1,1); need(state.flag(0,31));
        state.control_flag(0,-1,2); need(!state.flag(0,31));
        reject([&]{state.flag(0,-33);}); reject([&]{state.flag(0,128);});
        state.set_variable(2,31,-123); need(state.variable(2,31)==-123);
        reject([&]{state.variable(2,32);});
        EventFrame frame{}; frame[4]=3;
        auto effect=execute_event_command(state,{0,0,7,0,0,0x50,0},frame);
        need(effect.id==7 && effect.bank==0 && frame[12]==8 && frame[16]==1);
        execute_event_command(state,{0x32,2},frame); need(frame[12]==1 && frame[13]==2 && !frame[16]);
        reject([&]{execute_event_command(state,{0x04,0},frame);});
        EventRunner runner;
        Program script{{0,0,7,0,0,0x50,0},{4,0,0,1,0,9,0,1},{0x57}};
        need(runner.start(script) && runner.status()==EventStatus::message);
        need(!runner.state.flag(1,9) && !runner.start(script));
        runner.acknowledge(); need(runner.status()==EventStatus::complete && runner.state.flag(1,9));
        Program unknown{{4,0,0,1,0,10,0,1},{0x52,0}};
        need(!runner.start(unknown) && !runner.state.flag(1,10)); // preflight prevents partial mutation
        Program loop{{0x3f,0,0}}; need(!runner.start(loop) && runner.error()=="field_event_command_budget");
        Program wait{{0x32,2},{0x57}};
        need(runner.start(wait) && runner.status()==EventStatus::frames);
        runner.tick(); need(runner.status()==EventStatus::frames);
        runner.tick(); need(runner.status()==EventStatus::complete);
        Program bad_jump{{0x3f,0xff,0xff}}; need(!runner.start(bad_jump));
        Program bad_mode{{0,0,7,0,0,0,0}}; need(!runner.start(bad_mode));
        runner.reset(); need(!runner.state.flag(1,9) && runner.status()==EventStatus::idle);
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
