#include "trainman/menu.hpp"
#include <algorithm>
#include <set>
#include <stdexcept>

namespace trainman::menu {
namespace {
[[noreturn]] void invalid() { throw std::runtime_error("invalid_menu_bundle"); }
class Reader {
public:
    explicit Reader(const doja::Bytes& data) : data_(data) {}
    unsigned word() {
        if (data_.size()-pos_<4) invalid();
        unsigned value=0; for(unsigned i=0;i<4;++i) value |= unsigned(data_[pos_++]) << (8*i);
        return value;
    }
    unsigned bounded(unsigned hi) { auto n=word(); if(n>hi) invalid(); return n; }
    std::string text() {
        const auto size=bounded(4096);
        if(size>data_.size()-pos_ || size>1024*1024-text_bytes_) invalid();
        text_bytes_+=size;
        std::string value(data_.begin()+pos_,data_.begin()+pos_+size); pos_+=size;
        utf8(value); return value;
    }
    field::Surface surface(unsigned width,unsigned height) {
        field::Surface result; result.width=word(); result.height=word();
        const auto count=std::size_t(width)*height;
        if(result.width!=width || result.height!=height || count>1100000-pixels_ || count>(data_.size()-pos_)/4) invalid();
        pixels_+=count; result.pixels.reserve(count);
        for(std::size_t i=0;i<count;++i) result.pixels.push_back(word());
        return result;
    }
    bool done() const { return pos_==data_.size(); }
private:
    const doja::Bytes& data_;
    std::size_t pos_=0,text_bytes_=0,pixels_=0;
};
unsigned cycle(unsigned value,int delta,unsigned count) {
    return count ? unsigned((int(value)+delta+int(count))%int(count)) : 0;
}
}
std::vector<std::uint32_t> utf8(const std::string& value) {
    std::vector<std::uint32_t> result;
    for(std::size_t pos=0;pos<value.size();) {
        const unsigned first=static_cast<unsigned char>(value[pos++]);
        unsigned code=0,count=0,minimum=0;
        if(first<0x80) code=first;
        else if(first>=0xc2 && first<=0xdf) {code=first&31;count=1;minimum=0x80;}
        else if(first>=0xe0 && first<=0xef) {code=first&15;count=2;minimum=0x800;}
        else if(first>=0xf0 && first<=0xf4) {code=first&7;count=3;minimum=0x10000;}
        else invalid();
        if(count>value.size()-pos) invalid();
        for(unsigned i=0;i<count;++i) {
            unsigned next=static_cast<unsigned char>(value[pos++]);
            if((next&0xc0)!=0x80) invalid(); code=(code<<6)|(next&63);
        }
        if(!code || code<minimum || code>0x10ffff || (code>=0xd800 && code<=0xdfff) || (code<32 && code!=10)) invalid();
        result.push_back(code);
    }
    return result;
}
const Item* Data::item(unsigned id) const {
    for(const auto& item : items) if(item.id==id) return &item;
    return nullptr;
}
Data parse(const doja::Bytes& bytes) {
    const std::string magic="FTMENU01";
    if(bytes.size()<12 || bytes.size()>8*1024*1024 || !std::equal(magic.begin(),magic.end(),bytes.begin())) invalid();
    unsigned crc=0; for(unsigned i=0;i<4;++i) crc|=unsigned(bytes[8+i])<<(8*i);
    doja::Bytes body(bytes.begin()+12,bytes.end()); if(doja::crc32(body)!=crc) invalid();
    Reader in(body); Data data;
    if(in.word()!=label_count) invalid();
    for(auto& label : data.labels) for(auto& text : label) text=in.text();
    for(auto& position : data.command_positions) { position[0]=in.bounded(220);position[1]=in.bounded(212); }
    data.location=in.text(); data.gil=in.bounded(999999999);
    const auto members=in.bounded(5); if(!members) invalid();
    std::set<unsigned> member_ids;
    for(unsigned i=0;i<members;++i) {
        Member member; member.id=in.bounded(19); if(!member_ids.insert(member.id).second) invalid();
        member.name=in.text(); member.job=in.text(); member.level=in.bounded(255); if(!member.level) invalid();
        member.hp=in.bounded(1000000);member.mp=in.bounded(1000000);member.experience=in.bounded(2147483647);
        for(auto& value : member.totals) value=in.bounded(1000000);
        for(auto& item : member.equipment) item=in.bounded(639);
        member.sprite=in.surface(32,48); data.members.push_back(std::move(member));
    }
    const auto items=in.bounded(640); std::set<unsigned> item_ids;
    for(unsigned i=0;i<items;++i) {
        Item item;item.id=in.bounded(639);item.count=in.bounded(99);
        if(!item.id || !item_ids.insert(item.id).second) invalid();
        item.name=in.text();item.description=in.text();data.items.push_back(std::move(item));
    }
    const auto inventory=in.bounded(640); std::set<unsigned> bag;
    for(unsigned i=0;i<inventory;++i) {
        auto id=in.bounded(639);const auto* item=data.item(id);
        if(!item || !item->count || !bag.insert(id).second) invalid();
        data.inventory.push_back(id);
    }
    for(const auto& member : data.members) for(auto id : member.equipment) if(id && !data.item(id)) invalid();
    const auto glyphs=in.bounded(4096); if(!glyphs) invalid();
    for(unsigned i=0;i<glyphs;++i) {
        Glyph glyph;glyph.codepoint=in.bounded(0x10ffff);glyph.advance=in.bounded(16);
        if(!glyph.codepoint || !glyph.advance || (glyph.codepoint>=0xd800 && glyph.codepoint<=0xdfff) ||
            !data.glyph_index.emplace(glyph.codepoint,i).second) invalid();
        data.glyphs.push_back(glyph);
    }
    if(!data.glyph_index.count('?')) invalid();
    data.atlas=in.surface(1024,((glyphs+63)/64)*16);
    if(!in.done()) invalid(); return data;
}
Data load(const std::filesystem::path& path) { return parse(doja::read_local_file(path,8*1024*1024)); }
Controller::Controller(unsigned members,unsigned inventory) : members_(members),inventory_(inventory) {
    if(!members || members>5 || inventory>640) throw std::runtime_error("invalid_menu_dimensions");
}
bool Controller::enabled(unsigned command) { return command==2 || command==4 || command==5 || command==7; }
bool Controller::open(bool field_idle) {
    if(!field_idle || active()) return false;
    screen_=Screen::root;return true;
}
void Controller::input(Input input) {
    const bool up=input==Input::up,down=input==Input::down,left=input==Input::left,right=input==Input::right;
    if(screen_==Screen::closed) return;
    if(input==Input::back) {
        if(screen_==Screen::root) screen_=Screen::closed;
        else if(screen_==Screen::item_details) screen_=Screen::inventory;
        else if(screen_==Screen::status || screen_==Screen::equipment) screen_=Screen::member_select;
        else screen_=Screen::root;
        return;
    }
    if(screen_==Screen::root) {
        if(up || down) command_=cycle(command_,down?1:-1,10);
        else if(input==Input::confirm && enabled(command_)) {
            if(command_==2) screen_=Screen::inventory;
            else if(command_==7) screen_=Screen::settings;
            else screen_=Screen::member_select;
        }
    } else if(screen_==Screen::member_select) {
        if(up || down) member_=cycle(member_,down?1:-1,members_);
        else if(input==Input::confirm) {page_=slot_=0;screen_=command_==4?Screen::equipment:Screen::status;}
    } else if(screen_==Screen::inventory) {
        if(up || down) item_=cycle(item_,down?1:-1,inventory_);
        else if(left || right) item_=inventory_ ? std::min(inventory_-1,left?(item_>8?item_-9:0):item_+9) : 0;
        else if(input==Input::confirm && inventory_) { page_=0;screen_=Screen::item_details; }
    } else if(screen_==Screen::item_details) {
        if(left || right) {item_=cycle(item_,right?1:-1,inventory_);page_=0;}
    } else if(screen_==Screen::status) {
        if(left || right || input==Input::confirm) page_^=1;
        else if(up || down) member_=cycle(member_,down?1:-1,members_);
    } else if(screen_==Screen::equipment) {
        if(up || down) slot_=cycle(slot_,down?1:-1,5);
        else if(left || right) member_=cycle(member_,right?1:-1,members_);
    } else if(screen_==Screen::settings) {
        if(up || down) setting_=cycle(setting_,down?1:-1,4);
        else if(left || right || input==Input::confirm) {
            if(setting_==0) language_^=1;
            else if(setting_==1) {scale_=2+cycle(scale_-2,left?-1:1,3);fullscreen_=false;}
            else if(setting_==2) help_=!help_;
            else fullscreen_=!fullscreen_;
        }
    }
}
} // namespace trainman::menu
