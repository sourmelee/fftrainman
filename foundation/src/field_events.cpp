#include "trainman/field_events.hpp"
#include <stdexcept>

namespace trainman::field {
namespace {
[[noreturn]] void reject(const char* reason) { throw std::runtime_error(reason); }
template<class T> auto& indexed(T& values, int index) {
    if (index < 0 || std::size_t(index) >= values.size()) reject("field_event_index");
    return values[std::size_t(index)];
}
int s16(const doja::Bytes& b, std::size_t p) {
    unsigned value = unsigned(b[p]) * 256 + b[p+1];
    return value >= 32768 ? int(value)-65536 : int(value);
}
std::int32_t signed_bits(std::uint32_t value) {
    return std::int32_t(value >= 0x80000000u ? std::int64_t(value)-0x100000000LL : value);
}
std::int32_t s32(const doja::Bytes& b, std::size_t p) {
    std::uint32_t value=0;
    for (unsigned i=0;i<4;++i) value=value*256+b[p+i];
    return signed_bits(value);
}
int indirect(const EventState& s, bool on, int value) { return on ? s.variable(2,value) : value; }
std::int32_t reference(const EventState& s, int target, int p2, int bank, int value) {
    (void)p2;
    switch (target) {
    case 0: if (value<0 || value>9) reject("field_event_constant"); return value;
    case 1: return s.flag(bank,value) ? 1 : 0;
    case 2: return value!=0 ? 1 : 0;
    case 3: return s.variable(bank,value);
    case 9: case 10: return value;
    default: reject("unsupported_field_reference");
    }
}
bool compare(std::int32_t a, int op, std::int32_t b) {
    switch (op) {
    case 0: return a==b; case 1: return a!=b; case 2: return a>b;
    case 3: return a<b; case 4: return a>=b; case 5: return a<=b;
    case 6: return (a&b)!=0; case 7: return (a|b)!=0; case 8: return (a^b)!=0;
    default: return false;
    }
}
}
std::int32_t EventState::variable(int bank, int index) const {
    if (bank>=0 && bank<5) return indexed(variables[bank],index);
    if (bank==5 && index>=0 && index<2) return bank5_variables[index];
    return 0;
}
void EventState::set_variable(int bank, int index, std::int32_t value) {
    if (bank>=0 && bank<5) indexed(variables[bank],index)=value;
    else if (bank==5 && index>=0 && index<2) bank5_variables[index]=value;
    else if (bank==5 && home_page>=0 && index==2) turn_page(value<0 || value>=255 ? home_page : value);
    else if (bank==5 && home_page>=0 && index==3) other_chapter=value;
}
void EventState::turn_page(int to) {
    if (page>=0 && page!=to) pages[page]={variables[1],variables[4],flags[1],flags[3],flags[4]};
    if (page>=0 && page!=to) {
        Page p;
        if (const auto it=pages.find(to); it!=pages.end()) { p=it->second; pages.erase(it); }
        variables[1]=p.v1; variables[4]=p.v4; flags[1]=p.f1; flags[3]=p.f3; flags[4]=p.f4;
    }
    page=to;
}
bool EventState::flag(int bank, int index) const {
    std::uint32_t word=0;
    if (bank>=0 && bank<5) word=indexed(flags[bank],index/32);
    else if (bank==5) word=bank5_flags;
    return (word >> (unsigned(index%32)&31u) & 1u)!=0;
}
void EventState::control_flag(int bank, int index, int control) {
    if (control<0 || control>2) return;
    const auto bit=std::uint32_t(1) << (unsigned(index%32)&31u);
    std::uint32_t* word=nullptr;
    if (bank>=0 && bank<5) word=&indexed(flags[bank],index/32);
    else if (bank==5) word=&bank5_flags;
    if (!word) return;
    if (control==0) *word &= ~bit;
    else if (control==1) *word |= bit;
    else *word ^= bit;
}
void validate_event_command(const doja::Bytes& command) {
    if (command.empty() || command.size()>255) reject("invalid_field_command");
    std::size_t expected=0;
    switch (command[0]) {
    case 0x00: expected=7; break;
    case 0x04: expected=8; break;
    case 0x32: expected=2; break;
    case 0x36: expected=4; break;
    case 0x3d: expected=26; break;
    case 0x3f: expected=3; break;
    case 0x57: expected=1; break;
    case 0x6b: if (command.size()<3) reject("invalid_field_command"); expected=3+6*command[2]; break;
    default: reject("unsupported_field_opcode");
    }
    if (command.size()!=expected) reject("invalid_field_command");
}
EventEffect execute_event_command(EventState& state, const doja::Bytes& command, EventFrame& frame) {
    validate_event_command(command);
    EventEffect effect;
    switch (command[0]) {
    case 0x00:
        effect.kind=EventEffect::Kind::message;
        effect.bank=(command[5]&16) ? 0 : 1; effect.id=s16(command,1);
        effect.line=command[3]; effect.argument=command[4]; effect.flags=command[5]; effect.position=command[6];
        if (command[5]&64) {
            frame[11]=1; frame[12]=8; frame[13]=0;
            frame[14]=1; frame[15]=0x20100; frame[16]=1;
        }
        break;
    case 0x04: {
        int values[3];
        for (unsigned i=0;i<3;++i) values[i]=indirect(state,(command[1]&(1u<<i))!=0,s16(command,2+2*i));
        state.control_flag(values[0],values[1],values[2]); break;
    }
    case 0x32:
        frame[11]=1; frame[12]=1; frame[13]=command[1];
        frame[14]=1; frame[15]=0x20100; frame[16]=0; break;
    case 0x36:
        effect.kind=EventEffect::Kind::sound; effect.id=indirect(state,command[1]!=0,s16(command,2)); break;
    case 0x3d: {
        int refs[2][4]; unsigned bit=0;
        std::size_t pos=2;
        for (unsigned r=0;r<2;++r) {
            ++pos; refs[r][0]=command[pos++]; // First byte is a reference annotation, not a value.
            for (unsigned i=1;i<4;++i) {
                const int value=i==3 ? s32(command,pos) : s16(command,pos);
                refs[r][i]=indirect(state,(command[1]&(1u<<bit++))!=0,value);
                pos+=i==3 ? 4 : 2;
            }
        }
        const auto left=reference(state,refs[0][0],refs[0][1],refs[0][2],refs[0][3]);
        const auto right=reference(state,refs[1][0],refs[1][1],refs[1][2],refs[1][3]);
        const int cmp=indirect(state,(command[1]&(1u<<6))!=0,s16(command,22));
        if (!compare(left,cmp,right)) { frame[4]=0; frame[5]=0; frame[6]=s16(command,24); }
        break;
    }
    case 0x3f: frame[4]=1; frame[5]=s16(command,1); frame[6]=0; break;
    case 0x57: frame[4]=4; frame[5]=frame[6]=0; break;
    case 0x6b: {
        EventState updated=state;
        for (unsigned i=0;i<command[2];++i) updated.set_variable(command[1],s16(command,3+6*i),s32(command,5+6*i));
        state=std::move(updated); break;
    }
    }
    return effect;
}
void EventRunner::reset() {
    state=EventState{}; program_=nullptr; status_=EventStatus::idle;
    message_={}; error_.clear(); pc_=commands_=sound_requests_=remaining_=0;
}
bool EventRunner::start(const Program& program) {
    if (status_==EventStatus::message || status_==EventStatus::frames) return false;
    program_=nullptr; error_.clear(); pc_=commands_=remaining_=0;
    try {
        if (program.empty() || program.size()>1024) reject("invalid_field_program");
        for (const auto& command : program) {
            validate_event_command(command);
            // This runner presents discrete, acknowledged messages only.
            if (command[0]==0 && (!(command[5]&64) || (command[5]&4) || command[3] || command[4] ||
                s16(command,1)<0 || command[6]>8))
                reject("unsupported_field_message_mode");
            if (command[0]==0x3f && (s16(command,1)<0 || std::size_t(s16(command,1))>program.size())) reject("field_event_jump");
            if (command[0]==0x3d && (s16(command,24)<0 || std::size_t(s16(command,24))>program.size())) reject("field_event_jump");
        }
        program_=&program; run();
    } catch (const std::exception& e) { error_=e.what(); status_=EventStatus::blocked; }
    return status_!=EventStatus::blocked;
}
void EventRunner::run() {
    try {
        while (program_ && pc_<program_->size()) {
            if (++commands_>4096) reject("field_event_command_budget");
            EventFrame frame{}; frame[0]=frame[1]=-1; frame[4]=3;
            const auto effect=execute_event_command(state,(*program_)[pc_],frame);
            if (frame[4]==0) pc_=std::size_t(frame[6]);
            else if (frame[4]==1) pc_=std::size_t(frame[5]);
            else if (frame[4]==4) pc_=program_->size();
            else ++pc_;
            if (effect.kind==EventEffect::Kind::sound) ++sound_requests_; // Intentionally silent.
            if (frame[11] && frame[12]==8) { message_=effect; status_=EventStatus::message; return; }
            if (frame[11] && frame[12]==1) { remaining_=unsigned(frame[13]); status_=EventStatus::frames; return; }
        }
        status_=EventStatus::complete;
    } catch (const std::exception& e) { error_=e.what(); status_=EventStatus::blocked; }
}
void EventRunner::acknowledge() { if (status_==EventStatus::message) run(); }
void EventRunner::tick() {
    if (status_==EventStatus::frames && (!remaining_ || !--remaining_)) run();
}
} // namespace trainman::field
