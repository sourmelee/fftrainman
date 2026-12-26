#include "update.h"
#include <iostream>
#include <chrono>
#include <fstream>
#include <stdexcept>
using namespace console_update;
namespace {
const std::string digest="ffe054fe7ae0cb6dc65c3af9b61d5209f439851db43d0ba5997337df154668eb";
const std::string bytes(64,'a');
void expect(bool b){if(!b)throw std::runtime_error("contract failed");}
template<class F> void reject(F fn){
    try{fn();}catch(const std::exception&){return;}
    throw std::runtime_error("expected rejection");
}
std::string read(fs::path p){
    std::ifstream in(p,std::ios::binary);
    return {std::istreambuf_iterator<char>(in),{}};
}
void await(Updater& u,View state){
    for(int i=0;i<2000;++i){
        u.poll(true);
        if(u.state()==state)return;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    throw std::runtime_error("worker timeout: "+u.detail());
}
void contracts(const std::string& app){
    auto target=device(app);
    const auto root=fs::temp_directory_path()/(app+"-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    expect(fs::create_directory(root));
    auto dest=root/target.filename;
    std::ofstream(dest)<<"old";
    fs::create_directory(root/"saves");std::ofstream(root/"saves"/"mine")<<"keep";
    const auto prefix="FFU1 "+app+" switch stable ";
    const auto good=prefix+"0.3.10 902 64 "+digest;
    auto r=parse(good,target,"stable");
    expect(newer(r,"0.3.9",999)&&!newer(r,"0.4.0",0));
    expect(newer(r,"0.3.10",901)&&!newer(r,"0.3.10",902));
    expect(!newer(parse(prefix+"none",target,"stable"),"0.0.1",0));
    reject([&]{parse(good,target,"preview");});
    reject([&]{parse(good,device(app=="FFTrainman"?"FFSeraph":"FFTrainman"),"stable");});
    for(auto invalid:{good+" extra",prefix+"2.0 1 200 "+digest,prefix+"1.2.3 1 999999999 "+digest,
                      prefix+"1.2.3 1 100 ../other",prefix+"1.2.3 18446744073709551616 64 "+digest})
        reject([&]{parse(invalid,target,"stable");});
    std::atomic<bool> cancel{false};std::atomic<int> progress{0};
    for(auto data:{std::string(64,'b'),bytes+"x",bytes.substr(0,63)}) {
        reject([&]{install(root,target,r,[&](auto&,auto,auto&,const Sink& sink){sink(data.data(),data.size());},cancel,progress);});
        expect(read(dest)=="old"&&!fs::exists(dest.string()+".part"));
    }
    reject([&]{install(root,target,r,[&](auto&,auto,auto&,const Sink& sink){sink(bytes.data(),64);cancel=true;},cancel,progress);});
    cancel=false;
    expect(read(dest)=="old");
    Fetch fetch=[&](const std::string& url,std::size_t limit,const std::atomic<bool>&,const Sink& sink){
        if(limit==512){
            auto data=good;
            if(url.find("/preview/")!=std::string::npos)data.replace(data.find("stable"),6,"preview");
            sink(data.data(),data.size());
        }else{
            expect(url.find("/files/"+digest+".bin")!=std::string::npos);
            sink(bytes.data(),11);sink(bytes.data()+11,53);
        }
    };
    fs::create_directory(dest.string()+".bak");
    reject([&]{install(root,target,r,fetch,cancel,progress);});
    expect(read(dest)=="old");
    fs::remove(dest.string()+".bak");
    {
        Updater u(fetch);u.start(root,target,"0.2.0");
        u.poll(false);expect(!u.visible());await(u,View::offer);
        u.input(0,false,true);expect(!u.visible()&&read(dest)=="old");
        u.open();u.input(1,false,false);expect(u.heading()=="Updates / preview");
        u.input(0,true,false);await(u,View::offer);u.input(0,true,false);
        await(u,View::result);expect(u.detail()=="Restart to apply");
        expect(read(dest)==bytes&&read(dest.string()+".bak")=="old");
    }
    {
        Updater u(fetch);u.start(root,target,"0.2.0");await(u,View::offer);
        expect(u.heading()=="Updates / preview");u.input(-1,false,false);u.input(1,false,false);
        expect(u.heading()=="Updates / off");
    }
    std::atomic<int> calls{0};
    {
        Updater u([&](auto&,auto,auto&,auto&){++calls;throw std::runtime_error("offline");});
        u.start(root,target,"0.2.0");u.open();expect(!calls&&u.heading()=="Updates / off");
        u.input(1,false,false);u.input(0,true,false);
        for(int i=0;i<1000&&u.detail()!="offline";++i){
            u.poll(true);std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        expect(calls==1&&u.detail()=="offline");
    }
    for(auto platform:{"vita","ps3","ps4","xbox360"}){
        std::string name=platform;
        Target t{app,name,name=="xbox360"?"default.xex":app+(name=="vita"?".vpk":".pkg"),true};
        install(root,t,r,fetch,cancel,progress);
        expect(read(root/"updates"/t.filename)==bytes&&!fs::exists(root/t.filename));
    }
    expect(read(root/"saves"/"mine")=="keep");
    fs::remove_all(root);
}
}
int main(int argc,char** argv){
    if(argc>1)try{
        std::atomic<bool> cancel{false};
        console_update::https(argv[1],1024,cancel,[](const char* p,std::size_t n){std::cout.write(p,n);});
    }catch(const std::exception& e){std::cerr<<e.what();return 1;}
    if(argc==1)try{contracts("FFSeraph");contracts("FFTrainman");}
    catch(const std::exception& e){std::cerr<<e.what();return 1;}
    return 0;
}
