#include "update.h"
#include "roots.h"
#include <mbedtls/ssl.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/sha256.h>
#include <algorithm>
#include <chrono>
#include <cerrno>
#include <memory>
#include <stdexcept>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <bcrypt.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
#ifdef __PS3__
#include <lv2/system.h>
#include <net/net.h>
#include <net/poll.h>
extern "C" int closesocket(int);
#elif defined(__3DS__)
#include <3ds.h>
#include <malloc.h>
#elif defined(__SWITCH__)
#include <switch.h>
#elif defined(__vita__)
extern "C" int getentropy(void*,std::size_t);
#elif defined(__PS4__)
extern "C" int sysctlbyname(const char*,void*,std::size_t*,const void*,std::size_t);
#elif defined(__WIIU__)
#include <coreinit/time.h>
#endif

// Some console SDKs provide a steady clock without advertising POSIX timers.
// Certificate validity continues to use the system calendar clock.
extern "C" mbedtls_ms_time_t mbedtls_ms_time(void){
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
namespace console_update {
namespace {
using Clock=std::chrono::steady_clock;
void need(bool ok){if(!ok)throw std::runtime_error("Connection failed");}
#ifdef _WIN32
using Handle=SOCKET;
using Length=int;
constexpr auto invalidSocket=INVALID_SOCKET;
bool waiting(){auto e=WSAGetLastError();return e==WSAEWOULDBLOCK||e==WSAEINPROGRESS||e==WSAEINTR;}
#else
using Handle=int;
using Length=socklen_t;
constexpr int invalidSocket=-1;
bool waiting(){return errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK||errno==EINPROGRESS;}
#endif
struct Network {
#ifdef __3DS__
    std::unique_ptr<void,decltype(&std::free)> buffer{nullptr,std::free};
#endif
    Network(){
#ifdef _WIN32
        WSADATA data{};
        need(WSAStartup(MAKEWORD(2,2),&data)==0);
#elif defined(__3DS__)
        constexpr unsigned size=1024*1024;
        buffer.reset(memalign(4096,size));
        need(buffer&&R_SUCCEEDED(socInit(static_cast<u32*>(buffer.get()),size)));
#elif defined(__SWITCH__)
        need(R_SUCCEEDED(socketInitializeDefault()));
#elif defined(__PS3__)
        need(netInitialize()==0);
#endif
    }
    ~Network(){
#ifdef _WIN32
        WSACleanup();
#elif defined(__3DS__)
        socExit();
#elif defined(__SWITCH__)
        socketExit();
#elif defined(__PS3__)
        netDeinitialize();
#endif
    }
};
int entropy(void*,unsigned char* p,std::size_t n){
#ifdef _WIN32
    return BCryptGenRandom(nullptr,p,ULONG(n),BCRYPT_USE_SYSTEM_PREFERRED_RNG)==0?0:-1;
#elif defined(__3DS__)
    if(R_FAILED(psInit()))return -1;
    auto rc=PS_GenerateRandomBytes(p,n);psExit();return R_SUCCEEDED(rc)?0:-1;
#elif defined(__SWITCH__)
    randomGet(p,n);return 0;
#elif defined(__PS3__)
    return sysGetRandomNumber(p,n)==0?0:-1;
#elif defined(__PS4__)
    auto count=n;
    return sysctlbyname("kern.arandom",p,&count,nullptr,0)==0&&count==n?0:-1;
#elif defined(__WIIU__)
    // wut has no getentropy. Follow the LAN transfer's timing sampler.
    static volatile std::uint32_t scratch[4096];
    while(n){
        mbedtls_sha256_context ctx;
        mbedtls_sha256_init(&ctx);
        mbedtls_sha256_starts(&ctx,0);
        unsigned at=0;
        for(int i=0;i<4096;i++){
            const auto before=OSGetSystemTime();
            for(int j=0;j<16;j++){at=(at*1664525U+1013904223U+scratch[at%4096])&4095;scratch[at]=at;}
            const std::int64_t times[]{before,OSGetSystemTime(),OSGetTime()};
            mbedtls_sha256_update(&ctx,reinterpret_cast<const unsigned char*>(times),sizeof times);
        }
        unsigned char digest[32];
        mbedtls_sha256_finish(&ctx,digest);mbedtls_sha256_free(&ctx);
        auto count=std::min(n,sizeof digest);
        std::copy_n(digest,count,p);p+=count;n-=count;
    }
    return 0;
#else
    return getentropy(p,n);
#endif
}
struct Socket {
    Handle fd=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    ~Socket(){
        if(fd==invalidSocket)return;
#if defined(_WIN32) || defined(__PS3__)
        closesocket(fd);
#else
        close(fd);
#endif
    }
    bool connectTo(unsigned octet,const std::atomic<bool>& cancel){
        need(fd!=invalidSocket);
#ifdef _WIN32
        u_long mode=1;need(ioctlsocket(fd,FIONBIO,&mode)==0);
#elif defined(__PS3__)
        const int mode=1;need(setsockopt(fd,SOL_SOCKET,SO_NBIO,&mode,sizeof mode)==0);
#else
        need(fd<FD_SETSIZE&&fcntl(fd,F_SETFL,O_NONBLOCK)==0);
#endif
#ifdef SO_NOSIGPIPE
        int yes=1;need(setsockopt(fd,SOL_SOCKET,SO_NOSIGPIPE,reinterpret_cast<const char*>(&yes),sizeof yes)==0);
#endif
        sockaddr_in to{};
#if defined(__PS4__) || defined(__PS3__)
        to.sin_len=sizeof to;
#endif
        // GitHub Pages IPv4 endpoints. Avoid unbounded platform DNS calls.
        // Authenticated hostname and SNI are mandatory regardless of address.
        to.sin_family=AF_INET;to.sin_port=htons(443);
        to.sin_addr.s_addr=htonl((185U<<24)|(199U<<16)|(octet<<8)|153U);
        if(!::connect(fd,reinterpret_cast<sockaddr*>(&to),sizeof to))return true;
        if(!waiting())return false;
        const auto end=Clock::now()+std::chrono::seconds(2);
        while(!cancel&&Clock::now()<end){
#ifdef __PS3__
            pollfd watch{fd,POLLOUT,0};
            int ready=poll(&watch,1,50);
#else
            fd_set out,err;FD_ZERO(&out);FD_ZERO(&err);FD_SET(fd,&out);FD_SET(fd,&err);
            timeval interval{0,50000};
            int ready=select(int(fd+1),nullptr,&out,&err,&interval);
#endif
            if(ready>0){
                int error=0;Length size=sizeof error;
                return !getsockopt(fd,SOL_SOCKET,SO_ERROR,reinterpret_cast<char*>(&error),&size)&&error==0;
            }
            if(ready<0&&!waiting())return false;
        }
        return false;
    }
    static int write(void* ctx,const unsigned char* buf,std::size_t n){
#ifdef MSG_NOSIGNAL
        const int flags=MSG_NOSIGNAL;
#else
        const int flags=0;
#endif
        int r=int(send(static_cast<Socket*>(ctx)->fd,reinterpret_cast<const char*>(buf),int(n),flags));
        return r<0&&waiting()?MBEDTLS_ERR_SSL_WANT_WRITE:r;
    }
    static int read(void* ctx,unsigned char* buf,std::size_t n){
        int r=int(recv(static_cast<Socket*>(ctx)->fd,reinterpret_cast<char*>(buf),int(n),0));
        return r<0&&waiting()?MBEDTLS_ERR_SSL_WANT_READ:r;
    }
};
struct Tls {
    mbedtls_ssl_context ssl{};
    mbedtls_ssl_config config{};
    mbedtls_x509_crt trust{};
    mbedtls_ctr_drbg_context rng{};
    Tls(){
        mbedtls_ssl_init(&ssl);mbedtls_ssl_config_init(&config);
        mbedtls_x509_crt_init(&trust);mbedtls_ctr_drbg_init(&rng);
    }
    ~Tls(){
        mbedtls_ssl_free(&ssl);mbedtls_ssl_config_free(&config);
        mbedtls_x509_crt_free(&trust);mbedtls_ctr_drbg_free(&rng);
    }
};
}

void https(const std::string& path,std::size_t limit,const std::atomic<bool>& cancel,const Sink& sink){
    constexpr char host[]="sourmelee.github.io";
    Network network;
    std::unique_ptr<Socket> socket;
    for(unsigned ip=108;ip<=111&&!cancel;++ip){
        socket=std::make_unique<Socket>();
        if(socket->connectTo(ip,cancel))break;
        socket.reset();
    }
    need(socket&&!cancel);
    auto t=std::make_unique<Tls>();
    need(!mbedtls_ctr_drbg_seed(&t->rng,entropy,nullptr,nullptr,0));
    need(!mbedtls_x509_crt_parse(&t->trust,reinterpret_cast<const unsigned char*>(roots),sizeof roots));
    need(!mbedtls_ssl_config_defaults(&t->config,MBEDTLS_SSL_IS_CLIENT,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT));
    mbedtls_ssl_conf_authmode(&t->config,MBEDTLS_SSL_VERIFY_REQUIRED);
    mbedtls_ssl_conf_ca_chain(&t->config,&t->trust,nullptr);
    mbedtls_ssl_conf_rng(&t->config,mbedtls_ctr_drbg_random,&t->rng);
    need(!mbedtls_ssl_setup(&t->ssl,&t->config));
    need(!mbedtls_ssl_set_hostname(&t->ssl,host));
    mbedtls_ssl_set_bio(&t->ssl,socket.get(),Socket::write,Socket::read,nullptr);
    auto end=Clock::now()+std::chrono::seconds(limit<=1024?20:240);
    auto perform=[&](auto operation){
        auto idle=Clock::now()+std::chrono::seconds(15);
        while(!cancel&&Clock::now()<end&&Clock::now()<idle){
            int rc=operation();
            if(rc!=MBEDTLS_ERR_SSL_WANT_READ&&rc!=MBEDTLS_ERR_SSL_WANT_WRITE){
                need(rc>=0);return rc;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(8));
        }
        throw std::runtime_error("Update timed out");
    };
    perform([&]{return mbedtls_ssl_handshake(&t->ssl);});
    need(!mbedtls_ssl_get_verify_result(&t->ssl));
    const auto request="GET "+path+" HTTP/1.0\r\nHost: "+host+
        "\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n";
    for(std::size_t at=0;at<request.size();){
        int n=perform([&]{return mbedtls_ssl_write(&t->ssl,
            reinterpret_cast<const unsigned char*>(request.data()+at),request.size()-at);});
        need(n>0);at+=n;
    }
    auto buffer=std::make_unique<unsigned char[]>(8192);
    std::string header;
    std::size_t left=0;
    bool body=false;
    do{
        auto n=perform([&]{return mbedtls_ssl_read(&t->ssl,buffer.get(),8192);});
        need(n>0);
        const char* data=reinterpret_cast<const char*>(buffer.get());
        if(!body){
            header.append(data,n);
            const auto pos=header.find("\r\n\r\n");
            if(pos==std::string::npos){need(header.size()<16384);continue;}
            data=header.data()+pos+4;n=int(header.size()-pos-4);
            auto fields=header.substr(0,pos+2);
            for(auto& c:fields)if(c>='A'&&c<='Z')c=char(c+32);
            need((fields.find("http/1.1 200 ")==0||fields.find("http/1.0 200 ")==0)&&
                 fields.find("\r\ntransfer-encoding:")==std::string::npos);
            const std::string name="\r\ncontent-length: ";
            auto start=fields.find(name);
            need(start!=std::string::npos&&fields.find(name,start+1)==std::string::npos);
            start+=name.size();
            for(auto c:fields.substr(start,fields.find("\r\n",start)-start)){
                need(c>='0'&&c<='9'&&left<=limit/10);
                left=left*10+(c-'0');need(left<=limit);
            }
            need(left>0);body=true;
        }
        need(std::size_t(n)<=left);
        if(n)sink(data,n);
        left-=n;
    }while(!body||left);
}
}
