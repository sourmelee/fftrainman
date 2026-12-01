#include "trainman/field_events.hpp"
#include <iostream>
#include <sstream>
#include <limits>
using namespace trainman::field;
namespace {
bool read_line(std::istream& in, std::string& line) {
    line.clear(); char c;
    while (in.get(c)) {
        if (c=='\n') return true;
        if (line.size()==16384) throw std::runtime_error("probe_limit");
        line.push_back(c);
    }
    return !line.empty();
}
std::int32_t number(std::istream& in) {
    long long value;
    if (!(in>>value) || value<std::numeric_limits<std::int32_t>::min() ||
        value>std::numeric_limits<std::int32_t>::max()) throw std::runtime_error("invalid_probe_number");
    return std::int32_t(value);
}
std::int32_t signed_bits(std::uint32_t value) {
    return std::int32_t(value>=0x80000000u ? std::int64_t(value)-0x100000000LL : value);
}
template<class T> void array(const T& values) {
    std::cout << '['; bool first=true;
    for (auto value : values) { if (!first) std::cout << ','; first=false; std::cout << signed_bits(std::uint32_t(value)); }
    std::cout << ']';
}
}
int main() {
    try {
        std::string line; unsigned cases=0;
        while (read_line(std::cin,line)) {
            if (++cases>2048) throw std::runtime_error("probe_limit");
            std::istringstream in(line); std::string hex;
            if (!(in>>hex) || hex.empty() || hex.size()>510 || hex.size()%2) throw std::runtime_error("invalid_probe_hex");
            trainman::doja::Bytes command;
            auto digit=[](char c)->unsigned {
                if (c>='0' && c<='9') return unsigned(c-'0');
                if (c>='a' && c<='f') return unsigned(c-'a'+10);
                throw std::runtime_error("invalid_probe_hex");
            };
            for (std::size_t p=0;p<hex.size();p+=2) command.push_back(std::uint8_t(digit(hex[p])*16+digit(hex[p+1])));
            EventFrame frame; EventState state;
            for (auto& value : frame) value=number(in);
            for (auto& bank : state.variables) for (auto& value : bank) value=number(in);
            for (auto& bank : state.flags) for (auto& value : bank) value=std::uint32_t(number(in));
            for (auto& value : state.bank5_variables) value=number(in);
            state.bank5_flags=std::uint32_t(number(in));
            in>>std::ws; if (!in.eof()) throw std::runtime_error("probe_trailing_input");
            const auto effect=execute_event_command(state,command,frame);
            std::cout << "{\"frame\":"; array(frame); std::cout << ",\"variables\":[";
            for (unsigned i=0;i<5;++i) { if(i)std::cout << ','; array(state.variables[i]); }
            std::cout << "],\"flags\":[";
            for (unsigned i=0;i<5;++i) { if(i)std::cout << ','; array(state.flags[i]); }
            std::cout << "],\"bank5_variables\":"; array(state.bank5_variables);
            std::cout << ",\"bank5_flags\":" << signed_bits(state.bank5_flags)
                << ",\"effect\":[" << int(effect.kind) << ',' << effect.bank << ',' << effect.id << ','
                << effect.line << ',' << effect.argument << ',' << effect.flags << ',' << effect.position << "]}\n";
        }
        if (!cases || std::cin.bad()) throw std::runtime_error("empty_or_failed_probe_input");
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 2; }
}
