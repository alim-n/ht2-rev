#pragma once
// Backend imports used by mixed engine units. No desktop SDK is linked.
struct BITMAP { LONG bmType,bmWidth,bmHeight,bmWidthBytes;WORD bmPlanes,bmBitsPixel;void* bmBits; };
#pragma pack(push,2)
struct BITMAPFILEHEADER { WORD bfType; DWORD bfSize; WORD bfReserved1,bfReserved2; DWORD bfOffBits; };
#pragma pack(pop)
using LPARAM=intptr_t;
using HGDIOBJ=void*;
using HCURSOR=void*;
using COLORREF=DWORD;
struct SIZE {LONG cx,cy;};
constexpr int SM_CXSCREEN=0, SM_CYSCREEN=1, GWL_STYLE=-16;
inline const char* MAKEINTRESOURCEA(WORD n){return reinterpret_cast<const char*>(uintptr_t(n));}
namespace ht2_host {
HRESULT open_storage(const WCHAR*,void*,DWORD,void*,DWORD,void**);
HRESULT create_storage(const WCHAR*,DWORD,DWORD,void**);
void release_storage_name(void*);
int create_audio(void*,BYTE**,void*);
void destroy_window(HWND);
void* audio_library();
void* audio_factory();
void release_audio(void*);
int GetObjectA(void*,int,void*);
HDC CreateCompatibleDC(HDC);
HBITMAP CreateCompatibleBitmap(HDC,int,int);
void* SelectObject(HDC,void*);
BOOL BitBlt(HDC,int,int,int,int,HDC,int,int,DWORD);
BOOL DeleteObject(void*);
HDC GetDC(HWND);
UINT_PTR SetTimer(HWND,UINT_PTR,UINT,void*);
void SetCursor(HCURSOR);
void PostQuitMessage(int);
int ReleaseDC(HWND,HDC);
void SetCapture(HWND);
int GetSystemMetrics(int);
void* LoadIconA(HINSTANCE,const char*);
void* LoadCursorA(HINSTANCE,const char*);
DWORD SetClassLongA(HWND,int,LONG);
LONG SetWindowLongA(HWND,int,LONG);
int MessageBoxA(HWND,const char*,const char*,UINT);
BOOL GetClientRect(HWND,RECT*);
int GetMapMode(HDC);
BOOL DPtoLP(HDC,POINT*,int);
HBITMAP LoadBitmapA(HINSTANCE,const char*);
int GetDIBits(HDC,HBITMAP,UINT,UINT,void*,BITMAPINFO*,UINT);
BOOL PeekMessageA(MSG*,HWND,UINT,UINT,UINT);
BOOL TranslateMessage(const MSG*);
LRESULT DispatchMessageA(const MSG*);
DWORD MsgWaitForMultipleObjects(DWORD,const HANDLE*,BOOL,DWORD,DWORD);
HRESULT CoInitialize(void*);
void CoUninitialize();
HRESULT CoCreateInstance(const CLSID&,void*,DWORD,const IID&,void**);
BSTR SysAllocStringLen(const WCHAR*,UINT);
}
