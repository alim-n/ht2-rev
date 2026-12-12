#include "abi.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <string>
#include <limits>

namespace {
enum class Kind { file, mapping, event, thread };
struct Resource {
    Kind kind;
    FILE* file=nullptr;
    size_t size=0;
    bool manual=false,ready=false;
    std::thread thread;
    std::mutex lock;
    std::condition_variable changed;
    explicit Resource(Kind k):kind(k){}
    ~Resource(){
        if(thread.joinable())thread.join();
        if(file)fclose(file);
    }
};
Resource* resource(HANDLE h){
    return h==INVALID_HANDLE_VALUE?nullptr:static_cast<Resource*>(h);
}
struct View { FILE* file; size_t size; };
std::atomic<DWORD> nextId{1};
std::string command="king.exe";
MEMORYSTATUS memory{128*1024*1024};
}

void ht2_configure(const char* cmd,DWORD bytes){
    command=cmd?cmd:"";
    memory.dwTotalPhys=bytes;
}
const char* GetCommandLineA(){return command.c_str();}
void GlobalMemoryStatus(MEMORYSTATUS* m){*m=memory;}

HANDLE CreateFileA(const char* name,DWORD access,DWORD,void*,DWORD creation,DWORD,HANDLE){
    const char* mode=creation==2?"w+b":(access&0x40000000?"r+b":"rb");
    FILE* file=ht2_fopen(name,mode);
    if(!file)return INVALID_HANDLE_VALUE;
    auto r=new Resource(Kind::file);
    r->file=file;
    return r;
}
BOOL ReadFile(HANDLE h,void* buf,DWORD count,DWORD* got,void* async){
    auto r=resource(h);
    if(got)*got=0;
    if(!r||!r->file||async)return 0;
    size_t n=fread(buf,1,count,r->file);
    if(got)*got=n;
    return !ferror(r->file);
}
DWORD SetFilePointer(HANDLE h,LONG offset,LONG* high,DWORD origin){
    auto r=resource(h);
    if(!r||!r->file||origin>2)return INFINITE;
    int64_t off=high?int64_t(*high)*4294967296LL+DWORD(offset):offset;
    if(fseeko(r->file,off,origin))return INFINITE;
    auto pos=ftello(r->file);
    if(high)*high=LONG(uint64_t(pos)>>32);
    return DWORD(pos);
}
// The only mapping used by the engine is a whole, writable state dump.
// Preserve its file independently of the two handles until the view closes.
HANDLE CreateFileMappingA(HANDLE h,void*,DWORD protect,DWORD hi,DWORD lo,const char*){
    auto file=resource(h);
    if(!file||!file->file||protect!=4||hi||!lo)return nullptr;
    int fd=dup(fileno(file->file));
    if(fd<0)return nullptr;
    FILE* f=fdopen(fd,"r+b");
    if(!f){close(fd);return nullptr;}
    auto map=new Resource(Kind::mapping);
    map->file=f;
    map->size=lo;
    return map;
}
void* MapViewOfFile(HANDLE h,DWORD,DWORD hi,DWORD lo,size_t length){
    auto m=resource(h);
    if(!m||m->kind!=Kind::mapping||hi||lo||length||m->size>SIZE_MAX-sizeof(View))return nullptr;
    int fd=dup(fileno(m->file));
    if(fd<0)return nullptr;
    FILE* f=fdopen(fd,"r+b");
    if(!f){close(fd);return nullptr;}
    auto* v=static_cast<View*>(calloc(1,sizeof(View)+m->size));
    if(!v){fclose(f);return nullptr;}
    v->file=f;
    v->size=m->size;
    rewind(f);
    fread(v+1,1,v->size,f);
    if(ferror(f)){fclose(f);free(v);return nullptr;}
    return v+1;
}
BOOL UnmapViewOfFile(const void* ptr){
    if(!ptr)return 0;
    auto v=static_cast<View*>(const_cast<void*>(ptr))-1;
    rewind(v->file);
    bool ok=fwrite(ptr,1,v->size,v->file)==v->size;
    ok=fclose(v->file)==0 && ok;
    free(v);
    return ok;
}
BOOL CloseHandle(HANDLE h){
    auto r=resource(h);
    if(!r)return 0;
    delete r;
    return 1;
}
void Sleep(DWORD ms){
    if(!ms)std::this_thread::yield();
    else std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}
void InitializeCriticalSection(CRITICAL_SECTION* s){s->impl=new std::recursive_mutex;}
void DeleteCriticalSection(CRITICAL_SECTION* s){delete static_cast<std::recursive_mutex*>(s->impl);s->impl=nullptr;}
void EnterCriticalSection(CRITICAL_SECTION* s){static_cast<std::recursive_mutex*>(s->impl)->lock();}
void LeaveCriticalSection(CRITICAL_SECTION* s){static_cast<std::recursive_mutex*>(s->impl)->unlock();}
HANDLE CreateEventA(void*,BOOL manual,BOOL ready,const char*){
    auto r=new Resource(Kind::event);
    r->manual=manual;
    r->ready=ready;
    return r;
}
BOOL SetEvent(HANDLE h){
    auto r=resource(h);
    if(!r||r->kind!=Kind::event)return 0;
    std::lock_guard<std::mutex> lock(r->lock);
    r->ready=true;
    if(r->manual)r->changed.notify_all();else r->changed.notify_one();
    return 1;
}
HANDLE CreateThread(void*,size_t,LPTHREAD_START_ROUTINE start,void* arg,DWORD flags,DWORD* id){
    if(!start||flags)return nullptr;
    auto r=new Resource(Kind::thread);
    r->manual=true;
    if(id)*id=nextId++;
    r->thread=std::thread([=]{
        start(arg);
        std::lock_guard<std::mutex> lock(r->lock);
        r->ready=true;
        r->changed.notify_all();
    });
    return r;
}
DWORD WaitForSingleObject(HANDLE h,DWORD ms){
    auto r=resource(h);
    if(!r||(r->kind!=Kind::event&&r->kind!=Kind::thread))return INFINITE;
    std::unique_lock<std::mutex> lock(r->lock);
    auto ready=[r]{return r->ready;};
    if(ms==INFINITE)r->changed.wait(lock,ready);
    else if(!r->changed.wait_for(lock,std::chrono::milliseconds(ms),ready))return 258;
    if(!r->manual)r->ready=false;
    return 0;
}
BOOL SetThreadPriority(HANDLE,int){errno=ENOTSUP;return 0;}

// VC's 15-bit sequence matters to traffic and weather tables.
static thread_local uint32_t seed=1;
extern "C" void ht2_srand(unsigned value){seed=value;}
extern "C" int ht2_rand(){
    seed=214013u*seed+2531011u;
    return (seed>>16)&32767;
}
using ElementFn=void(*)(void*,void*);
extern "C" void ht2_construct_array(BYTE* base,int stride,int count,ElementFn init,ElementFn){
    for(int i=0;i<count;++i)init(base+i*stride,nullptr);
}
extern "C" void ht2_destroy_array(BYTE* base,int stride,int count,ElementFn destroy){
    while(count>0)destroy(base+(--count)*stride,nullptr);
}
