#include "trainman/menu.hpp"
#include <iostream>
using namespace trainman;
using namespace trainman::menu;
void need(bool valid) {if(!valid)throw std::runtime_error("menu_contract_failed");}
template<class F> void reject(F action) {bool failed=false;try{action();}catch(const std::runtime_error&){failed=true;}need(failed);}
void word(doja::Bytes& b,unsigned value){for(unsigned i=0;i<4;++i)b.push_back(std::uint8_t(value>>(8*i)));}
void text(doja::Bytes& b,const std::string& value){word(b,unsigned(value.size()));b.insert(b.end(),value.begin(),value.end());}
void surface(doja::Bytes& b,unsigned w,unsigned h){word(b,w);word(b,h);b.resize(b.size()+w*h*4);}
doja::Bytes bundle(const doja::Bytes& body){doja::Bytes b{'F','T','M','E','N','U','0','1'};word(b,doja::crc32(body));b.insert(b.end(),body.begin(),body.end());return b;}
doja::Bytes fixture(){
    doja::Bytes b;word(b,label_count);
    for(unsigned i=0;i<label_count;++i){text(b,"Label");text(b,"Text");}
    for(unsigned i=0;i<10;++i){word(b,160);word(b,10+18*i);}
    text(b,"Test area");word(b,0);word(b,1);
    word(b,0);text(b,"Actor");text(b,"Job");word(b,5);word(b,100);word(b,20);word(b,42);
    for(unsigned i=0;i<13;++i)word(b,100);
    for(unsigned i=0;i<5;++i)word(b,0);
    surface(b,32,48);word(b,1);word(b,1);word(b,3);text(b,"Item");text(b,"Description");
    word(b,1);word(b,1);word(b,1);word(b,'?');word(b,6);surface(b,1024,16);return b;
}
int main(){try{
    Controller c(5,49);need(!c.open(false)&&!c.active());need(c.open(true)&&c.command()==2);
    c.input(Input::up);c.input(Input::confirm);need(c.screen()==Screen::root&&c.command()==1);
    c.input(Input::up);c.input(Input::up);need(c.command()==9);c.input(Input::down);need(c.command()==0);
    for(unsigned i=0;i<5;++i)c.input(Input::down);
    c.input(Input::confirm);need(c.screen()==Screen::member_select);c.input(Input::down);c.input(Input::confirm);
    need(c.screen()==Screen::status&&c.member()==1);c.input(Input::right);need(c.page()==1);
    c.input(Input::left);need(!c.page());c.input(Input::up);c.input(Input::up);need(c.member()==4);
    c.input(Input::back);need(c.screen()==Screen::member_select);c.input(Input::back);need(c.screen()==Screen::root);
    c.input(Input::down);c.input(Input::down);c.input(Input::confirm);need(c.screen()==Screen::settings);
    c.input(Input::right);need(c.language()==1);c.input(Input::down);c.input(Input::left);need(c.scale()==4);
    c.input(Input::down);c.input(Input::confirm);need(!c.help());c.input(Input::down);c.input(Input::right);need(c.fullscreen());
    c.input(Input::up);c.input(Input::up);c.input(Input::right);need(c.scale()==2&&!c.fullscreen());
    c.input(Input::back);c.input(Input::back);need(!c.active());c.open(true);need(c.language()==1&&!c.help());
    Controller bag(2,49);bag.open(true);bag.input(Input::confirm);bag.input(Input::up);need(bag.item()==48);
    bag.input(Input::left);need(bag.item()==39);bag.input(Input::confirm);bag.input(Input::right);need(bag.item()==40);
    bag.input(Input::back);need(bag.screen()==Screen::inventory&&bag.item()==40);
    Controller empty_bag(1,0);empty_bag.open(true);empty_bag.input(Input::confirm);empty_bag.input(Input::confirm);
    need(empty_bag.screen()==Screen::inventory&&!empty_bag.item());
    reject([]{Controller bad(0,0);});reject([]{Controller bad(6,0);});reject([]{Controller bad(1,641);});
    need(utf8("\xe7\x95\x8c")[0]==0x754c);
    for(const std::string s : {"\xc0\x80","\xed\xa0\x80","\xf4\x90\x80\x80","\xe7\x95"})reject([&]{utf8(s);});
    reject([]{utf8(std::string("a\0b",3));});
    auto body=fixture();auto bytes=bundle(body);auto parsed=parse(bytes);need(parsed.inventory.size()==1&&parsed.members.size()==1&&parsed.item(1)->count==3);
    bytes.back()^=1;reject([&]{parse(bytes);});bytes=bundle(body);bytes.pop_back();reject([&]{parse(bytes);});
    body[0]=label_count+1;reject([&]{parse(bundle(body));});body[0]=label_count;
    body[8]=0xc0;reject([&]{parse(bundle(body));});body=fixture();
    body[body.size()-1024*16*4-16]='@';reject([&]{parse(bundle(body));}); // fallback glyph missing
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
