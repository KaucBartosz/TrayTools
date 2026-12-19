#define _UNICODE
#include <windows.h>
#include <shellapi.h>
#include <mmdeviceapi.h>
#include <strsafe.h>
#include "../TrayStartup.h"

namespace {
constexpr UINT tray = WM_APP+1, changed = WM_APP+2;
const UINT taskbar = RegisterWindowMessageW(L"TaskbarCreated");
constexpr LPCWSTR ids[] = {
    L"{0.0.0.00000000}.{e2dd93e3-3c9a-48d7-b531-79cb8b79cca9}",
    L"{0.0.0.00000000}.{4a9fbd93-c897-43b0-8fcb-2da185d6042d}"
};
constexpr LPCWSTR labels[] = {L"4 - EV2333W (3 — AMD High Definition Audio Device)",
                              L"Słuchawki (2 — High Definition Audio Device)"};
IMMDeviceEnumerator* devices = nullptr;
NOTIFYICONDATAW icons[2]{};
HICON images[2][2]{};

} // namespace

// Keep external linkage: the implementation lives in Windows. With internal
// linkage GCC can devirtualize this COM call to an unreachable target.
// IPolicyConfig is an undocumented Windows interface. Keep the ten unused slots.
struct Policy : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetMixFormat() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDeviceFormat() = 0;
    virtual HRESULT STDMETHODCALLTYPE ResetDeviceFormat() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDeviceFormat() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetProcessingPeriod() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetProcessingPeriod() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetShareMode() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetShareMode() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPropertyValue() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPropertyValue() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(LPCWSTR, ERole) = 0;
};

namespace {
bool selectOutput(int i) {
    if (!devices) return false;
    IMMDevice* device = nullptr;
    if (FAILED(devices->GetDevice(ids[i], &device))) return false;
    DWORD state = 0;
    device->GetState(&state);
    device->Release();
    if (state != DEVICE_STATE_ACTIVE) return false;
    CLSID cls;
    IID iid;
    CLSIDFromString(L"{870AF99C-171D-4F9E-AF0D-E63DF40C2BC9}", &cls);
    IIDFromString(L"{F8679F50-850A-41CF-9C72-430F290290C8}", &iid);
    Policy* policy = nullptr;
    if (FAILED(CoCreateInstance(cls,nullptr,CLSCTX_INPROC_SERVER,iid,(void**)&policy))) return false;
    bool ok = SUCCEEDED(policy->SetDefaultEndpoint(ids[i], eConsole)) &&
              SUCCEEDED(policy->SetDefaultEndpoint(ids[i], eMultimedia));
    policy->Release();
    return ok;
}

class Listener final : public IMMNotificationClient {
    LONG refs = 1; // The process owns the initial reference for its lifetime.
    HWND window;
public:
    explicit Listener(HWND w): window(w) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (iid != IID_IUnknown && iid != __uuidof(IMMNotificationClient)) return E_NOINTERFACE;
        *out = static_cast<IMMNotificationClient*>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs); }
    ULONG STDMETHODCALLTYPE Release() override {
        return InterlockedDecrement(&refs);
    }
    HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow f, ERole r, LPCWSTR) override {
        if (f == eRender && r == eMultimedia) PostMessageW(window,changed,0,0);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR,DWORD) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR,const PROPERTYKEY) override { return S_OK; }
};
Listener* listener = nullptr;

// Monitor (#10), centred on the screen at (16, 13.5) on the 32 px grid.
bool monitorPixel(double x, double y) {
    const double ax = x < 0 ? -x : x;
    const double ay = y < 0 ? -y : y;
    auto rounded = [](double u, double v, double w, double h, double r) {
        double dx = u > w-r ? u-w+r : 0;
        double dy = v > h-r ? v-h+r : 0;
        return dx*dx + dy*dy <= r*r;
    };
    const bool frame = rounded(ax,ay,15,10.5,3) && !rounded(ax,ay,12,7.5,1);
    const bool stand = (ax<=3 && y>=9.5 && y<=13.5) ||
                       rounded(ax,y<15 ? 15-y : y-15,8,1.5,1);
    const bool speaker = x>=-7 && x<=1 && (ay<=2.5 || ay<=4.9+0.6*x);
    const double radius2 = x*x + y*y;
    const double dx = x-4.854, dy = ay-3.527;
    const bool wave = (ay<=0.72654*x && radius2>=23.04 && radius2<=51.84) ||
                      dx*dx+dy*dy<=1.44;
    return frame || stand || speaker || wave;
}

HICON draw(bool phones, bool active) {
    // Sample the silhouette at 4x resolution and store premultiplied BGRA.
    constexpr int n = 32;
    DWORD pixels[n*n]{};
    BYTE mask[n*n/8]{};
    for (int y=0;y<n;y++) for (int x=0;x<n;x++) {
        int count = 0;
        for (int a=0;a<4;a++) for (int b=0;b<4;b++) {
            double u=x+(a+.5)/4-16, v=y+(b+.5)/4-16;
            double d=u*u+v*v;
            if (phones) {
                count += (v<0 && d>=100 && d<=196) ||
                         (v>=-1 && v<12 && u*u>=36 && u*u<=196);
            } else {
                count += monitorPixel(u,v+2.5);
            }
        }
        DWORD alpha=count*255/16;
        pixels[y*n+x]=(alpha<<24) | ((active?48:182)*count/16<<16) |
                      ((active?232:191)*count/16<<8) | ((active?174:205)*count/16);
    }
    ICONINFO info{TRUE,0,0,CreateBitmap(n,n,1,1,mask),CreateBitmap(n,n,1,32,pixels)};
    HICON result=CreateIconIndirect(&info);
    DeleteObject(info.hbmMask);
    DeleteObject(info.hbmColor);
    return result;
}

void refresh(HWND w, bool add=false) {
    IMMDevice* device = nullptr;
    LPWSTR id = nullptr;
    if (devices && SUCCEEDED(devices->GetDefaultAudioEndpoint(eRender,eMultimedia,&device))) {
        device->GetId(&id);
        device->Release();
    }
    bool retry = false;
    for (int i=0;i<2;i++) {
        auto& icon=icons[i];
        bool on=id && !_wcsicmp(id,ids[i]);
        icon.hIcon=images[i][on];
        StringCchPrintfW(icon.szTip,ARRAYSIZE(icon.szTip),L"%ls%ls",on?L"Aktywne • ":L"",labels[i]);
        if (!Shell_NotifyIconW(add?NIM_ADD:NIM_MODIFY,&icon) &&
            !Shell_NotifyIconW(add?NIM_MODIFY:NIM_ADD,&icon)) retry=true;
    }
    CoTaskMemFree(id);
    if (retry) SetTimer(w,1,3000,nullptr);
}

void connectAudio(HWND w) {
    if (!devices) {
        if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,
                                    IID_PPV_ARGS(&devices))) ||
            FAILED(devices->RegisterEndpointNotificationCallback(listener))) {
            if (devices) devices->Release();
            devices=nullptr;
            SetTimer(w,1,3000,nullptr);
        }
    }
}

LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg==taskbar && listener) { refresh(w,true); return 0; }
    switch (msg) {
    case WM_CREATE: {
        // One hidden window per process. Keep the callback alive through COM shutdown.
        static Listener client(w);
        listener=&client;
        for (int i=0;i<2;i++) {
            auto& icon=icons[i];
            icon.cbSize=sizeof(icon);
            icon.hWnd=w;
            icon.uID=i+1;
            icon.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;
            icon.uCallbackMessage=tray;
            images[i][0]=draw(i,false);
            images[i][1]=draw(i,true);
        }
        connectAudio(w);
        refresh(w,true);
        return 0;
    }
    case WM_TIMER:
        KillTimer(w,1);
        connectAudio(w);
        refresh(w);
        return 0;
    case changed:
        refresh(w);
        return 0;
    case tray:
        if (wp<1 || wp>2) return 0;
        if (lp==WM_LBUTTONUP) {
            if (!selectOutput(int(wp-1))) {
                auto notice=icons[wp-1];
                notice.uFlags=NIF_INFO;
                notice.dwInfoFlags=NIIF_WARNING;
                wcscpy_s(notice.szInfoTitle,L"Nie można zmienić wyjścia audio");
                StringCchPrintfW(notice.szInfo,ARRAYSIZE(notice.szInfo),L"Sprawdź połączenie z urządzeniem %ls.",labels[wp-1]);
                Shell_NotifyIconW(NIM_MODIFY,&notice);
            }
            refresh(w);
        } else if (lp==WM_RBUTTONUP) {
            POINT p;
            GetCursorPos(&p);
            HMENU menu=CreatePopupMenu();
            TrayStartup startup(L"TrayAudio");
            startup.append(menu,2);
            AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
            AppendMenuW(menu,MF_STRING,1,L"Zakończ");
            SetForegroundWindow(w);
            int choice=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,w,nullptr);
            DestroyMenu(menu);
            if (choice==2) startup.toggle(w);
            PostMessageW(w,choice==1?WM_CLOSE:WM_NULL,0,0);
        }
        return 0;
    case WM_DESTROY:
        if (devices) {
            devices->UnregisterEndpointNotificationCallback(listener);
            devices->Release();
        }
        listener=nullptr;
        for (auto& icon:icons) Shell_NotifyIconW(NIM_DELETE,&icon);
        for (auto& pair:images) for (auto image:pair) DestroyIcon(image);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int) {
    // The tray thread has no text input controls.
    ImmDisableIME(0);
    HANDLE mutex=CreateMutexW(nullptr,FALSE,L"Local\\TrayAudio_EV2333W");
    if (!mutex || GetLastError()==ERROR_ALREADY_EXISTS) return 0;
    if (FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))) return 1;
    WNDCLASSW cls{};
    cls.hInstance=instance;
    cls.lpfnWndProc=proc;
    cls.lpszClassName=L"TrayAudioNative";
    if (!RegisterClassW(&cls) || !CreateWindowW(cls.lpszClassName,L"TrayAudio",0,
            0,0,0,0,nullptr,nullptr,instance,nullptr)) return 1;
    MSG msg;
    while (GetMessageW(&msg,nullptr,0,0)>0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    CoUninitialize();
    CloseHandle(mutex);
    return 0;
}

