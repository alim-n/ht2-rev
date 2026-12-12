#include "abi.h"
// Legacy Russian release. Code page 0 selects the original ANSI encoding.
static constexpr WCHAR cp1251[] =
    u"\u0402\u0403\u201a\u0453\u201e\u2026\u2020\u2021\u20ac\u2030\u0409\u2039\u040a\u040c\u040b\u040f"
    u"\u0452\u2018\u2019\u201c\u201d\u2022\u2013\u2014\ufffd\u2122\u0459\u203a\u045a\u045c\u045b\u045f"
    u"\u00a0\u040e\u045e\u0408\u00a4\u0490\u00a6\u00a7\u0401\u00a9\u0404\u00ab\u00ac\u00ad\u00ae\u0407"
    u"\u00b0\u00b1\u0406\u0456\u0491\u00b5\u00b6\u00b7\u0451\u2116\u0454\u00bb\u0458\u0405\u0455\u0457"
    u"\u0410\u0411\u0412\u0413\u0414\u0415\u0416\u0417\u0418\u0419\u041a\u041b\u041c\u041d\u041e\u041f"
    u"\u0420\u0421\u0422\u0423\u0424\u0425\u0426\u0427\u0428\u0429\u042a\u042b\u042c\u042d\u042e\u042f"
    u"\u0430\u0431\u0432\u0433\u0434\u0435\u0436\u0437\u0438\u0439\u043a\u043b\u043c\u043d\u043e\u043f"
    u"\u0440\u0441\u0442\u0443\u0444\u0445\u0446\u0447\u0448\u0449\u044a\u044b\u044c\u044d\u044e\u044f"
;
int MultiByteToWideChar(UINT cp,DWORD,const char* src,int count,WCHAR* out,int cap){
    if((cp&&cp!=1251)||!src||count< -1||cap<0)return 0;
    if(count==-1)count=strlen(src)+1;
    if(!cap)return count;
    if(!out||cap<count)return 0;
    for(int i=0;i<count;++i){
        BYTE b=BYTE(src[i]);
        out[i]=b<128?WCHAR(b):cp1251[b-128];
    }
    return count;
}
int WideCharToMultiByte(UINT cp,DWORD,const WCHAR* src,int count,char* out,int cap,const char* fallback,BOOL* used){
    if((cp&&cp!=1251)||!src||count< -1||cap<0)return 0;
    if(count==-1){count=0;while(src[count++]){}}
    if(!cap)return count;
    if(!out||cap<count)return 0;
    if(used)*used=0;
    for(int i=0;i<count;++i){
        if(src[i]<128){out[i]=char(src[i]);continue;}
        int j=0;
        while(j<128&&cp1251[j]!=src[i])++j;
        if(j<128)out[i]=char(128+j);
        else {out[i]=fallback?*fallback:'?';if(used)*used=1;}
    }
    return count;
}

// Length-prefixed UTF-16 strings used at the media interface.
BSTR ht2_host::SysAllocStringLen(const WCHAR* src,UINT n){
    if(n>(UINT32_MAX-6)/2)return nullptr;
    auto* p=static_cast<DWORD*>(calloc(1,6+2*n));
    if(!p)return nullptr;
    *p=n*2;
    if(src)memcpy(p+1,src,n*2);
    return reinterpret_cast<BSTR>(p+1);
}
extern "C" void SysFreeString(WCHAR* p){if(p)free(reinterpret_cast<DWORD*>(p)-1);}
