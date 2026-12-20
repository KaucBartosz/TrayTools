#pragma once
#include <audioclient.h>
#include <cmath>

namespace Meter {
// Only the default render mix is read. Keep a short mono window in memory.
IAudioClient* client;
IAudioCaptureClient* capture;
int channels,rate;
bool floating;
float samples[1024],levels[7],wave[16];
unsigned cursor;
ULONGLONG retry,check;
LPWSTR endpoint;

void stop() {
    if (capture) capture->Release();
    if (client) { client->Stop(); client->Release(); }
    CoTaskMemFree(endpoint);
    endpoint=nullptr; client=nullptr; capture=nullptr;
    retry=check=cursor=0;
    ZeroMemory(samples,sizeof(samples));
    ZeroMemory(levels,sizeof(levels));
    ZeroMemory(wave,sizeof(wave));
}
bool connect() {
    Volume::Ref<IMMDeviceEnumerator> devices;
    Volume::Ref<IMMDevice> device;
    LPWSTR id=nullptr;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&devices.p))) ||
        FAILED(devices->GetDefaultAudioEndpoint(eRender,eMultimedia,&device.p)) ||
        FAILED(device->GetId(&id))) return false;
    if (endpoint && !wcscmp(id,endpoint)) { CoTaskMemFree(id); return true; }
    stop();
    endpoint=id;
    WAVEFORMATEX* format=nullptr;
    if (FAILED(device->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,(void**)&client)) ||
        FAILED(client->GetMixFormat(&format))) return false;
    channels=format->nChannels;
    rate=format->nSamplesPerSec;
    DWORD tag=format->wFormatTag;
    if (tag==WAVE_FORMAT_EXTENSIBLE && format->cbSize>=22)
        tag=reinterpret_cast<WAVEFORMATEXTENSIBLE*>(format)->SubFormat.Data1;
    floating=tag==WAVE_FORMAT_IEEE_FLOAT && format->wBitsPerSample==32;
    bool ok=channels && rate && (floating || (tag==WAVE_FORMAT_PCM && format->wBitsPerSample==16))
        && SUCCEEDED(client->Initialize(AUDCLNT_SHAREMODE_SHARED,AUDCLNT_STREAMFLAGS_LOOPBACK,
                                       4000000,0,format,nullptr));
    CoTaskMemFree(format);
    return ok && SUCCEEDED(client->GetService(IID_PPV_ARGS(&capture))) && SUCCEEDED(client->Start());
}
bool read(int bars,int gain,bool spectrum) {
    auto now=GetTickCount64();
    if (now<retry) return false;
    if (now>=check) {
        if (!connect()) { stop(); retry=now+3000; return false; }
        check=now+2000;
    }
    float peak=0;
    unsigned count=0;
    for (int packet=0;packet<80;packet++) {
        BYTE* data=nullptr;
        UINT32 frames=0;
        DWORD flags=0;
        auto hr=capture->GetBuffer(&data,&frames,&flags,nullptr,nullptr);
        if (hr==AUDCLNT_S_BUFFER_EMPTY) break;
        if (FAILED(hr)) { stop(); return false; }
        if(flags&AUDCLNT_BUFFERFLAGS_SILENT) {
            if(frames>=1024) ZeroMemory(samples,sizeof(samples));
            else for(UINT32 i=0;i<frames;i++) samples[(cursor+i)%1024]=0;
            cursor+=frames;
        } else for (UINT32 i=0;i<frames;i++) {
            float v=0;
            if(floating && channels==2) {
                auto p=reinterpret_cast<float*>(data)+2*i;
                v=(p[0]+p[1])*.5f;
            } else {
                for (int j=0;j<channels;j++) {
                    int k=i*channels+j;
                    v+=floating?reinterpret_cast<float*>(data)[k]:reinterpret_cast<short*>(data)[k]/32768.f;
                }
                v/=channels;
            }
            samples[cursor++%1024]=v;
            if(fabsf(v)>peak) peak=fabsf(v);
        }
        count+=frames;
        capture->ReleaseBuffer(frames);
    }
    // With no new signal, keep the normal decay but avoid filtering zeros.
    bool silent=!peak && (!count || count>=1024);
    float scale=gain*.04f;
    memmove(wave,wave+1,15*sizeof(float));
    wave[15]=fminf(1,peak*scale);
    for (int i=0;i<bars;i++) {
        // Level mode displays a rolling history, newest bar first.
        float value=i && !spectrum?wave[15-i]/scale:peak;
        if (spectrum && count && !silent) {
            // Goertzel filters with logarithmically spaced center frequencies.
            double coeff=2*cos(6.2831853*80*pow(100.,double(i)/(bars-1))/rate);
            double a=0,b=0;
            for (unsigned j=0;j<1024;j++) {
                double next=samples[(cursor+j)%1024]+coeff*a-b;
                b=a; a=next;
            }
            value=float(sqrt(fmax(0,a*a+b*b-coeff*a*b))/128);
        }
        levels[i]=fminf(1,fmaxf(value*scale,levels[i]*.68f));
    }
    return true;
}
}
