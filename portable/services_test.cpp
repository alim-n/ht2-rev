#include "abi.h"
#include <cassert>
extern "C" void SysFreeString(WCHAR*);
static DWORD signal(void* event) {return SetEvent(event);}
int main(){
    ht2_srand(1);
    assert(ht2_rand()==41 && ht2_rand()==18467);
    LONG ref=1;
    assert(InterlockedIncrement(&ref)==2 && InterlockedDecrement(&ref)==1);
    assert(InterlockedExchange(&ref,7)==1 && ref==7);
    CRITICAL_SECTION cs{};
    InitializeCriticalSection(&cs);
    EnterCriticalSection(&cs); EnterCriticalSection(&cs);
    LeaveCriticalSection(&cs); LeaveCriticalSection(&cs);
    DeleteCriticalSection(&cs);
    HANDLE e=CreateEventA(nullptr,false,false,nullptr);
    assert(WaitForSingleObject(e,0)==258);
    auto t=CreateThread(nullptr,0,signal,e,0,nullptr);
    assert(t && !WaitForSingleObject(e,2000));
    assert(WaitForSingleObject(e,0)==258 && !WaitForSingleObject(t,2000));
    CloseHandle(t); CloseHandle(e);
    const char* ini="data\\truck.ini";
    assert(!_mkdir("data"));
    char buf[256]={};
    assert(GetPrivateProfileStringA("Env","lang","eng",buf,2,ini)==1 && !strcmp(buf,"e"));
    assert(WritePrivateProfileStringA("Env","lang","\"rus\"",ini));
    assert(WritePrivateProfileStringA("Other","x","9",ini));
    assert(WritePrivateProfileStringA("ENV","quality","42",ini));
    assert(GetPrivateProfileIntA("env","Quality",-1,ini)==42);
    assert(GetPrivateProfileStringA("env","LANG","",buf,4,ini)==3 && !strcmp(buf,"rus"));
    assert(WritePrivateProfileStringA("Env","lang",nullptr,ini));
    assert(WritePrivateProfileStringA("Env",nullptr,nullptr,ini));
    assert(GetPrivateProfileIntA("env","quality",-1,ini)==UINT(-1));
    assert(GetPrivateProfileIntA("other","X",0,"DATA/TRUCK.INI")==9);
    WIN32_FIND_DATAA fd;
    auto h=FindFirstFileA("DATA\\*.INI",&fd);
    assert(h!=INVALID_HANDLE_VALUE && !strcmp(fd.cFileName,"truck.ini"));
    assert(!FindNextFileA(h,&fd) && FindClose(h));
    char* last=nullptr;
    assert(GetFullPathNameA("data/../data/truck.ini",sizeof buf,buf,&last)>0 && !strcmp(last,"truck.ini"));
    h=CreateFileA("mapped",0,0,nullptr,2,0,nullptr);
    assert(h!=INVALID_HANDLE_VALUE);
    auto m=CreateFileMappingA(h,nullptr,4,0,32,nullptr);
    auto p=static_cast<char*>(MapViewOfFile(m,0,0,0,0));
    assert(p);strcpy(p,"state");
    CloseHandle(h);CloseHandle(m);assert(UnmapViewOfFile(p));
    h=CreateFileA("mapped",0,0,nullptr,3,0,nullptr);
    DWORD n=0;
    assert(SetFilePointer(h,1,nullptr,0)==1);
    assert(ReadFile(h,buf,5,&n,nullptr)&&n==5&&!strcmp(buf,"tate"));
    CloseHandle(h);
    const char sample[]="\xc4\xee\xf0\xee\xe3\xe0";
    BSTR text=ht2_host::SysAllocStringLen(nullptr,6);
    assert(MultiByteToWideChar(0,0,sample,-1,text,7)==7);
    assert(text[0]==u'Д' && text[6]==0);
    assert(WideCharToMultiByte(0,0,text,-1,buf,7,nullptr,nullptr)==7&&!strcmp(buf,sample));
    SysFreeString(text);
    puts("Portable service checks passed");
}
