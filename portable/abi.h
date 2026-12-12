#pragma once
#include <errno.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdarg.h>
#ifndef HT2_SERVICE_TEST
static_assert(sizeof(void*)==4 && sizeof(long)==4, "Legacy records require wasm32 or ILP32");
#endif
using BYTE=uint8_t;
using WORD=uint16_t;
using DWORD=uint32_t;
using LONG=int32_t;
using UINT=uint32_t;
using BOOL=int32_t;
using HANDLE=void*;
using HWND=void*;
using HINSTANCE=void*;
struct POINT { LONG x,y; };
struct RECT { LONG left,top,right,bottom; };
struct MSG { HWND hwnd; UINT message; uint32_t wParam; int32_t lParam; DWORD time; POINT pt; };
constexpr BOOL TRUE=1,FALSE=0;
#define CRT_STREAM(i) ((i)==0?stdin:(i)==1?stdout:stderr)
#include <ctype.h>
#include <fcntl.h>
#include <unistd.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
using INT_PTR=intptr_t;
using UINT_PTR=uintptr_t;
using SIZE_T=size_t;
using HRESULT=int32_t;
using ULONG=uint32_t;
using LRESULT=intptr_t;
using WCHAR=char16_t;
using BSTR=WCHAR*;
using HGLOBAL=void*;
using HMODULE=void*;
using HPSTR=char*;
using HMMIO=FILE*;
using HBITMAP=void*;
using HDC=void*;
using LPTHREAD_START_ROUTINE=DWORD(*)(void*);
struct SECURITY_ATTRIBUTES { DWORD nLength; void* lpSecurityDescriptor; BOOL bInheritHandle; };
struct MINMAXINFO { POINT ptReserved,ptMaxSize,ptMaxPosition,ptMinTrackSize,ptMaxTrackSize; };
struct BITMAPINFOHEADER {
 DWORD biSize; LONG biWidth,biHeight; WORD biPlanes,biBitCount;
 DWORD biCompression,biSizeImage; LONG biXPelsPerMeter,biYPelsPerMeter; DWORD biClrUsed,biClrImportant;
};
struct BITMAPINFO { BITMAPINFOHEADER bmiHeader; DWORD bmiColors[1]; };
struct SYSTEMTIME {WORD wYear,wMonth,wDayOfWeek,wDay,wHour,wMinute,wSecond,wMilliseconds;};
struct FILETIME {DWORD dwLowDateTime,dwHighDateTime;};
struct WIN32_FIND_DATAA {
 DWORD dwFileAttributes; FILETIME ftCreationTime,ftLastAccessTime,ftLastWriteTime;
 DWORD nFileSizeHigh,nFileSizeLow,dwReserved0,dwReserved1;
 char cFileName[260],cAlternateFileName[14];
};
struct CRITICAL_SECTION { void* impl; BYTE reserved[20]; };
struct IID { DWORD words[4]; };
using CLSID=IID;
struct IUnknown { virtual HRESULT QueryInterface(const IID&,void**)=0; virtual ULONG AddRef()=0; virtual ULONG Release()=0; };
struct STATSTG {WCHAR* pwcsName; DWORD type; struct {DWORD LowPart,HighPart;} cbSize;};
struct IStream: IUnknown {
 virtual HRESULT Read(void*,ULONG,ULONG*)=0;
 virtual HRESULT Write(const void*,ULONG,ULONG*)=0;
 // Preserve the slot used by callers that dispatch through the raw table.
 virtual HRESULT Seek(int64_t,DWORD,uint64_t*)=0;
 virtual HRESULT SetSize(uint64_t)=0;
 virtual HRESULT CopyTo(IStream*,uint64_t,uint64_t*,uint64_t*)=0;
 virtual HRESULT Commit(DWORD)=0;
 virtual HRESULT Revert()=0;
 virtual HRESULT LockRegion(uint64_t,uint64_t,DWORD)=0;
 virtual HRESULT UnlockRegion(uint64_t,uint64_t,DWORD)=0;
 virtual HRESULT Stat(STATSTG*,DWORD)=0;
};
struct IStorage: IUnknown {
 virtual HRESULT CreateStream(const WCHAR*,DWORD,DWORD,DWORD,IStream**)=0;
 virtual HRESULT OpenStream(const WCHAR*,void*,DWORD,DWORD,IStream**)=0;
};
constexpr DWORD INFINITE=0xffffffffu, FILE_ATTRIBUTE_DIRECTORY=16, FILE_ATTRIBUTE_NORMAL=128;
constexpr int WM_KEYDOWN=256,VK_F6=117,PM_REMOVE=1,QS_ALLINPUT=0x4ff,SRCCOPY=0xcc0020;
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
inline WORD LOWORD(uintptr_t v){return WORD(v);}
inline LONG InterlockedIncrement(volatile LONG* p){return __atomic_add_fetch(p,1,__ATOMIC_SEQ_CST);}
inline LONG InterlockedDecrement(volatile LONG* p){return __atomic_sub_fetch(p,1,__ATOMIC_SEQ_CST);}
inline LONG InterlockedExchange(volatile LONG* p,LONG v){return __atomic_exchange_n(p,v,__ATOMIC_SEQ_CST);}
inline void* GlobalAlloc(UINT flags,size_t n){return flags&64?calloc(n,1):malloc(n);}
inline void* GlobalLock(void* p){return p;}
inline void* GlobalHandle(void* p){return p;}
inline BOOL GlobalUnlock(void*){return 0;}
inline void* GlobalFree(void* p){free(p);return nullptr;}
extern "C" int _mkdir(const char*);
inline DWORD GetLastError(){return errno;}
inline void SetLastError(DWORD e){errno=e;}
DWORD GetPrivateProfileStringA(const char*,const char*,const char*,char*,DWORD,const char*);
BOOL WritePrivateProfileStringA(const char*,const char*,const char*,const char*);
void GetLocalTime(SYSTEMTIME*);
BOOL FileTimeToSystemTime(const FILETIME*,SYSTEMTIME*);
HANDLE FindFirstFileA(const char*,WIN32_FIND_DATAA*);
BOOL FindNextFileA(HANDLE,WIN32_FIND_DATAA*);
BOOL FindClose(HANDLE);
DWORD GetFullPathNameA(const char*,DWORD,char*,char**);
DWORD GetCurrentDirectoryA(DWORD,char*);
int MultiByteToWideChar(UINT,DWORD,const char*,int,WCHAR*,int);
int WideCharToMultiByte(UINT,DWORD,const WCHAR*,int,char*,int,const char*,BOOL*);
void Sleep(DWORD);
void EnterCriticalSection(CRITICAL_SECTION*);
void LeaveCriticalSection(CRITICAL_SECTION*);
void InitializeCriticalSection(CRITICAL_SECTION*);
void DeleteCriticalSection(CRITICAL_SECTION*);
HANDLE CreateFileA(const char*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE);
HANDLE CreateFileMappingA(HANDLE,void*,DWORD,DWORD,DWORD,const char*);
void* MapViewOfFile(HANDLE,DWORD,DWORD,DWORD,size_t);
BOOL UnmapViewOfFile(const void*);
BOOL CloseHandle(HANDLE);
BOOL ReadFile(HANDLE,void*,DWORD,DWORD*,void*);
DWORD SetFilePointer(HANDLE,LONG,LONG*,DWORD);
HANDLE CreateEventA(void*,BOOL,BOOL,const char*);
BOOL SetEvent(HANDLE);
HANDLE CreateThread(void*,size_t,LPTHREAD_START_ROUTINE,void*,DWORD,DWORD*);
DWORD WaitForSingleObject(HANDLE,DWORD);
constexpr int MAX_PATH=260;
extern "C" FILE* ht2_fopen(const char*,const char*);
inline HMMIO mmioOpenA(const char* p,void*,int){return ht2_fopen(p,"rb");}
inline int mmioClose(HMMIO f,int){return fclose(f);}
inline long mmioRead(HMMIO f,char* p,long n){return n>=0?long(fread(p,1,n,f)):-1;}
inline long mmioSeek(HMMIO f,long p,int mode){return fseek(f,p,mode)?-1:ftell(f);}
int DeleteFileA(const char*);
inline void* LocalAlloc(UINT flags,size_t n){return GlobalAlloc(flags,n);}
UINT GetPrivateProfileIntA(const char*,const char*,int,const char*);
BOOL SetFileAttributesA(const char*,DWORD);
BOOL SetThreadPriority(HANDLE,int);
struct MEMORYSTATUS {DWORD dwTotalPhys;};
void GlobalMemoryStatus(MEMORYSTATUS*);
const char* GetCommandLineA();
#include "host.h"

#ifndef HT2_CPU_FACTOR
#define HT2_CPU_FACTOR 1.0
#endif
void ht2_configure(const char*,DWORD);
using FARPROC=void*;
int ht2_open_read(const char*);
extern "C" int ht2_rand();
extern "C" void ht2_srand(unsigned);
