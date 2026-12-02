#pragma once
#include "trainman/menu.hpp"
#include <SDL.h>
#include <memory>
namespace trainman::menu {
class View {
public:
    View(SDL_Renderer*,const Data&);
    void draw(const Controller&,unsigned seconds);
private:
    using Texture=std::unique_ptr<SDL_Texture,decltype(&SDL_DestroyTexture)>;
    SDL_Renderer* renderer_;
    const Data& data_;
    Texture atlas_;
    std::vector<Texture> sprites_;
    unsigned language_=0;
    const std::string& label(Label) const;
    unsigned measure(const std::string&) const;
    void text(const std::string&,int x,int y,unsigned color=0xffffff,unsigned width=240,unsigned lines=1);
    void right(const std::string&,int edge,int y,unsigned color=0xffffff);
    void box(int x,int y,int w,int h);
    void cursor(int x,int y);
    void heading(Label,bool read_only=true);
    void footer(Label);
    void member(unsigned index,int y,bool compact);
    void equipment_page(const Controller&,bool status_page);
};
}
