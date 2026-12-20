#pragma once
#include <audioclient.h>
#include <cmath>

namespace Tone {
template<class T> struct Ref {
    T* p=nullptr;
    ~Ref(){ if(p) p->Release(); }
    T* operator->() const { return p; }
};

// Render on the chosen endpoint without changing the system default.
bool play(LPCWSTR id) {
    Ref<IMMDeviceEnumerator> enumerator;
    Ref<IMMDevice> device;
    Ref<IAudioClient> client;
    Ref<IAudioRenderClient> render;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&enumerator.p))) ||
        FAILED(enumerator->GetDevice(id,&device.p)) ||
        FAILED(device->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,(void**)&client.p))) return false;
    WAVEFORMATEX format{WAVE_FORMAT_PCM,2,48000,192000,4,16,0};
    constexpr DWORD convert=0x80000000u; // AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM
    constexpr UINT frames=9600;
    UINT capacity=0;
    BYTE* bytes=nullptr;
    if (FAILED(client->Initialize(AUDCLNT_SHAREMODE_SHARED,convert,2500000,0,&format,nullptr)) ||
        FAILED(client->GetBufferSize(&capacity)) || capacity<frames ||
        FAILED(client->GetService(IID_PPV_ARGS(&render.p))) ||
        FAILED(render->GetBuffer(frames,&bytes))) return false;
    auto samples=reinterpret_cast<short*>(bytes);
    for (UINT i=0;i<frames;i++) {
        double envelope=sin(3.141592653589793*i/frames);
        samples[2*i]=samples[2*i+1]=short(2200*envelope*envelope*sin(6.28318530718*660*i/48000));
    }
    if (FAILED(render->ReleaseBuffer(frames,0)) || FAILED(client->Start())) return false;
    Sleep(300);
    client->Stop();
    return true;
}

struct Job { HWND window; wchar_t id[512]; };
inline LONG busy=0;
constexpr UINT failed=WM_APP+12;
DWORD WINAPI worker(void* data) {
    auto job=static_cast<Job*>(data);
    bool ok=false;
    if (SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED))) {
        ok=play(job->id);
        CoUninitialize();
    }
    if (!ok) PostMessageW(job->window,failed,0,0);
    HeapFree(GetProcessHeap(),0,job);
    InterlockedExchange(&busy,0);
    return 0;
}
void start(HWND w,LPCWSTR id) {
    if (InterlockedExchange(&busy,1)) return;
    auto job=(Job*)HeapAlloc(GetProcessHeap(),0,sizeof(Job));
    if (job) {
        job->window=w;
        lstrcpynW(job->id,id,512);
        HANDLE thread=CreateThread(nullptr,0,worker,job,0,nullptr);
        if (thread) { CloseHandle(thread); return; }
        HeapFree(GetProcessHeap(),0,job);
    }
    InterlockedExchange(&busy,0);
    PostMessageW(w,failed,0,0);
}
}
