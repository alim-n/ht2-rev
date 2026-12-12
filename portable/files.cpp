#include "abi.h"
#include <algorithm>
#include <cctype>
#include <dirent.h>
#include <fnmatch.h>
#include <string>
#include <vector>
#include <limits.h>

namespace {
using std::string;
string lower(string value) {
    for (auto& c:value) c=char(std::tolower(static_cast<unsigned char>(c)));
    return value;
}
// Original asset references mix uppercase and lowercase components.
// Prefer exact names on case-sensitive filesystems, then try ASCII folding.
string path(const char* name) {
    string p(name);
    std::replace(p.begin(),p.end(),'\\','/');
    if (p.empty() || access(p.c_str(),F_OK)==0) return p;
    for (size_t start=0;start<p.size();) {
        size_t end=p.find('/',start);
        string component=p.substr(start,end-start);
        if (!component.empty() && component.find_first_of("*?")==string::npos &&
            access(p.substr(0,end).c_str(),F_OK)!=0) {
            DIR* dir=opendir(start?p.substr(0,start).c_str():".");
            if (!dir) break;
            while (auto* entry=readdir(dir)) {
                if (strcasecmp(entry->d_name,component.c_str())==0) {
                    p.replace(start,component.size(),entry->d_name);
                    break;
                }
            }
            closedir(dir);
        }
        if (end==string::npos) break;
        start=end+1;
    }
    return p;
}
string trim(const string& in) {
    const auto i=in.find_first_not_of(" \t\r\n");
    return i==string::npos ? "" : in.substr(i,in.find_last_not_of(" \t\r\n")-i+1);
}
bool same(const string& a,const char* b) {return strcasecmp(a.c_str(),b)==0;}
struct Profile {
    std::vector<string> lines;
    size_t start=string::npos,stop=0,index=string::npos;
    bool load(const char* file,const char* section,const char* key) {
        FILE* f=ht2_fopen(file,"rb");
        if(!f)return errno==ENOENT;
        string line;
        int ch;
        while((ch=fgetc(f))!=EOF){
            if(ch=='\n'){lines.push_back(line);line.clear();}
            else if(ch!='\r')line+=char(ch);
        }
        if(!line.empty())lines.push_back(line);
        const bool ok=!ferror(f);
        fclose(f);
        stop=lines.size();
        for(size_t i=0;i<lines.size();++i) {
            auto s=trim(lines[i]);
            if(s.empty()||s[0]==';'||s[0]=='#')continue;
            if(s.front()=='['&&s.back()==']') {
                if(start!=string::npos){stop=i;break;}
                if(same(trim(s.substr(1,s.size()-2)),section))start=i;
            } else if(start!=string::npos && index==string::npos && key){
                auto eq=s.find('=');
                if(eq!=string::npos && same(trim(s.substr(0,eq)),key))index=i;
            }
        }
        return ok;
    }
};
struct Search { DIR* dir; string base,pattern; };
void date(time_t t,SYSTEMTIME* out,bool local) {
    tm m{};
    if(local)localtime_r(&t,&m);else gmtime_r(&t,&m);
    *out={WORD(m.tm_year+1900),WORD(m.tm_mon+1),WORD(m.tm_wday),WORD(m.tm_mday),
          WORD(m.tm_hour),WORD(m.tm_min),WORD(m.tm_sec),0};
}
constexpr int64_t epoch=11644473600LL;
FILETIME ft(time_t t) {
    uint64_t ticks=uint64_t(int64_t(t)+epoch)*10000000;
    return {DWORD(ticks),DWORD(ticks>>32)};
}
}
extern "C" FILE* ht2_fopen(const char* p,const char* mode) {return fopen(path(p).c_str(),mode);}
extern "C" int _mkdir(const char* p){return mkdir(path(p).c_str(),0777);}
int DeleteFileA(const char* p){return remove(path(p).c_str())==0;}
BOOL SetFileAttributesA(const char* p,DWORD flags) {
    struct stat st{};
    auto name=path(p);
    return flags==FILE_ATTRIBUTE_NORMAL && stat(name.c_str(),&st)==0 &&
           chmod(name.c_str(),st.st_mode|S_IWUSR)==0;
}
extern "C" int _stat(const char* file,void* data) {
    struct stat st{};
    if(stat(path(file).c_str(),&st))return -1;
    int32_t size=st.st_size,modified=st.st_mtime;
    memset(data,0,36);
    memcpy(static_cast<char*>(data)+20,&size,4);
    memcpy(static_cast<char*>(data)+28,&modified,4);
    return 0;
}
DWORD GetPrivateProfileStringA(const char* sec,const char* key,const char* def,char* buf,DWORD n,const char* file){
    if(!n||!buf)return 0;
    string value=def?def:"";
    Profile ini;
    if(sec&&key&&file&&ini.load(file,sec,key)&&ini.index!=string::npos){
        auto& line=ini.lines[ini.index];
        value=trim(line.substr(line.find('=')+1));
        if(value.size()>1 && (value.front()=='"'||value.front()==39)&&value.front()==value.back())
            value=value.substr(1,value.size()-2);
    }
    auto len=std::min<size_t>(value.size(),n-1);
    memcpy(buf,value.data(),len);
    buf[len]=0;
    return len;
}
UINT GetPrivateProfileIntA(const char* s,const char* key,int def,const char* file){
    char buf[64];
    return GetPrivateProfileStringA(s,key,"",buf,sizeof buf,file)?UINT(strtol(buf,nullptr,0)):UINT(def);
}
BOOL WritePrivateProfileStringA(const char* sec,const char* key,const char* val,const char* file){
    if(!file||!sec)return 0;
    Profile p;
    if(!p.load(file,sec,key))return 0;
    auto& lines=p.lines;
    if(!key) {
        if(p.start==string::npos)return 1;
        lines.erase(lines.begin()+p.start,lines.begin()+p.stop);
    } else if(!val) {
        if(p.index==string::npos)return 1;
        lines.erase(lines.begin()+p.index);
    } else {
        string entry=string(key)+"="+val;
        if(p.index!=string::npos)lines[p.index]=entry;
        else if(p.start!=string::npos)lines.insert(lines.begin()+p.stop,entry);
        else {lines.push_back(string("[")+sec+"]");lines.push_back(entry);}
    }
    auto name=path(file);
    auto tmp=name+".tmp.XXXXXX";
    int fd=mkstemp(tmp.data());
    if(fd<0)return 0;
    FILE* f=fdopen(fd,"wb");
    if(!f){close(fd);remove(tmp.c_str());return 0;}
    bool ok=true;
    for(auto& line:lines)if(fprintf(f,"%s\r\n",line.c_str())<0)ok=false;
    if(fclose(f)||!ok||rename(tmp.c_str(),name.c_str())){remove(tmp.c_str());return 0;}
    return 1;
}
void GetLocalTime(SYSTEMTIME* out){date(time(nullptr),out,true);}
BOOL FileTimeToSystemTime(const FILETIME* f,SYSTEMTIME* t){
    auto ticks=(uint64_t(f->dwHighDateTime)<<32)|f->dwLowDateTime;
    date(time_t(int64_t(ticks/10000000)-epoch),t,false);
    t->wMilliseconds=WORD(ticks/10000%1000);
    return 1;
}
DWORD GetCurrentDirectoryA(DWORD n,char* out){
    char dir[PATH_MAX];
    if(!getcwd(dir,sizeof dir))return 0;
    auto len=strlen(dir);
    if(len>=n)return len+1;
    memcpy(out,dir,len+1);
    return len;
}
DWORD GetFullPathNameA(const char* p,DWORD n,char* out,char** part){
    auto file=path(p);
    if(file.empty())return 0;
    if(file[0]!='/'){
        char dir[PATH_MAX];
        if(!getcwd(dir,sizeof dir))return 0;
        file=string(dir)+"/"+file;
    }
    string result;
    for(size_t i=0;i<file.size();){
        auto j=file.find('/',i);
        auto token=file.substr(i,j-i);
        if(token=="..")result.erase(result.empty()?0:result.rfind('/'));
        else if(!token.empty()&&token!=".")result+="/"+token;
        if(j==string::npos)break;
        i=j+1;
    }
    if(result.empty()||file.back()=='/')result+="/";
    if(n<=result.size())return result.size()+1;
    memcpy(out,result.c_str(),result.size()+1);
    if(part)*part=result.back()=='/'?nullptr:strrchr(out,'/')+1;
    return result.size();
}
BOOL FindNextFileA(HANDLE h,WIN32_FIND_DATAA* out){
    auto* s=static_cast<Search*>(h);
    while(auto* d=readdir(s->dir)){
        if(fnmatch(s->pattern.c_str(),lower(d->d_name).c_str(),0)||strlen(d->d_name)>=sizeof out->cFileName)continue;
        struct stat st{};
        if(stat((s->base+d->d_name).c_str(),&st))continue;
        *out={};
        out->dwFileAttributes=S_ISDIR(st.st_mode)?FILE_ATTRIBUTE_DIRECTORY:FILE_ATTRIBUTE_NORMAL;
        out->nFileSizeLow=DWORD(st.st_size);
        out->nFileSizeHigh=DWORD(uint64_t(st.st_size)>>32);
        out->ftLastWriteTime=ft(st.st_mtime);
        out->ftCreationTime=ft(st.st_ctime);
        out->ftLastAccessTime=ft(st.st_atime);
        strcpy(out->cFileName,d->d_name);
        return 1;
    }
    return 0;
}
BOOL FindClose(HANDLE h){
    if(!h||h==INVALID_HANDLE_VALUE)return 0;
    auto* s=static_cast<Search*>(h);
    int err=closedir(s->dir);
    delete s;
    return !err;
}
HANDLE FindFirstFileA(const char* p,WIN32_FIND_DATAA* out){
    auto name=path(p);
    auto pos=name.rfind('/')+1;
    string base=pos?name.substr(0,pos):"./",pattern=name.substr(pos);
    DIR* dir=opendir(base.c_str());
    if(!dir)return INVALID_HANDLE_VALUE;
    Search* h=new Search{dir,base,pattern=="*.*"?"*":lower(pattern)};
    if(FindNextFileA(h,out))return h;
    FindClose(h);
    return INVALID_HANDLE_VALUE;
}
int ht2_open_read(const char* p){return open(path(p).c_str(),O_RDONLY);}
