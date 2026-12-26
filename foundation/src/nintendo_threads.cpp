// Adapted from FFSeraph 00ab0ca, src/console_threads.cpp (GPL-3.0-or-later).
// Nintendo consoles give a thread started without a stack size (std::thread,
// std::async) a small stack: 32 KiB on the 3DS, 128 KiB on the Switch and Wii U. A
// worker that outgrew it wrote past its stack into the neighbouring heap
// block and crashed another thread later (3DS 0.3.0). The link wraps the
// C library's thread hook so such threads start with a larger stack.
#if defined(__3DS__) || defined(__SWITCH__) || defined(__WIIU__)
#include <cstddef>
#include <new>

#ifdef __WIIU__
// wut 1.7 leaves pthread keys out, so every thread shared one record of the
// C++ exceptions being handled: two threads that throw at the same time could
// free each other's exception. newlib looks these functions up by name.
#include <coreinit/thread.h>
#include <array>
#include <atomic>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
namespace {
constexpr std::uint32_t keyLimit=32;
constexpr auto keySlot=OS_THREAD_SPECIFIC_13; // wut keeps 14 and 15; SDL uses none
using Values=std::array<void*,keyLimit>;
struct Key {std::atomic<bool> used{false};std::atomic<void(*)(void*)> destructor{nullptr};};
Key keys[keyLimit];
Values* threadValues(){return static_cast<Values*>(OSGetThreadSpecific(keySlot));}
void endThreadValues(){
    auto* values=threadValues();
    if(!values)return;
    // A destructor may set a value again, so pthreads look more than once.
    for(int round=0;round<4;++round){
        bool more=false;
        for(std::uint32_t i=0;i<keyLimit;++i){
            void* value=(*values)[i];
            const auto destructor=keys[i].destructor.load();
            if(!value||!destructor)continue;
            (*values)[i]=nullptr;more=true;destructor(value);
        }
        if(!more)break;
    }
    OSSetThreadSpecific(keySlot,nullptr);
    std::free(values);
}
}
extern "C" {
int __syscall_tls_create(std::uint32_t* key,void(*destructor)(void*)) {
    for(std::uint32_t i=0;i<keyLimit;++i)if(!keys[i].used.exchange(true)){keys[i].destructor=destructor;*key=i;return 0;}
    return EAGAIN;
}
int __syscall_tls_set(std::uint32_t key,const void* value) {
    if(key>=keyLimit||!keys[key].used)return EINVAL;
    auto* values=threadValues();
    if(!values){
        values=static_cast<Values*>(std::calloc(1,sizeof(Values)));
        if(!values)return ENOMEM;
        OSSetThreadSpecific(keySlot,values);
    }
    (*values)[key]=const_cast<void*>(value);
    return 0;
}
void* __syscall_tls_get(std::uint32_t key) {
    const auto* values=threadValues();
    return values&&key<keyLimit?(*values)[key]:nullptr;
}
int __syscall_tls_delete(std::uint32_t key) {
    if(key>=keyLimit)return EINVAL;
    keys[key].destructor=nullptr;keys[key].used=false;
    return 0;
}
}
#endif

struct __pthread_t;
extern "C" int __real___syscall_thread_create(struct __pthread_t** thread,void*(*entry)(void*),void* argument,
                                              void* stackAddress,std::size_t stackSize);
extern "C" int __wrap___syscall_thread_create(struct __pthread_t** thread,void*(*entry)(void*),void* argument,
                                              void* stackAddress,std::size_t stackSize) {
#ifdef __3DS__
    constexpr std::size_t workerStack=256*1024;
#else
    constexpr std::size_t workerStack=512*1024;
#endif
    if(!stackAddress&&stackSize<workerStack)stackSize=workerStack;
#ifndef __WIIU__
    return __real___syscall_thread_create(thread,entry,argument,stackAddress,stackSize);
#else
    struct Start {void*(*entry)(void*);void* argument;};
    auto* start=new(std::nothrow) Start{entry,argument};
    if(!start)return __real___syscall_thread_create(thread,entry,argument,stackAddress,stackSize);
    const int result=__real___syscall_thread_create(thread,[](void* value)->void*{
        const Start begin=*static_cast<Start*>(value);delete static_cast<Start*>(value);
        void* const result=begin.entry(begin.argument);
        endThreadValues();
        return result;
    },start,stackAddress,stackSize);
    if(result)delete start;
    return result;
#endif
}
#endif
