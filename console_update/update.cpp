#include "update.h"
#include <mbedtls/sha256.h>
#include <array>
#include <algorithm>
#include <memory>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#ifndef UPDATE_BUILD_ID
#define UPDATE_BUILD_ID 0ULL
#endif
namespace console_update {
namespace {
void require(bool ok,const char* why="Invalid update data"){if(!ok)throw std::runtime_error(why);}
std::uint64_t number(const std::string& field){
    require(!field.empty()&&(field.size()==1||field[0]!='0'));
    std::uint64_t n=0;
    for(char c:field){
        require(c>='0'&&c<='9'&&n<=(std::numeric_limits<std::uint64_t>::max()-(c-'0'))/10);
        n=n*10+(c-'0');
    }
    return n;
}
std::array<std::uint64_t,3> components(const std::string& v){
    auto a=v.find('.'),b=v.find('.',a+1);
    require(a!=std::string::npos&&b!=std::string::npos);
    return {number(v.substr(0,a)),number(v.substr(a+1,b-a-1)),number(v.substr(b+1))};
}
std::string base(const Target& t){
    require(t.app=="FFTrainman"||t.app=="FFSeraph");
    return t.app=="FFTrainman"?"/fftrainman/":"/ffseraph/";
}
// Keep the old binary on the same volume. FAT may not replace an existing
// destination with rename, so move it first and restore on failure.
void replace(const fs::path& part,const fs::path& dest,bool installed){
    const fs::path backup=dest.string()+".bak";
    std::error_code ec;
    bool old=fs::exists(dest,ec);
    require(!ec&&(!installed||old),"Original file missing");
    if(old){
        require(fs::is_regular_file(dest,ec)&&!ec,"Invalid target");
        if(fs::exists(backup)){
            require(fs::is_regular_file(backup,ec)&&!ec,"Backup blocked");
            fs::remove(backup,ec);require(!ec,"Backup blocked");
        }
        fs::rename(dest,backup,ec);
        require(!ec,"Cannot back up file");
    }
    fs::rename(part,dest,ec);
    if(ec){
        if(old){
            fs::rename(backup,dest,ec);
            require(!ec,"Restore .bak file");
        }
        throw std::runtime_error("Install failed");
    }
}
bool allowed(const std::string& c){return c=="stable"||c=="preview"||c=="off";}
}
Target device(std::string app){
#if defined(__3DS__)
    return {app,"3ds",app+".3dsx",false};
#elif defined(__SWITCH__)
    return {app,"switch",app+".nro",false};
#elif defined(__WIIU__)
    return {app,"wiiu",app+(app=="FFTrainman"?".rpx":".wuhb"),false};
#elif defined(__vita__)
    return {app,"vita",app+".vpk",true};
#elif defined(__PS3__)
    return {app,"ps3",app+".pkg",true};
#elif defined(__PS4__)
    return {app,"ps4",app+".pkg",true};
#elif defined(__XSDK__)
    return {app,"xbox360","default.xex",true};
#else
    return {app,"switch",app+".nro",false}; // desktop harness
#endif
}
Release parse(const std::string& data,const Target& target,const std::string& channel){
    require(data.size()<=512&&(channel=="stable"||channel=="preview"));
    std::istringstream input(data);
    std::string magic,app,platform,source,build,size,extra;
    Release result;
    require(bool(input>>magic>>app>>platform>>source>>result.version)&&magic=="FFU1"&&
            app==target.app&&platform==target.platform&&source==channel);
    if(result.version=="none"){require(!(input>>extra));return {};}
    require(bool(input>>build>>size>>result.digest)&&!(input>>extra));
    components(result.version);
    result.build=number(build);
    auto bytes=number(size);
    require(result.build&&bytes>=64&&bytes<=64*1024*1024&&result.digest.size()==64&&
            result.digest.find_first_not_of("0123456789abcdef")==std::string::npos);
    result.size=std::size_t(bytes);
    return result;
}
bool newer(const Release& r,const std::string& version,std::uint64_t build){
    if(!r.build)return false;
    auto local=components(version),remote=components(r.version);
    return remote>local||(remote==local&&r.build>build);
}
void install(const fs::path& root,const Target& t,const Release& r,const Fetch& fetch,
             const std::atomic<bool>& cancel,std::atomic<int>& percent){
    const auto folder=t.installer?root/"updates":root;
    if(t.installer&&!fs::is_directory(folder))fs::create_directories(folder);
    const auto dest=folder/t.filename;
    const fs::path part=dest.string()+".part";
    struct Cleanup {
        fs::path path;
        mbedtls_sha256_context hash{};
        ~Cleanup(){mbedtls_sha256_free(&hash);std::error_code ec;fs::remove(path,ec);}
    } temp{part};
    std::ofstream out(part,std::ios::binary|std::ios::trunc);
    require(bool(out),"Cannot create file");
    std::size_t count=0;
    fetch(base(t)+"files/"+r.digest+".bin",r.size,cancel,[&](const char* p,std::size_t n){
        require(!cancel&&n<=r.size-count,"Download interrupted");
        require(bool(out.write(p,n)),"Storage full");
        count+=n;
        percent=int(std::uint64_t(count)*100/r.size);
    });
    out.close();
    require(bool(out)&&count==r.size,"Incomplete download");
    // Verify what will be renamed, including the SD card write.
    mbedtls_sha256_init(&temp.hash);
    require(!mbedtls_sha256_starts(&temp.hash,0));
    {
        std::ifstream in(part,std::ios::binary);
        auto block=std::make_unique<unsigned char[]>(16384);
        for(std::size_t left=r.size;left;){
            auto n=std::min<std::size_t>(left,16384);
            require(!cancel&&bool(in.read(reinterpret_cast<char*>(block.get()),n)),"Readback failed");
            require(!mbedtls_sha256_update(&temp.hash,block.get(),n));
            left-=n;
        }
        require(in.peek()==std::char_traits<char>::eof()&&!in.bad(),"Unexpected file data");
    }
    unsigned char hash[32];
    require(!mbedtls_sha256_finish(&temp.hash,hash));
    const char* hex="0123456789abcdef";
    std::string digest;
    for(auto byte:hash){digest+=hex[byte>>4];digest+=hex[byte&15];}
    require(digest==r.digest,"Checksum failed");
    require(!cancel,"Cancelled");
    replace(part,dest,!t.installer);
}
void Updater::stop(){
    cancel=true;
    if(worker.joinable())worker.join();
    done=false;
}
void Updater::start(fs::path dir,Target t,std::string v){
    root=std::move(dir);target=std::move(t);version=std::move(v);
    std::ifstream in(root/"update-channel.txt");
    std::string choice;
    if(in>>choice&&allowed(choice))channel=choice;
    started=true;
    if(channel!="off")check(false);
}
void Updater::check(bool requested){
    manual=requested;
    view=manual?View::result:View::hidden;
    message="Checking...";
    launch(false);
}
void Updater::launch(bool installing){
    stop();
    download=installing;cancel=false;percent=0;failure.clear();
    try{
        worker=std::thread([this]{
            try{
                if(download)install(root,target,available,fetch,cancel,percent);
                else{
                    std::string data;
                    fetch(base(target)+channel+"/"+target.platform+".txt",512,cancel,
                        [&](const char* p,std::size_t n){require(n<=512-data.size());data.append(p,n);});
                    available=parse(data,target,channel);
                }
            }catch(const fs::filesystem_error&){failure="Storage error";}
             catch(const std::exception& e){failure=e.what();}
             catch(...){failure="Update unavailable";}
            done=true;
        });
    }catch(...){failure="Cannot start update";done=true;}
}
void Updater::poll(bool safe){
    if(!done||(!safe&&!manual))return;
    if(worker.joinable())worker.join();
    done=false;
    view=View::result;
    if(!failure.empty()){
        message=failure;
        if(!manual)view=View::hidden;
    }else if(download){
        success=true;
        if(!target.installer)message="Restart to apply";
        else if(target.platform=="vita")message="Open VPK in VitaShell";
        else if(target.platform=="xbox360")message="Copy XEX after exit";
        else message="Install PKG after exit";
    }else if(newer(available,version,UPDATE_BUILD_ID)){
        view=View::offer;
    }else{
        message=available.build?"Up to date":"No build published";
        if(!manual)view=View::hidden;
    }
}
void Updater::open(){
    if(!started||visible())return;
    stop();
    view=success?View::result:View::settings;
}
void Updater::input(int horizontal,bool confirm,bool back){
    if(!visible())return;
    if(back){
        if(view==View::downloading)return; // finish a verified swap before leaving
        stop();view=View::hidden;return;
    }
    if(view==View::settings){
        if(horizontal){
            std::string next=channel=="stable"?(horizontal>0?"preview":"off"):
                channel=="preview"?(horizontal>0?"off":"stable"):(horizontal>0?"stable":"preview");
            try{
                auto part=root/"update-channel.tmp";
                std::ofstream out(part);out<<next<<'\n';out.close();
                require(bool(out));
                replace(part,root/"update-channel.txt",false);
                channel=next;
            }catch(...){message="Cannot save channel";view=View::result;}
        }else if(confirm){
            if(channel=="off")view=View::hidden;
            else check(true);
        }
    }else if(view==View::offer){
        if(horizontal){view=View::settings;return;}
        if(confirm){view=View::downloading;manual=true;launch(true);}
    }else if(view==View::result&&confirm&&!worker.joinable())view=View::hidden;
}
std::string Updater::heading() const {
    return "Updates / "+channel;
}
std::string Updater::detail() const {
    if(view==View::settings)return "< "+channel+" >  v"+version;
    if(view==View::offer)return "v"+available.version+" #"+std::to_string(available.build);
    if(view==View::downloading)return percent==100?"Verifying...":"Downloading "+std::to_string(percent.load())+"%";
    return message;
}
std::string Updater::hint() const {
    if(view==View::settings)return channel=="off"?"Left/right  OK":"Left/right  OK: Check";
    if(view==View::offer)return "OK: Update  Back: Later";
    if(view==View::downloading)return "Keep power on";
    if(success&&target.installer)return "updates/"+target.filename;
    return "Back";
}
}
