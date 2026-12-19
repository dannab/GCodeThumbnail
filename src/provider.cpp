#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <propsys.h>
#include <thumbcache.h>
#include <atomic>
#include <chrono>
#include <cstring>
#include <new>
#include <string>
#include "core.hpp"
#if defined(GCT_STL) || defined(GCT_OBJ)
#include "mesh.hpp"
#endif
// {3AC188E0-5514-48C1-AB0A-5B5B820283D1}
#if defined(GCT_STL)
static const CLSID clsid={0xa2e38c41,0x324a,0x48be,{0xaf,0x40,0x6e,0x90,0x82,0x11,0xf1,0x01}};
#elif defined(GCT_OBJ)
static const CLSID clsid={0xa2e38c42,0x324a,0x48be,{0xaf,0x40,0x6e,0x90,0x82,0x11,0xf1,0x02}};
#else
static const CLSID clsid={0x3ac188e0,0x5514,0x48c1,{0xab,0x0a,0x5b,0x5b,0x82,0x02,0x83,0xd1}};
#endif
static std::atomic<long> objects{0}, locks{0};
class Provider final:public IInitializeWithStream,public IThumbnailProvider {
    std::atomic<ULONG> refs{1}; IStream* stream=nullptr;
public:
    Provider(){++objects;} ~Provider(){if(stream)stream->Release();--objects;}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** pp) override {
        if(!pp)return E_POINTER;*pp=nullptr;
        if(id==IID_IUnknown||id==__uuidof(IInitializeWithStream))*pp=static_cast<IInitializeWithStream*>(this);
        else if(id==__uuidof(IThumbnailProvider))*pp=static_cast<IThumbnailProvider*>(this);else return E_NOINTERFACE;
        AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override {return ++refs;}
    ULONG STDMETHODCALLTYPE Release() override {ULONG n=--refs;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE Initialize(IStream* s,DWORD) override {if(!s)return E_INVALIDARG;if(stream)return HRESULT_FROM_WIN32(ERROR_ALREADY_INITIALIZED);s->AddRef();stream=s;return S_OK;}
    HRESULT STDMETHODCALLTYPE GetThumbnail(UINT cx,HBITMAP* bitmap,WTS_ALPHATYPE* alpha) override {
        if(!bitmap||!alpha)return E_POINTER;*bitmap=nullptr;*alpha=WTSAT_UNKNOWN;if(!stream||!cx)return E_INVALIDARG;
        try {
            #if defined(GCT_STL) || defined(GCT_OBJ)
            constexpr size_t maxBytes=256ull*1024*1024;
#else
            constexpr size_t maxBytes=64ull*1024*1024;
#endif
            STATSTG stat{};
            if(SUCCEEDED(stream->Stat(&stat,STATFLAG_NONAME))&&stat.cbSize.QuadPart>maxBytes)return E_FAIL;
            LARGE_INTEGER zero{}; HRESULT hr=stream->Seek(zero,STREAM_SEEK_SET,nullptr);if(FAILED(hr))return hr;
            std::string contents; char buffer[65536]; auto start=std::chrono::steady_clock::now();
            for(;;){ULONG got=0;hr=stream->Read(buffer,sizeof buffer,&got);if(FAILED(hr))return hr;
                if(contents.size()+got>maxBytes||std::chrono::steady_clock::now()-start>std::chrono::seconds(3))return E_FAIL;
                contents.append(buffer,got);if(hr==S_FALSE||!got)break;}
            #if defined(GCT_STL)
            auto im=mesh::render(contents,mesh::Format::STL,cx,mesh::ViewMode::FixedBottom).image;
#elif defined(GCT_OBJ)
            auto im=mesh::render(contents,mesh::Format::OBJ,cx,mesh::ViewMode::FixedBottom).image;
#else
            auto im=gc::render(gc::parse(contents),cx);
#endif
            if(im.pixels.empty())return E_FAIL;
            BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=static_cast<LONG>(im.width);bi.bmiHeader.biHeight=-static_cast<LONG>(im.height);bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
            void* bits=nullptr;HBITMAP hb=CreateDIBSection(nullptr,&bi,DIB_RGB_COLORS,&bits,nullptr,0);if(!hb||!bits){if(hb)DeleteObject(hb);return E_OUTOFMEMORY;}
            std::memcpy(bits,im.pixels.data(),im.pixels.size()*sizeof(std::uint32_t));*bitmap=hb;*alpha=WTSAT_RGB;return S_OK;
        }catch(std::bad_alloc const&){return E_OUTOFMEMORY;}catch(...){return E_FAIL;}
    }
};
class Factory final:public IClassFactory {
    std::atomic<ULONG> refs{1};
public:
    Factory(){++objects;}~Factory(){--objects;}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** pp) override{if(!pp)return E_POINTER;*pp=nullptr;if(id!=IID_IUnknown&&id!=IID_IClassFactory)return E_NOINTERFACE;*pp=static_cast<IClassFactory*>(this);AddRef();return S_OK;}
    ULONG STDMETHODCALLTYPE AddRef() override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release() override{auto n=--refs;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer,REFIID id,void** pp) override{if(!pp)return E_POINTER;*pp=nullptr;if(outer)return CLASS_E_NOAGGREGATION;auto p=new(std::nothrow)Provider;if(!p)return E_OUTOFMEMORY;auto hr=p->QueryInterface(id,pp);p->Release();return hr;}
    HRESULT STDMETHODCALLTYPE LockServer(BOOL lock) override{if(lock)++locks;else --locks;return S_OK;}
};
STDAPI DllGetClassObject(REFCLSID c,REFIID id,void** pp){if(!pp)return E_POINTER;*pp=nullptr;if(c!=clsid)return CLASS_E_CLASSNOTAVAILABLE;auto f=new(std::nothrow)Factory;if(!f)return E_OUTOFMEMORY;auto hr=f->QueryInterface(id,pp);f->Release();return hr;}
STDAPI DllCanUnloadNow(){return objects==0&&locks==0?S_OK:S_FALSE;}
