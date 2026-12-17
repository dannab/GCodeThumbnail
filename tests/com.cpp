#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <propsys.h>
#include <thumbcache.h>
#include <cstring>
#include <iostream>
static const CLSID clsid={0x3ac188e0,0x5514,0x48c1,{0xab,0x0a,0x5b,0x5b,0x82,0x02,0x83,0xd1}};
int wmain(int argc,wchar_t** argv){
    if(argc!=2)return 1; if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 2;
    HMODULE h=LoadLibraryW(argv[1]);if(!h)return 3;
    using Get=HRESULT (WINAPI*)(REFCLSID,REFIID,void**);auto get=reinterpret_cast<Get>(GetProcAddress(h,"DllGetClassObject"));if(!get)return 4;
    IClassFactory* f=nullptr;if(FAILED(get(clsid,IID_IClassFactory,reinterpret_cast<void**>(&f))))return 5;
    IInitializeWithStream* init=nullptr;if(FAILED(f->CreateInstance(nullptr,__uuidof(IInitializeWithStream),reinterpret_cast<void**>(&init))))return 6;
    IStream* s=nullptr;if(FAILED(CreateStreamOnHGlobal(nullptr,TRUE,&s)))return 7;
    const char* text="G90 G21\nG0 X0 Y0 Z0\nG1 X10\nY10\nX0\nY0\n";ULONG written=0;if(FAILED(s->Write(text,static_cast<ULONG>(strlen(text)),&written)))return 8;
    if(FAILED(init->Initialize(s,STGM_READ)))return 9;
    IThumbnailProvider* thumb=nullptr;if(FAILED(init->QueryInterface(__uuidof(IThumbnailProvider),reinterpret_cast<void**>(&thumb))))return 10;
    HBITMAP bmp=nullptr;WTS_ALPHATYPE alpha=WTSAT_UNKNOWN;if(FAILED(thumb->GetThumbnail(128,&bmp,&alpha))||!bmp||alpha!=WTSAT_RGB)return 11;
    BITMAP bm{};if(!GetObjectW(bmp,sizeof(bm),&bm)||bm.bmWidth>128||bm.bmHeight>128||bm.bmWidth<=0||bm.bmHeight<=0)return 12;
    DeleteObject(bmp);thumb->Release();init->Release();s->Release();f->Release();FreeLibrary(h);CoUninitialize();std::cout<<"COM bitmap test passed\n";return 0;
}
