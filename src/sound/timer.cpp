// INI helpers and worker thread. The clock lives in src/common/game_clock.cpp.

#include "king.h"

#define F(type, p, off) (*(type*)((BYTE*)(p) + (off)))

typedef char AsmLabel[1];
extern "C" int __cdecl strncmp(const char* a, const char* b, size_t n);
extern "C" double __cdecl atof(const char* s);

extern "C" void Thread_Main(); KING_ALIAS("_Thread_Main", "_Cached_Get@4")

KING_VAR(AsmLabel, s_N, 6761e8)                // "N", the missing value
KING_VAR(AsmLabel, s_g, 671350)                // "%g"
KING_VAR(AsmLabel, g_vtbl652de8, 652de8)

static int Ini_Get(const char* section, const char* key, const char* file, char* buf)
{
    GetPrivateProfileStringA(section, key, s_N, buf, 96, file);
    return strlen(buf) && strncmp(buf, s_N, 1);
}

extern "C" {

// [FUN_603cb0]
int __cdecl Ini_GetDouble(const char* section, const char* key, double def, double* out, const char* file)
{
    char buf[96];
    if (Ini_Get(section, key, file, buf))
        *out = atof(buf);
    else
        *out = def;
    return 0;
}

// [FUN_603d30]
int __cdecl Ini_GetFloat(const char* section, const char* key, double def, float* out, const char* file)
{
    char buf[96];
    if (Ini_Get(section, key, file, buf))
        *out = (float)atof(buf);
    else
        *out = (float)def;
    return 0;
}

// [FUN_603db0]
BOOL __cdecl Ini_PutDouble(const char* section, const char* key, double v, const char* file)
{
    char buf[96];
    sprintf(buf, s_g, v);
    return WritePrivateProfileStringA(section, key, buf, file);
}

// The worker thread: vtbl, +8 flags (bit 0: stop), +12 handle, +16 id.

// [FUN_603e20]
BYTE* __fastcall Thread_Construct(BYTE* self, void*)
{
    F(void*, self, 0) = g_vtbl652de8;
    F(int, self, 4) = 0;
    F(int, self, 8) = 0;
    return self;
}

// [FUN_603e60]
void __fastcall Thread_Start(BYTE* self, void*)
{
    F(HANDLE, self, 12) =
        CreateThread(0, 0, (LPTHREAD_START_ROUTINE)Thread_Main, self, 0, (DWORD*)(self + 16));
}

// [FUN_603e80]
DWORD __fastcall Thread_Wait(BYTE* self, void*)
{
    return WaitForSingleObject(F(HANDLE, self, 12), INFINITE);
}

// [FUN_603e90]
void __fastcall Thread_Destroy(BYTE* self, void*)
{
    F(void*, self, 0) = g_vtbl652de8;
    F(DWORD, self, 8) |= 1;
    Thread_Wait(self, 0);
    CloseHandle(F(HANDLE, self, 12));
}

}

// ---------------------------------------------------------------------------
// Small virtual methods and static initializers.

extern "C" void FUN_603e90(); KING_ALIAS("_FUN_603e90", "@Thread_Destroy@8")

static BYTE* Tim_DeleteAfter(BYTE* self, int flags, void (*dtor)())
{
    CallThis(dtor, self);
    if (flags & 1)
        operator delete(self);
    return self;
}
// [$L_603e40]
extern "C" BYTE* __fastcall Tim603e40_DeletingDestructor(BYTE* s, void*, int flags) { return Tim_DeleteAfter(s, flags, FUN_603e90); }

// ---------------------------------------------------------------------------
// Small methods: table constructors and clears, list teardown, cursor handling, flag maps.

// [$L_603df0] the cached value of t (slot 4 once, flag 1 skips it), marking it read (flag 2)
extern "C" int __stdcall Cached_Get(BYTE* t)
{
    if (!(F(BYTE, t, 8) & 1))
        F(int, t, 4) = CallVirt<int>(t, 4);
    F(DWORD, t, 8) |= 2;
    return F(int, t, 4);
}
