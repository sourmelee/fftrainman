#pragma once
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <thread>

namespace console_update {
namespace fs=std::filesystem;
using Sink=std::function<void(const char*,std::size_t)>;
using Fetch=std::function<void(const std::string&,std::size_t,const std::atomic<bool>&,const Sink&)>;
void https(const std::string&,std::size_t,const std::atomic<bool>&,const Sink&);
struct Target {
    std::string app, platform, filename;
    bool installer;
};
Target device(std::string app);
struct Release {
    std::string version, digest;
    std::uint64_t build=0;
    std::size_t size=0;
};
Release parse(const std::string& data,const Target&,const std::string& channel);
bool newer(const Release&,const std::string& version,std::uint64_t build);
void install(const fs::path& root,const Target&,const Release&,const Fetch&,const std::atomic<bool>&,
             std::atomic<int>& percent);
enum class View { hidden, settings, offer, downloading, result };
class Updater {
    fs::path root;
    Target target;
    std::string version,channel="stable",message;
    Fetch fetch;
    Release available;
    std::thread worker;
    std::atomic<bool> cancel{false},done{false};
    std::atomic<int> percent{0};
    View view=View::hidden;
    bool download=false,manual=false,success=false,started=false;
    std::string failure;
    void stop();
    void check(bool requested);
    void launch(bool installing);
public:
    explicit Updater(Fetch f=https):fetch(std::move(f)){}
    ~Updater(){stop();}
    void start(fs::path,Target,std::string);
    void poll(bool safe);
    void open();
    void suspend(){if(!visible())stop();}
    void input(int horizontal,bool confirm,bool back);
    View state() const {return view;}
    bool visible() const {return view!=View::hidden;}
    std::string heading() const;
    std::string detail() const;
    std::string hint() const;
};
}
