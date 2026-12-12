from pathlib import Path
import re
root=Path('build-portable')
# Some original object files mix subsystems. Select the non-device
# sections by source anchors so an upstream move cannot silently drop code.
def logic(p):
    s=p.read_text()
    def part(a,b):
        i=s.index(a)
        return s[i:s.index(b,i+len(a))]+'\n'
    if p.name=='renderer.cpp':
        names='g_one64b670 g_ren651798 g_q146_64b678 g_q161_64c250 g_cm7025f0'.split()
        defs=''.join(next(l for l in s.splitlines() if l.startswith('KING_VAR(') and name in l)+'\n' for name in names)
        return (s[:s.index('extern "C"')]+defs+
            part('KING_VAR(AsmLabel, g_ren651794','// Small methods: vector storage')+
            'extern "C" '+part('int __fastcall Rect_Contains(int* self, void*, int x, int y)\n{','// [FUN_5b6370]')+
            part('// === the path constructor','// === the hardware viewport')+
            part('// === joining two paths','// === the darkening tables')+
            part('// === the direction of a path','// === a light\'s strength'))
    if p.name=='force_feedback.cpp':
        return (s[:s.index('extern "C" void __cdecl Joy_Log')]+
            part('// Pools:','// x87 functions of the unit')+
            part('extern "C" void __fastcall Pool6928_Free(BYTE** self, void*)\n{','// More virtual methods')+
            part('// More virtual methods.','// Small methods: message filters')+
            part('// === a point in a triangle','// === a ground decal'))
    if p.name=='mfc.cpp':
        return '#include "king.h"\n#define F(T,p,k) (*(T*)((BYTE*)(p)+(k)))\n'+next(l for l in s.splitlines() if '__fastcall Object_Get24(BYTE* self) {' in l)+'\n'
    if p.name=='crt.cpp':
        return (s[:s.index('extern "C" int __stdcall Afx_WinMain')]+
            part('    typedef void (__cdecl* Init)();','    return Afx_WinMain').replace('    typedef','extern "C" void ht2_run_initializers(){\n    typedef')+'}\n'+
            part('// stdio for','// The old runtime\'s x87').replace('__acrt_iob_func','CRT_STREAM').replace('__debugbreak()','abort()').replace('(BYTE*)f - &g_oldIob','uintptr_t(f) - uintptr_t(&g_oldIob)')+
            part('// The old runtime\'s exception class','// MFC pieces')+'}\n'+
            part('KING_VAR(int, g_mbcInitialized','// [FUN_6317e8]').replace('_setmbcp(-3);','// The portable codec is fixed to Windows-1251.'))
    return s
# The input is an x86 symbol table. Keep the source declaration for each
# call site, but attach the undecorated target as its GCC/Clang linkage name.
# Some unrelated methods have identical base names. Distinguish them
# using the byte count already present in the game's symbol table.
overloads=set("""Pooled_Construct Path_Join Car_SendState Dash_Draw Flake_Step GridMesh_RemoveEdge List_FindName Mesh_BuildVertices Music_Construct Node_Position ParkedCar_Destroy Renderer_Construct Sound_PlayAt Stats_Draw Stream_Construct Table124_Find Vec12_FreeStorage Vec12_Reserve Vec16_Reserve Vec40_FreeStorage Vec8_FreeStorage""".split())
def unique(name,n):
    return f'{name}_args{n}'
def rename_methods(s):
    pattern=r'__fastcall +('+'|'.join(sorted(overloads))+r')\(([^()]+)\)'
    # Call sites in the defining unit use the ordinary method name.
    for name,params in re.findall(pattern,s):
        n=40 if name=='Sound_PlayAt' else 4*(1+params.count(','))
        s=re.sub(r'\b'+name+r'\b(?!@)',unique(name,n),s)
    return s
def undecorate(x):
    m=re.fullmatch(r'@(\w+)@(\d+)',x)
    if m and m[1] in overloads:return unique(m[1],m[2])
    if x.startswith('??_L'):return 'ht2_construct_array'
    if x.startswith('??_M'):return 'ht2_destroy_array'
    return re.sub(r'@\d+$','',x[1:] if x.startswith(('_','@')) else x)
aliases={}
for src in sorted(Path('src').glob('*/*')):
    if src.suffix not in ('.cpp','.h'):continue
    for a,b in re.findall(r'KING_ALIAS\("([^"]+)",\s*"([^"]+)"\)',src.read_text()):
        if a.startswith('?') or b.startswith(('FUN_', '$L_', '__imp__')):continue
        aliases[undecorate(a)]=undecorate(b)
aliases.update({"rand":"ht2_rand","srand":"ht2_srand","_strnicmp":"strncasecmp","fopen":"ht2_fopen","closesocket":"close"})
def bind(m):
    name=m[2]
    seen=set()
    while name in aliases and name not in seen:
        seen.add(name)
        name=aliases[name]
    if name==m[2]:return m[0]
    if not re.fullmatch(r'[\w$]+',name):raise ValueError(name)
    return m[1]+' __asm__("'+name+'");'
imports=re.findall(r' (\w+)\(',Path('portable/host.h').read_text().split('namespace ht2_host {')[1])
host_pattern=re.compile(r'\b(?:'+'|'.join(imports)+r')\b')
def translate(p):
    s=rename_methods(logic(p))
    s=re.sub(r'extern "C" AsmLabel (\w+);(?= KING_ALIAS)',r'extern "C" void \1();',s)
    s=re.sub(r'#include <(intrin|commctrl|oleauto|mmsystem|objbase)\.h>','',s)
    if p.name=='king.h':
        s=s[:s.index('#define WIN32_LEAN')]+'''#include "abi.h"
#include "game_clock.h"
'''+s[s.index("// The program's data"):]
        s=s[:s.index('// The game\'s C runtime')]+s[s.index('#define FILE_EOF'):]
        s=s.replace('((R(__thiscall*)(const void*, A...))fn)(self, args...)','((R(*)(const void*, void*, A...))fn)(self, nullptr, args...)')
    s=re.sub(r'^#define KING_ALIAS.*','',s,flags=re.M)
    s=re.sub(r'KING_ALIAS\([^\n)]*\)','',s)
    s=s.replace('typedef struct _iobuf FILE;','').replace('struct _iobuf','FILE')
    s=re.sub(r'__declspec\(align\((\d+)\)\)',r'alignas(\1)',s)
    s=re.sub(r'__declspec\(\w+\)','',s)
    s=re.sub(r'\b__(?:cdecl|fastcall|thiscall|stdcall)\b','',s)
    s=s.replace('__int64','long long').replace('__forceinline','inline')
    if p.name=='values.cpp':
        s=re.sub(r'extern "C" [^;\n]*\b(fread|fgets)\([^;]+;','',s)
        s=re.sub(r'(f(?:read|gets)\([^;\n]*?F\()void\*',r'\1FILE*',s)
    if p.name=='road.h':
        s=re.sub(r'extern "C" [^;\n]*\b(_open|_read|_close)\([^;]+;','',s)
    for old,new in {'_O_BINARY':'0','_O_RDONLY':'O_RDONLY','_open':'open','_read':'read','_close':'close','_stricmp':'strcasecmp','_strnicmp':'strncasecmp','wsprintfA':'sprintf','wvsprintfA':'vsprintf','lstrlenA':'strlen'}.items():
        s=re.sub(r'\b'+old+r'\b',new,s)
    s=s.replace('wchar_t','WCHAR')
    s=host_pattern.sub(lambda m:'ht2_host::'+m[0],s)
    if p.name=='ai_world.cpp':
        s='#include <new>\n'+s
        s=s.replace('extern "C" void Cxx_Throw();','')
        s=re.sub(r'    BYTE exc\[12\];\s*BadAlloc_Construct\(exc,.*?return 0;', '    return ::operator new(n);',s,flags=re.S)
    if p.name in ('game_shell.cpp','helicopter.cpp','media.cpp'):
        s=re.sub(r'^extern "C" [^;\n]*(?:StgOpenStorage|CoTaskMemFree|g_impStgCreateDocfile|g_impDirectSoundCreate)[^;\n]*;', '',s,flags=re.M)
        s=s.replace('CallStd<long>((void (*)())g_impStgOpenStorage, ','ht2_host::open_storage(')
        s=s.replace('CallStd<long>((void (*)())g_impStgCreateDocfile, ','ht2_host::create_storage(')
        s=s.replace('StgOpenStorage(', 'ht2_host::open_storage(')
        s=s.replace('CoTaskMemFree(', 'ht2_host::release_storage_name(')
        s=s.replace('((int(*)(void*, BYTE**, void*))g_impDirectSoundCreate)', 'ht2_host::create_audio')
    if p.name=='world.cpp':
        s=re.sub(r'(void +World_LogStack\(const char\* msg\)\s*\{).*?\n}',r'\1\n    if(msg) fputs(msg,stderr);\n}',s,flags=re.S)
        s=s.replace('InitCommonControls();','')
    if p.name=='game_shell.cpp':
        s=re.sub(r'(double +Cpu_SpeedFactor\(\)\s*\{).*?\n}',r'\1\n    return HT2_CPU_FACTOR;\n}',s,flags=re.S)
        s=re.sub(r'extern "C" unsigned long long +Shell_ReadTsc\(\).*?\n}', '',s,flags=re.S)
    if p.name=='framework.cpp':
        s=s.replace('(int(*)(BYTE*, BYTE*))Fw_LinkOldObject','(void*)Fw_LinkOldObject')
    if p.name in ('game_shell.cpp','vehicle.cpp'):
        s=re.sub(r'LoadLibraryA\([^)]+\)','nullptr',s)
        s=re.sub(r'GetProcAddress\(.*?\);','nullptr;',s)
        s=re.sub(r'FreeLibrary\(.*?\);','(void)lib;',s)
    if p.name=='startup.cpp':
        s=s.replace('GetLogicalDriveStringsA(1024, drives);','drives[0] = 0;').replace('GetDriveTypeA(d) == 5','false')
        s=s.replace('CreateMutexA(0, 1, "kotr_app_mutex");','SetLastError(0);')
    s=re.sub(r'^extern "C" .*?ht2_host::CoInitialize\(void\* reserved\);','',s,flags=re.M)
    s=re.sub(r'(\bextern "C"[ \t]+[^;{}\n()]*?[ *]([\w$]+)\s*\([^;{}]*?\))\s*;',bind,s)
    s=re.sub(r'extern "C" int +(?:rand\(void\)|atexit\(void +\(\*\)\(void\)\));','',s)
    if p.name=='data.cpp':
        s=s.replace('\nunsigned char KingBss[','\nalignas(32) unsigned char KingBss[')
    if p.name=='main_loop.cpp':
        # The browser calls the idle handler once per frame. The host owns
        # event delivery and presentation, never enter the MFC message loop.
        s=s[:s.index('// The compiler references')]+s[s.index('BOOL CGameApp::OnIdle'):]
        s=s[:s.index('void CGameApp::ProcessInput')]+s[s.index('void CKingApp::Frame'):]
        s=s.replace('DestroyWindow(g_hWnd);','ht2_host::destroy_window(g_hWnd);')
        s=s.replace('CWinApp::OnIdle(count);','(void)count;')
        s=s.replace('__stosb(','memset(')
        s=s.replace('return self->Run();','return static_cast<CGameApp*>(self)->OnIdle(0);')
    if p.name=='directsound.cpp':
        s=re.sub(r'^(?:extern "C" .*? __(?:cpuid|readeflags|writeeflags)|#pragma intrinsic).*','',s,flags=re.M)
        s=re.sub(r'(Cpu_Has(?:Cpuid|Tsc)\(void\)\n\{).*?\n}',r'\1\n    return 0;\n}',s,flags=re.S)
        s=s.replace('LoadLibraryA(ds_s6849f0)','ht2_host::audio_library()')
        s=s.replace('GetProcAddress(ds_72419c, ds_s6849dc)','ht2_host::audio_factory()')
        s=re.sub(r'FreeLibrary\(([^)]+)\)',r'ht2_host::release_audio(\1)',s)
    if p.name=='game_app.cpp':
        s=re.sub(r'    _set_new_(handler|mode)\(.*','',s)
        s=s.replace('strcpy(value, GetCommandLineA());','snprintf(value, sizeof value, "%s", GetCommandLineA());')
    if p.name=='timer.cpp':
        s=s.replace('extern "C" void Thread_Main() __asm__("Cached_Get");','extern "C" int Cached_Get(BYTE*);')
        s=s.replace('(LPTHREAD_START_ROUTINE)Thread_Main','+[](void* p)->DWORD { return Cached_Get(static_cast<BYTE*>(p)); }')
    s=re.sub(r'extern "C" FILE\* +fopen\(.*?\);','',s)
    s=re.sub(r'\bfopen\(', 'ht2_fopen(',s)
    # Host services and CRT differences that affect simulation results.
    s=re.sub(r'\b(s?rand)\s*\(',r'ht2_\1(',s)
    s=re.sub(r'\bRAND_MAX\b','32767',s)
    s=re.sub(r'^#pragma (?:function|intrinsic)\(.*','',s,flags=re.M)
    if p.name=='world.cpp':
        s=re.sub(r'    if \(CallStd<int>\(Ws_WSAStartup,.*?\n    }','',s,flags=re.S)
        s=s.replace('CallStd<int>(Ws_WSAGetLastError)','errno')
    if p.name=='route_search.cpp':
        s=s.replace('int fd = open(path, O_RDONLY | 0);','int fd = ht2_open_read(path);')
        s=s.replace('if (fd == -1)\n        return 1;', 'if (fd == -1) {free(buf); return 1;}')
        s=s.replace('*size += n;', 'if (n < 0) {close(fd); free(buf); return 1;}\n        *size += n;')
    if p.name=='media.cpp':
        s=s.replace('MultiByteToWideChar(0, 0, s, -1, b, n);','MultiByteToWideChar(0, 0, s, -1, b, n+1);')
    if p.name=='data_image.cpp':
        s=s.replace('void KD1410() __asm__("g_joystickObjects")','const unsigned char* const KD1410[] __asm__("g_joystickObjects")')
    return s
sources=[]
for p in sorted(Path('src').glob('*/*')):
    if p.stem in ('directdraw','input','spans','video_mode'):continue
    if p.suffix not in ('.cpp','.h'):continue
    dest=root/p
    dest.parent.mkdir(parents=True,exist_ok=True)
    if p.suffix==".cpp":sources.append(dest)
    s=translate(p)
    if not dest.exists() or dest.read_text()!=s:dest.write_text(s)
