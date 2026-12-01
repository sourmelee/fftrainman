#include "trainman/field.hpp"
#include <iostream>
using namespace trainman;
void need(bool valid) { if (!valid) throw std::runtime_error("field_contract_failed"); }
template<class F> void reject(F action) {
    bool threw = false; try { action(); } catch (const std::runtime_error&) { threw = true; } need(threw);
}
void word(doja::Bytes& b, unsigned v) { for (unsigned i=0;i<4;++i) b.push_back(std::uint8_t(v >> (8*i))); }
void surface(doja::Bytes& b, unsigned w, unsigned h) { word(b,w); word(b,h); b.resize(b.size()+w*h*4); }
doja::Bytes bundle(const doja::Bytes& body) {
    doja::Bytes b{'F','T','F','I','E','L','D','1'}; word(b,doja::crc32(body)); b.insert(b.end(),body.begin(),body.end()); return b;
}
int main() {
    try {
        field::Scene scene; scene.width=scene.height=3; scene.spawn_x=scene.spawn_y=1;
        scene.masks=std::vector<std::uint8_t>(9,15); scene.masks[0]=0;
        field::Walker walker(scene);
        need(walker.move(field::Direction::up)); need(!walker.move(field::Direction::right));
        walker.tick(); need(walker.y()==1 && walker.pixel_y()==28);
        walker.tick(); walker.tick(); walker.tick(); need(walker.y()==0 && walker.steps()==1);
        need(!walker.move(field::Direction::up) && walker.blocked()==1);
        need(!walker.move(field::Direction::left) && walker.blocked()==2);
        walker.reset(); scene.masks[5]=0;
        need(!walker.move(field::Direction::right)); // blocked target
        scene.masks[5]=15; scene.masks[4]=7;
        need(!walker.move(field::Direction::right)); // blocked source edge
        scene.masks[4]=15; scene.masks[5]=11;
        need(!walker.move(field::Direction::right)); // target rejects entry from left
        scene.masks[5]=15; scene.objects.push_back({2,1,{}});
        need(!walker.move(field::Direction::right) && walker.object_ahead()==0);
        walker.reset(); need(walker.object_ahead()==-1 && walker.steps()==0 && walker.blocked()==0);
        reject([&]{ walker.move(static_cast<field::Direction>(4)); });
        doja::Bytes body;
        word(body,1); word(body,1); word(body,0); word(body,0); body.push_back(15);
        surface(body,16,16); surface(body,16,16); surface(body,160,192);
        surface(body,240,24); surface(body,240,84); surface(body,240,56); surface(body,240,56); word(body,0);
        auto bytes=bundle(body); auto parsed=field::parse_scene(bytes);
        need(parsed.width==1 && parsed.masks[0]==15 && parsed.avatar.pixels.size()==160*192);
        for (std::size_t n : {std::size_t(0),std::size_t(11),bytes.size()-1}) {
            doja::Bytes truncated(bytes.begin(),bytes.begin()+n); reject([&]{field::parse_scene(truncated);});
        }
        bytes.back()^=1; reject([&]{field::parse_scene(bytes);}); // checksum
        body[0]=129; reject([&]{field::parse_scene(bundle(body));}); body[0]=1;
        body[16]=16; reject([&]{field::parse_scene(bundle(body));}); body[16]=15;
        body[17]=255; reject([&]{field::parse_scene(bundle(body));}); body[17]=16;
        body.push_back(0); reject([&]{field::parse_scene(bundle(body));}); body.pop_back();
        word(body,0); word(body,0); // v2: no programs or messages
        auto version2=[&] { auto b=bundle(body); b[7]='2'; return b; };
        need(field::parse_scene(version2()).messages.empty());
        body[body.size()-4]=129; reject([&]{field::parse_scene(version2());}); body[body.size()-4]=0;
        body[body.size()-8]=1; reject([&]{field::parse_scene(version2());}); body[body.size()-8]=0;
        body[body.size()-4]=1; word(body,0); word(body,7); word(body,1); surface(body,240,56);
        need(field::parse_scene(version2()).messages[0].id==7);
        body[body.size()-240*56*4-20]=2; reject([&]{field::parse_scene(version2());}); // invalid text bank
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
