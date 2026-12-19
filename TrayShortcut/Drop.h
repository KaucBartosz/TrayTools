#pragma once
#include <oleidl.h>
constexpr UINT dropMessage=WM_APP+24;
std::vector<wstring> dropped;
UINT dropGroup=0;
struct DrawerDrop final : IDropTarget {
    ULONG refs=1;
    bool supported=false;
    UINT group;
    explicit DrawerDrop(UINT id):group(id){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid,void** out) override {
        *out=nullptr;
        if(iid!=IID_IUnknown && iid!=IID_IDropTarget) return E_NOINTERFACE;
        *out=this;AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override {return ++refs;}
    ULONG STDMETHODCALLTYPE Release() override {
        auto n=--refs;if(!n) delete this;return n;
    }
    static CLIPFORMAT url(){static auto cf=RegisterClipboardFormatW(L"UniformResourceLocatorW");return CLIPFORMAT(cf);}
    static FORMATETC format(CLIPFORMAT cf){return {cf,nullptr,DVASPECT_CONTENT,-1,TYMED_HGLOBAL};}
    HRESULT STDMETHODCALLTYPE DragEnter(IDataObject* data,DWORD,POINTL,DWORD* effect) override {
        supported=false;
        for(CLIPFORMAT cf:{CLIPFORMAT(CF_HDROP),url(),CLIPFORMAT(CF_UNICODETEXT)}){
            auto f=format(cf);if(data->QueryGetData(&f)==S_OK) supported=true;
        }
        *effect&=supported?DROPEFFECT_COPY:DROPEFFECT_NONE;return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DragOver(DWORD,POINTL,DWORD* effect) override {
        *effect&=supported?DROPEFFECT_COPY:DROPEFFECT_NONE;return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DragLeave() override {supported=false;return S_OK;}
    HRESULT STDMETHODCALLTYPE Drop(IDataObject* data,DWORD,POINTL,DWORD* effect) override {
        *effect=DROPEFFECT_NONE;
        if(!dropped.empty()) return S_OK;
        for(CLIPFORMAT cf:{CLIPFORMAT(CF_HDROP),url(),CLIPFORMAT(CF_UNICODETEXT)}){
            auto f=format(cf);STGMEDIUM m{};
            if(FAILED(data->GetData(&f,&m))) continue;
            if(cf==CF_HDROP){
                auto hd=(HDROP)m.hGlobal;
                UINT n=DragQueryFileW(hd,UINT_MAX,nullptr,0);
                std::vector<wchar_t> path(32768);
                for(UINT i=0;i<n && i<10000;i++)
                    if(DragQueryFileW(hd,i,path.data(),UINT(path.size()))) dropped.emplace_back(path.data());
            } else {
                auto p=(LPCWSTR)GlobalLock(m.hGlobal);
                if(p){
                    auto n=std::min<size_t>(32767,GlobalSize(m.hGlobal)/2);
                    auto value=clean(wstring(p,wcsnlen(p,n)));
                    if(identify(value)) dropped.push_back(value);
                    GlobalUnlock(m.hGlobal);
                }
            }
            ReleaseStgMedium(&m);
            if(!dropped.empty()){
                dropGroup=group;PostMessageW(Tray::hwnd,dropMessage,0,0);*effect=DROPEFFECT_COPY;break;
            }
        }
        return S_OK;
    }
};
