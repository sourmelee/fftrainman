#include "menu_sdl.hpp"
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>
namespace trainman::menu {
namespace {
void check(int result) {if(result<0) throw std::runtime_error(SDL_GetError());}
SDL_Texture* create(SDL_Renderer* renderer,const field::Surface& image) {
    auto* texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,int(image.width),int(image.height));
    if(!texture) throw std::runtime_error(SDL_GetError());
    if(SDL_UpdateTexture(texture,nullptr,image.pixels.data(),int(image.width)*4)<0 ||
        SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND)<0) {
        const std::string error=SDL_GetError();SDL_DestroyTexture(texture);throw std::runtime_error(error);
    }
    return texture;
}
void color(SDL_Renderer* renderer,unsigned value) {
    check(SDL_SetRenderDrawColor(renderer,Uint8(value>>16),Uint8(value>>8),Uint8(value),255));
}
}
View::View(SDL_Renderer* renderer,const Data& data) : renderer_(renderer),data_(data),atlas_(create(renderer,data.atlas),SDL_DestroyTexture) {
    for(const auto& member : data.members) sprites_.emplace_back(create(renderer,member.sprite),SDL_DestroyTexture);
}
const std::string& View::label(Label id) const {return data_.labels[id][language_];}
unsigned View::measure(const std::string& value) const {
    unsigned width=0;
    for(auto cp : utf8(value)) {
        if(cp==10) break;
        auto found=data_.glyph_index.find(cp);
        width+=data_.glyphs[found==data_.glyph_index.end()?data_.glyph_index.at('?'):found->second].advance;
    }
    return width;
}
void View::text(const std::string& value,int x,int y,unsigned tint,unsigned width,unsigned lines) {
    check(SDL_SetTextureColorMod(atlas_.get(),Uint8(tint>>16),Uint8(tint>>8),Uint8(tint)));
    int pen=x;unsigned line=0;
    for(auto cp : utf8(value)) {
        if(cp==10) {if(++line>=lines)break;pen=x;y+=14;continue;}
        auto found=data_.glyph_index.find(cp);
        const auto index=found==data_.glyph_index.end()?data_.glyph_index.at('?'):found->second;
        const auto advance=data_.glyphs[index].advance;
        if(pen+int(advance)>x+int(width)) {if(++line>=lines)break;pen=x;y+=14;}
        SDL_Rect source{int(index%64)*16,int(index/64)*16,16,16},dest{pen,y,16,16};
        check(SDL_RenderCopy(renderer_,atlas_.get(),&source,&dest));pen+=int(advance);
    }
}
void View::right(const std::string& value,int edge,int y,unsigned tint) {text(value,edge-int(measure(value)),y,tint);}
void View::box(int x,int y,int w,int h) {
    for(int row=0;row<h;++row) {
        const unsigned r=16+unsigned(row)*8/unsigned(h),g=30+unsigned(row)*10/unsigned(h),b=67+unsigned(row)*14/unsigned(h);
        check(SDL_SetRenderDrawColor(renderer_,Uint8(r),Uint8(g),Uint8(b),255));
        check(SDL_RenderDrawLine(renderer_,x,y+row,x+w-1,y+row));
    }
    color(renderer_,0xb3c5e7);SDL_Rect edge{x,y,w,h};check(SDL_RenderDrawRect(renderer_,&edge));
    color(renderer_,0x304b7a);edge={x+1,y+1,w-2,h-2};check(SDL_RenderDrawRect(renderer_,&edge));
}
void View::cursor(int x,int y) {
    color(renderer_,0xffe6a3);
    for(int i=0;i<8;++i) check(SDL_RenderDrawLine(renderer_,x+i,y+i/2,x+i,y+7-i/2));
}
void View::heading(Label id,bool read_only_view) {box(0,0,240,28);text(label(id),8,7);if(read_only_view)right(label(read_only),232,7,0xb7c7df);}
void View::footer(Label id) {box(0,282,240,38);text(label(id),7,288,0xc7d7f0,226,2);}
void View::member(unsigned index,int y,bool compact) {
    const auto& member=data_.members[index];
    SDL_Rect destination{2,y+16,32,48};check(SDL_RenderCopy(renderer_,sprites_[index].get(),nullptr,&destination));
    text(member.name,38,y+3,0xffffff,compact?72:120);
    right(label(level)+" "+std::to_string(member.level),compact?140:230,y+3,0xffe6a3);
    text(member.job,38,y+17,0xbdd5ed,compact?102:180);
    const unsigned health=member.hp ? (std::uint64_t(member.hp)*8<=member.totals[0]?0xffd66b:0xffffff) : 0xff7676;
    text(label(hp),38,y+32,health);right(std::to_string(member.hp)+"/"+std::to_string(member.totals[0]),compact?140:230,y+32,health);
    text(label(mp),38,y+46);right(std::to_string(member.mp)+"/"+std::to_string(member.totals[1]),compact?140:230,y+46);
}
void View::equipment_page(const Controller& state,bool status_page) {
    heading(status_page?status:equipment);box(0,28,240,66);member(state.member(),29,false);
    box(0,94,240,116);
    const auto& member=data_.members[state.member()];
    for(unsigned i=0;i<5;++i) {
        const auto* item=data_.item(member.equipment[i]);
        text(label(static_cast<Label>(right_hand+i)),20,102+int(i)*20,0xbdd5ed,64);
        text(item?item->name:"--",88,102+int(i)*20,0xffffff,144);
    }
    box(0,210,240,72);
    if(!status_page) {
        cursor(6,106+int(state.equipment_slot())*20);
        if(const auto* item=data_.item(member.equipment[state.equipment_slot()])) text(item->description,8,218,0xffffff,224,4);
        footer(equipment_hint);
    } else {
        text(label(experience),12,222);right(std::to_string(member.experience),230,222);
        text("2/2",208,260,0xffe6a3);footer(status_hint);
    }
}
void View::draw(const Controller& state,unsigned seconds) {
    language_=state.language();
    const auto screen=state.screen();
    if(screen==Screen::root || screen==Screen::member_select) {
        box(0,0,144,320);
        for(unsigned i=0;i<data_.members.size();++i) {
            member(i,int(i)*63,true);
            if(i) {color(renderer_,0x486188);check(SDL_RenderDrawLine(renderer_,1,int(i)*63,142,int(i)*63));}
        }
        box(144,0,96,50);box(144,50,96,174);box(144,224,96,48);box(144,272,96,48);
        for(unsigned i=0;i<10;++i) text(data_.labels[i][language_],int(data_.command_positions[i][0]),int(data_.command_positions[i][1]),
            Controller::enabled(i)?0xffffff:0x7889a5,72);
        if(screen==Screen::root) cursor(int(data_.command_positions[state.command()][0])-16,int(data_.command_positions[state.command()][1])+3);
        else {color(renderer_,0xffe6a3);SDL_Rect selected{1,int(state.member())*63+1,142,62};check(SDL_RenderDrawRect(renderer_,&selected));}
        text(data_.location,150,230,0xffffff,84);text(label(read_only),150,250,0xffe6a3,84);
        text(label(gil),150,282);right(std::to_string(data_.gil),234,282);
        text(label(time),150,298);
        std::ostringstream clock;clock<<std::setfill('0')<<std::setw(2)<<(seconds/3600)<<":"<<std::setw(2)<<((seconds/60)%60);
        right(clock.str(),234,298);
    } else if(screen==Screen::inventory) {
        heading(items);box(0,28,240,182);box(0,210,240,72);
        if(data_.inventory.empty()) text(label(empty),12,42,0xbdd5ed,216);
        else {
            const unsigned top=state.item()/9*9;
            for(unsigned row=0;row<9 && top+row<data_.inventory.size();++row) {
                const auto* item=data_.item(data_.inventory[top+row]);
                text(item->name,24,36+int(row)*18,0xffffff,172);right(std::to_string(item->count),230,36+int(row)*18);
            }
            cursor(8,40+int(state.item()-top)*18);
            text(data_.item(data_.inventory[state.item()])->description,8,218,0xffffff,224,4);
            right(std::to_string(state.item()+1)+"/"+std::to_string(data_.inventory.size()),232,194,0xbdd5ed);
        }
        footer(item_hint);
    } else if(screen==Screen::item_details) {
        heading(details);box(0,28,240,254);
        const auto* item=data_.item(data_.inventory[state.item()]);
        text(item->name,8,38,0xffe6a3,190);right("x"+std::to_string(item->count),232,38);
        text(item->description,8,70,0xffffff,224,14);footer(item_hint);
    } else if(screen==Screen::equipment || (screen==Screen::status && state.page())) equipment_page(state,screen==Screen::status);
    else if(screen==Screen::status) {
        heading(status);box(0,28,240,66);member(state.member(),29,false);box(0,94,240,188);
        const auto& member=data_.members[state.member()];
        for(unsigned i=0;i<5;++i) {
            text(label(static_cast<Label>(strength+i)),12,108+int(i)*25,0xbdd5ed,72);
            right(std::to_string(member.totals[2+i]),112,108+int(i)*25);
        }
        for(unsigned i=0;i<6;++i) {
            text(label(static_cast<Label>(attack+i)),132,108+int(i)*25,0xbdd5ed,78);
            right(std::to_string(member.totals[7+i]),230,108+int(i)*25);
        }
        text(label(experience),12,233,0xbdd5ed);right(std::to_string(member.experience),112,233);
        text("1/2",208,260,0xffe6a3);footer(status_hint);
    } else if(screen==Screen::settings) {
        heading(config,false);box(0,28,240,254);
        std::array<Label,4> names{language,scale,help,fullscreen};
        std::array<std::string,4> values{label(state.language()?english:japanese),std::to_string(state.scale())+"x",
            label(state.help()?on:off),label(state.fullscreen()?on:off)};
        for(unsigned i=0;i<4;++i) {text(label(names[i]),24,58+int(i)*44,0xffffff,142);right(values[i],230,58+int(i)*44,0xffe6a3);}
        cursor(8,62+int(state.setting())*44);footer(settings_hint);
    }
}
} // namespace trainman::menu
