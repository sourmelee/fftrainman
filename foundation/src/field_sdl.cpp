#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "trainman/field.hpp"
#include "trainman/native_scene.hpp"
#include "menu_sdl.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {
using namespace trainman::field;
struct Options {
    std::filesystem::path scene, menu, capture, report, scratchpad, jar, font, write_scene, references;
    std::string replay;
    int map = 500;
    bool smoke = false;
};
Options options(int argc, char** argv) {
    Options result;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--smoke") result.smoke = true;
        else if (arg == "--scene" || arg == "--menu" || arg == "--capture" || arg == "--report" || arg == "--replay" ||
                 arg == "--sp" || arg == "--jar" || arg == "--font" || arg == "--map" ||
                 arg == "--field-references" || arg == "--write-scene") {
            if (++i == argc) throw std::runtime_error("missing option value");
            if (arg == "--scene") result.scene = std::filesystem::u8path(argv[i]);
            else if (arg == "--sp") result.scratchpad = std::filesystem::u8path(argv[i]);
            else if (arg == "--jar") result.jar = std::filesystem::u8path(argv[i]);
            else if (arg == "--font") result.font = std::filesystem::u8path(argv[i]);
            else if (arg == "--field-references") result.references = std::filesystem::u8path(argv[i]);
            else if (arg == "--write-scene") result.write_scene = std::filesystem::u8path(argv[i]);
            else if (arg == "--map") {
                const std::string value = argv[i];
                if (value.empty() || value.size() > 5 || value.find_first_not_of("0123456789") != std::string::npos)
                    throw std::runtime_error("invalid map id");
                result.map = std::stoi(value);
            }
            else if (arg == "--menu") result.menu = std::filesystem::u8path(argv[i]);
            else if (arg == "--capture") result.capture = std::filesystem::u8path(argv[i]);
            else if (arg == "--report") result.report = std::filesystem::u8path(argv[i]);
            else result.replay = argv[i];
        } else throw std::runtime_error("unknown option: " + arg);
    }
    if (result.scene.empty() == result.scratchpad.empty())
        throw std::runtime_error("usage: fftrainman_field (--scene scene.ftf | --sp Chapter.sp [--map ID] [--jar game.jar] [--font font.ttf]) "
                                 "[--field-references DIR] [--menu menu.ftm] [--write-scene out.ftf] [--smoke --replay UDLRIMB. --capture image.bmp --report session.json]");
    if (!result.references.empty() && (result.scratchpad.empty() || !result.write_scene.empty()))
        throw std::runtime_error("--field-references requires --sp and cannot be used with --write-scene");
    if (!result.write_scene.empty() && result.scratchpad.empty()) throw std::runtime_error("--write-scene needs --sp");
    if (result.replay.size() > 4096 || result.replay.find_first_not_of("UDLRIMB.") != std::string::npos ||
        (!result.smoke && !result.replay.empty())) throw std::runtime_error("invalid smoke replay");
    return result;
}
void checked(int result) { if (result < 0) throw std::runtime_error(SDL_GetError()); }
template<class T> T* checked(T* result) { if (!result) throw std::runtime_error(SDL_GetError()); return result; }
using Texture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
Texture texture(SDL_Renderer* renderer, const Surface& surface, bool blend = true) {
    Texture result(checked(SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STATIC, int(surface.width), int(surface.height))), SDL_DestroyTexture);
    checked(SDL_UpdateTexture(result.get(), nullptr, surface.pixels.data(), int(surface.width) * 4));
    checked(SDL_SetTextureBlendMode(result.get(), blend ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE));
    return result;
}
int key_direction(SDL_Keycode key) {
    switch (key) {
    case SDLK_UP: case SDLK_w: return 0;
    case SDLK_DOWN: case SDLK_s: return 1;
    case SDLK_LEFT: case SDLK_a: return 2;
    case SDLK_RIGHT: case SDLK_d: return 3;
    default: return -1;
    }
}
int held_direction() {
    const Uint8* keys = SDL_GetKeyboardState(nullptr);
    if (keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W]) return 0;
    if (keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S]) return 1;
    if (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]) return 2;
    if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) return 3;
    return -1;
}
void capture(SDL_Renderer* renderer, const std::filesystem::path& path) {
    if (path.empty()) return;
    int w, h; checked(SDL_GetRendererOutputSize(renderer, &w, &h));
    std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)> image(
        checked(SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ARGB8888)), SDL_FreeSurface);
    checked(SDL_RenderReadPixels(renderer,nullptr,SDL_PIXELFORMAT_ARGB8888,image->pixels,image->pitch));
    checked(SDL_SaveBMP(image.get(),path.u8string().c_str()));
}
std::filesystem::path default_font() {
    // Beside the executable first (copied by CMake), then the source tree.
    if (char* base = SDL_GetBasePath()) {
        const auto path = std::filesystem::u8path(base) / "PixelMplus12-Regular.ttf";
        SDL_free(base);
        if (std::filesystem::exists(path)) return path;
    }
    return std::filesystem::u8path(TRAINMAN_SOURCE_FONT);
}
std::string json_text(const std::string& value) {
    std::string out = "\"";
    for (unsigned char c : value) {
        if (c == '"' || c == '\\') { out += '\\'; out += char(c); }
        else if (c < 32) out += ' ';
        else out += char(c);
    }
    return out + "\"";
}
Scene native_scene(const Options& config) {
    NativeSceneRequest request;
    request.scratchpad = config.scratchpad;
    request.references = config.references;
    request.jar = config.jar;
    request.font = config.font.empty() ? default_font() : config.font;
    request.map_id = config.map;
    NativeSceneReport report;
    const auto bundle = build_native_scene_bundle(request, &report);
    for (const auto& link : report.references_used)
        std::cerr << "FFTrainman: external field reference " << link << '\n';
    Scene scene = parse_scene(bundle);
    std::cerr << "FFTrainman: native map " << report.map_id << ", " << report.width << "x" << report.height
              << ", " << report.objects << " objects, " << report.messages << " messages";
    if (!report.skipped_messages.empty()) std::cerr << ", " << report.skipped_messages.size() << " unsupported";
    std::cerr << '\n';
    if (!config.write_scene.empty()) {
        std::ofstream out(config.write_scene, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(bundle.data()), std::streamsize(bundle.size()));
        if (!out) throw std::runtime_error("cannot write scene bundle");
        std::cout << "{\"map\": " << report.map_id << ", \"grid\": [" << report.width << ", " << report.height
                  << "], \"spawn\": [" << report.spawn_x << ", " << report.spawn_y << "], \"objects\": " << report.objects
                  << ", \"messages\": " << report.messages << ", \"resolved_names\": " << report.resolved_names
                  << ", \"app_data_version\": " << report.app_data_version << ", \"bundle_crc32\": " << report.bundle_crc
                  << ", \"skipped_messages\": [";
        for (std::size_t i = 0; i < report.skipped_messages.size(); ++i)
            std::cout << (i ? ", " : "") << json_text(report.skipped_messages[i]);
        std::cout << "]}\n";
    }
    return scene;
}
int run(const Options& config) {
    const Scene scene = config.scratchpad.empty() ? load_scene(config.scene) : native_scene(config);
    if (!config.write_scene.empty()) return 0;
    Walker walker(scene);
    EventRunner events;
    std::unique_ptr<trainman::menu::Data> menu_data;
    std::unique_ptr<trainman::menu::Controller> menu;
    if (!config.menu.empty()) {
        menu_data=std::make_unique<trainman::menu::Data>(trainman::menu::load(config.menu));
        menu=std::make_unique<trainman::menu::Controller>(unsigned(menu_data->members.size()),unsigned(menu_data->inventory.size()));
    }
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    checked(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER));
    struct QuitSDL { ~QuitSDL() { SDL_Quit(); } } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(checked(SDL_CreateWindow(
        (std::string("FFTrainman v") + trainman::version + " - Field Prototype").c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        480,640, SDL_WINDOW_RESIZABLE | (config.smoke ? SDL_WINDOW_HIDDEN : SDL_WINDOW_SHOWN))), SDL_DestroyWindow);
    SDL_SetWindowMinimumSize(window.get(),240,320);
    SDL_Renderer* raw = SDL_CreateRenderer(window.get(),-1,config.smoke ? SDL_RENDERER_SOFTWARE :
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!raw) raw = SDL_CreateRenderer(window.get(),-1,SDL_RENDERER_SOFTWARE);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(checked(raw),SDL_DestroyRenderer);
    std::unique_ptr<trainman::menu::View> menu_view;
    if(menu_data) menu_view=std::make_unique<trainman::menu::View>(raw,*menu_data);
    checked(SDL_RenderSetLogicalSize(raw,240,320)); checked(SDL_RenderSetIntegerScale(raw,SDL_TRUE));
    auto lower = texture(raw,scene.lower,false), upper = texture(raw,scene.upper), avatar = texture(raw,scene.avatar);
    auto name = texture(raw,scene.name), help = texture(raw,scene.help);
    auto info = texture(raw,scene.info), nothing = texture(raw,scene.nothing);
    std::vector<Texture> objects;
    for (const auto& object : scene.objects) objects.push_back(texture(raw,object.image));
    std::vector<std::vector<Texture>> messages;
    for (const auto& message : scene.messages) {
        std::vector<Texture> pages;
        for (const auto& page : message.pages) pages.push_back(texture(raw,page));
        messages.push_back(std::move(pages));
    }
    bool show_help = true, collision = false, running = true, focused = true;
    unsigned panel = 0, inspections = 0, message_page = 0;
    int message_index = -1;
    auto message_binding = [&](int bank,int id) {
        for (std::size_t i=0;i<scene.messages.size();++i)
            if (scene.messages[i].bank==bank && scene.messages[i].id==id) return int(i);
        return -1;
    };
    auto sync_event = [&] {
        panel=0; message_index=-1; message_page=0;
        if (events.status()==EventStatus::blocked) panel=1;
        if (events.status()==EventStatus::message) {
            message_index=message_binding(events.message().bank,events.message().id);
            panel=message_index>=0 ? 3 : 1;
        }
    };
    auto busy = [&] { return events.status()==EventStatus::message || events.status()==EventStatus::frames; };
    auto menu_input = [&](trainman::menu::Input input) {
        if(!menu) return;
        const auto scale=menu->scale();const bool fullscreen=menu->fullscreen();
        menu->input(input);
        if(menu->fullscreen()!=fullscreen) checked(SDL_SetWindowFullscreen(window.get(),menu->fullscreen()?SDL_WINDOW_FULLSCREEN_DESKTOP:0));
        if(menu->scale()!=scale) SDL_SetWindowSize(window.get(),int(menu->scale())*240,int(menu->scale())*320);
        show_help=menu->help();
    };
    auto toggle_menu = [&] {
        if(!menu) return;
        if(menu->active()) menu_input(trainman::menu::Input::back);
        else {
            menu->sync_display(show_help,(SDL_GetWindowFlags(window.get())&SDL_WINDOW_FULLSCREEN_DESKTOP)!=0);
            menu->open(!walker.moving()&&!panel&&!busy());
        }
    };
    auto interact = [&] {
        if (panel==3) {
            if (message_page+1<messages[message_index].size()) ++message_page;
            else { events.acknowledge(); sync_event(); }
        } else if (panel) panel=0;
        else if (!walker.moving() && !busy()) {
            ++inspections;
            const int object=walker.object_ahead();
            if (object<0) { panel=2; return; }
            const auto& program=scene.objects[object].program;
            // Validate every message binding before any program state is changed.
            for (const auto& command : program) if (command.size()==7 && command[0]==0) {
                const int id=int(command[1])*256+command[2];
                if (message_binding(command[5]&16 ? 0 : 1,id)<0) { panel=1; return; }
            }
            events.start(program); sync_event();
        }
    };
    auto tick = [&] {
        if(menu && menu->active()) return;
        const auto previous=events.status(); events.tick();
        if (previous!=events.status()) sync_event();
        if (!panel && !busy()) walker.tick();
    };
    auto render = [&] {
        checked(SDL_SetRenderDrawColor(raw,0,0,0,255)); checked(SDL_RenderClear(raw));
        const int camera_x = std::clamp(walker.pixel_x()-120,0,std::max(0,int(scene.width)*16-240));
        const int camera_y = std::clamp(walker.pixel_y()-160,0,std::max(0,int(scene.height)*16-320));
        SDL_Rect map_dest{-camera_x,-camera_y,int(scene.width)*16,int(scene.height)*16};
        checked(SDL_RenderCopy(raw,lower.get(),nullptr,&map_dest));
        struct Sprite { int y, x; SDL_Texture* image; SDL_Rect source; };
        std::vector<Sprite> sprites;
        for (std::size_t i=0;i<scene.objects.size();++i) {
            const auto& object=scene.objects[i];
            sprites.push_back({int(object.y)*16+16,int(object.x)*16+8,objects[i].get(),{0,0,32,48}});
        }
        const unsigned frame = walker.pose();
        sprites.push_back({walker.pixel_y(),walker.pixel_x(),avatar.get(),
            {int(frame)*32,int(walker.facing())*48,32,48}});
        std::stable_sort(sprites.begin(),sprites.end(),[](const auto& a,const auto& b){return a.y < b.y;});
        for (const auto& sprite : sprites) {
            SDL_Rect dest{sprite.x-16-camera_x,sprite.y-32-camera_y,32,48};
            checked(SDL_RenderCopy(raw,sprite.image,&sprite.source,&dest));
        }
        checked(SDL_RenderCopy(raw,upper.get(),nullptr,&map_dest));
        if (collision) {
            checked(SDL_SetRenderDrawBlendMode(raw,SDL_BLENDMODE_BLEND));
            for (unsigned y=0;y<scene.height;++y) for (unsigned x=0;x<scene.width;++x) {
                const auto mask=scene.masks[y*scene.width+x];
                checked(SDL_SetRenderDrawColor(raw,mask ? 30 : 255,mask ? 220 : 40,40,70));
                SDL_Rect tile{int(x)*16-camera_x,int(y)*16-camera_y,16,16};
                checked(SDL_RenderFillRect(raw,&tile));
            }
            checked(SDL_SetRenderDrawBlendMode(raw,SDL_BLENDMODE_NONE));
        }
        SDL_Rect name_rect{0,0,240,24}; checked(SDL_RenderCopy(raw,name.get(),nullptr,&name_rect));
        if (panel==3 && message_index>=0) {
            SDL_Rect rect{0,events.message().flags&8 ? 0 : 264,240,56};
            checked(SDL_RenderCopy(raw,messages[message_index][message_page].get(),nullptr,&rect));
        } else if (panel) {
            SDL_Rect rect{0,264,240,56}; checked(SDL_RenderCopy(raw,panel==1 ? info.get() : nothing.get(),nullptr,&rect));
        } else if (show_help) {
            SDL_Rect rect{0,236,240,84}; checked(SDL_RenderCopy(raw,help.get(),nullptr,&rect));
        }
        if(menu && menu->active()) menu_view->draw(*menu,SDL_GetTicks()/1000);
    };
    if (config.smoke) {
        for (char command : config.replay) {
            if (command=='M') {toggle_menu();continue;}
            if (command=='B') {if(menu&&menu->active())menu_input(trainman::menu::Input::back);else if(panel)interact();continue;}
            if (command=='I') {if(menu&&menu->active())menu_input(trainman::menu::Input::confirm);else interact();continue;}
            if (command=='.') { tick(); continue; }
            auto d = command=='U' ? Direction::up : command=='D' ? Direction::down :
                command=='L' ? Direction::left : Direction::right;
            if(menu && menu->active()) menu_input(static_cast<trainman::menu::Input>(unsigned(d)));
            else if (!panel && !busy()) walker.move(d);
            for (unsigned i=0;i<Walker::ticks_per_tile;++i) tick();
        }
        render(); capture(raw,config.capture); SDL_RenderPresent(raw);
    } else {
        double previous = double(SDL_GetPerformanceCounter())/double(SDL_GetPerformanceFrequency());
        double accumulated = 0;
        while (running) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type==SDL_QUIT) running=false;
                if (event.type==SDL_WINDOWEVENT) {
                    if (event.window.event==SDL_WINDOWEVENT_FOCUS_LOST) focused=false;
                    if (event.window.event==SDL_WINDOWEVENT_FOCUS_GAINED) focused=true;
                }
                if (event.type!=SDL_KEYDOWN) continue;
                const auto key=event.key.keysym.sym;
                if(event.key.repeat && !(menu && menu->active() && key_direction(key)>=0)) continue;
                if(key==SDLK_F10) {running=false;continue;}
                if(key==SDLK_F11) {
                    checked(SDL_SetWindowFullscreen(window.get(),SDL_GetWindowFlags(window.get())&SDL_WINDOW_FULLSCREEN_DESKTOP?0:SDL_WINDOW_FULLSCREEN_DESKTOP));
                    if(menu) menu->sync_display(show_help,(SDL_GetWindowFlags(window.get())&SDL_WINDOW_FULLSCREEN_DESKTOP)!=0);
                    continue;
                }
                if(menu && menu->active()) {
                    const int direction=key_direction(key);
                    if(direction>=0) menu_input(static_cast<trainman::menu::Input>(direction));
                    else if(key==SDLK_RETURN || key==SDLK_z || key==SDLK_SPACE) menu_input(trainman::menu::Input::confirm);
                    else if(key==SDLK_ESCAPE || key==SDLK_BACKSPACE || key==SDLK_TAB || key==SDLK_x) menu_input(trainman::menu::Input::back);
                    continue;
                }
                if(key==SDLK_TAB || key==SDLK_x) {toggle_menu();continue;}
                if (key==SDLK_ESCAPE) { if (panel) interact(); else if(menu)toggle_menu();else running=false; }
                else if (key==SDLK_h) show_help=!show_help;
                else if (key==SDLK_c) collision=!collision;
                else if (key==SDLK_r) { walker.reset(); events.reset(); panel=0; message_index=-1; message_page=0; }
                else if (key==SDLK_RETURN || key==SDLK_z || key==SDLK_SPACE) {
                    interact();
                } else if (!panel && !busy()) {
                    const int direction=key_direction(key);
                    if (direction>=0) walker.move(static_cast<Direction>(direction));
                }
            }
            const double now=double(SDL_GetPerformanceCounter())/double(SDL_GetPerformanceFrequency());
            accumulated += std::min(now-previous,0.2); previous=now;
            while (accumulated>=1.0/15.0) {
                if (!panel && focused && !(menu && menu->active())) {
                    if (!walker.moving() && !busy()) { const int d=held_direction(); if (d>=0) walker.move(static_cast<Direction>(d)); }
                }
                if (focused) tick();
                accumulated-=1.0/15.0;
            }
            render();
            if (!running) capture(raw,config.capture);
            SDL_RenderPresent(raw); SDL_Delay(1);
        }
    }
    if (!config.report.empty()) {
        std::ofstream out(config.report);
        out << "{\n  \"x\": " << walker.x() << ", \"y\": " << walker.y()
            << ", \"steps\": " << walker.steps() << ", \"blocked_attempts\": " << walker.blocked()
            << ", \"inspections\": " << inspections << ", \"object_ahead\": " << walker.object_ahead()
            << ",\n  \"event_status\": " << int(events.status()) << ", \"event_pc\": " << events.pc()
            << ", \"event_commands\": " << events.commands() << ", \"sound_requests\": " << events.sound_requests()
            << ", \"message_page\": " << message_page << ", \"message_open\": " << (panel==3 ? "true" : "false")
            << ", \"session_flags\": [";
        for (unsigned bank=0;bank<5;++bank) {
            if (bank) out << ','; out << '[';
            for (std::size_t word=0;word<events.state.flags[bank].size();++word) {
                if (word) out << ','; out << events.state.flags[bank][word];
            }
            out << ']';
        }
        out << ']'
            << ",\n  \"menu_available\": " << (menu?"true":"false")
            << ", \"menu_screen\": " << (menu?unsigned(menu->screen()):0)
            << ", \"menu_command\": " << (menu?menu->command():0)
            << ", \"menu_member\": " << (menu?menu->member():0)
            << ", \"menu_item\": " << (menu?menu->item():0)
            << ", \"menu_equipment_slot\": " << (menu?menu->equipment_slot():0)
            << ", \"menu_page\": " << (menu?menu->page():0)
            << ", \"menu_language\": " << (menu?menu->language():0)
            << ", \"menu_scale\": " << (menu?menu->scale():2)
            << ", \"menu_fullscreen\": " << (menu&&menu->fullscreen()?"true":"false")
            << ", \"field_help\": " << (show_help?"true":"false")
            << ",\n  \"mobile_behavior_verified\": false, \"audio\": false\n}\n";
        if (!out) throw std::runtime_error("cannot write local session report");
    }
    return 0;
}
}
int main(int argc, char** argv) {
    try { return run(options(argc,argv)); }
    catch (const std::exception& error) { std::cerr << "FFTrainman: " << error.what() << '\n'; return 1; }
}
