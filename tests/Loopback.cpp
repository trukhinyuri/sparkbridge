// SPDX-License-Identifier: MS-PL
// Non-persistent WASAPI test. Requires a unique active render endpoint on our adapter.
// The default output, hardware microphone and volume controls are never opened for modification.
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <endpointvolume.h>
#include <audiopolicy.h>
#include <functiondiscoverykeys_devpkey.h>
#include <cfgmgr32.h>
#include <wrl/client.h>
#include <cmath>
#include <cstring>
#include <vector>
#include "VoicePipeTests.h"
using VoiceSimulation::VoiceFifo;

static bool fifoTest() {
    VoiceFifo q{};
    constexpr unsigned N = VoiceFifo::capacity;
    std::vector<unsigned char> src(N + 80), dst(N + 80);
    for (unsigned i = 0; i < src.size(); ++i) src[i] = static_cast<unsigned char>(1 + i % 251);
    q.push(src.data(), N - 8);
    q.pop(dst.data(), N - 16);
    if (memcmp(src.data(), dst.data(), N - 16)) return false;
    q.push(src.data() + N - 8, 80);
    q.pop(dst.data(), 96);
    if (memcmp(src.data() + N - 16, dst.data(), 88) || dst[88] || dst[95]) return false;
    q.push(src.data(), N);
    q.push(src.data()+N, 80);
    q.pop(dst.data(), N);
    if (memcmp(src.data()+80, dst.data(), N)) return false;
    q.push(src.data(), N + 80);
    q.pop(dst.data(), N);
    if (memcmp(src.data()+80, dst.data(), N)) return false;
    q.push(src.data(), N);
    q.reset();
    for (auto x : q.data) if (x) return false;
    return !q.used && !q.head;
}
#include <cstdio>
#include <string>

#include <memory>
#include <stdexcept>

using Microsoft::WRL::ComPtr;
constexpr double tau = 6.283185307179586;
constexpr double testHz = 997.0;
constexpr double rate = 48000.0;

static void check(HRESULT hr) {
    if (FAILED(hr)) throw hr;
}

static std::wstring property(IMMDevice* device, const PROPERTYKEY& key) {
    ComPtr<IPropertyStore> store;
    check(device->OpenPropertyStore(STGM_READ, &store));
    PROPVARIANT v{};
    check(store->GetValue(key, &v));
    std::wstring result = v.vt == VT_LPWSTR ? v.pwszVal : L"";
    PropVariantClear(&v);
    return result;
}

static bool isBridge(IMMDevice* endpoint, bool micSink) {
    if (property(endpoint, PKEY_Device_FriendlyName).find(micSink ? L"Steam Streaming Microphone" : L"Steam Streaming Speakers") == std::wstring::npos)
        return false;
    // MMDevice topology stores may omit the service. Read it from the parent devnode.
    LPWSTR id = nullptr;
    check(endpoint->GetId(&id));
    std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> owner(id, CoTaskMemFree);
    std::wstring instance = std::wstring(L"SWD\\MMDEVAPI\\") + id;
    DEVINST node{}, parent{};
    if (instance.empty() || CM_Locate_DevNodeW(&node, instance.data(), CM_LOCATE_DEVNODE_NORMAL) != CR_SUCCESS ||
        CM_Get_Parent(&parent, node, 0) != CR_SUCCESS)
        throw std::runtime_error("Cannot resolve endpoint parent");
    wchar_t service[256]{};
    ULONG type{}, size = sizeof(service);
    if (CM_Get_DevNode_Registry_PropertyW(parent, CM_DRP_SERVICE, &type, service, &size, 0) != CR_SUCCESS ||
        type != REG_SZ || size > sizeof(service) || size < sizeof(wchar_t) || service[size/sizeof(wchar_t)-1])
        throw std::runtime_error("Cannot identify parent service");
    return _wcsicmp(service, micSink ? L"SparkBridgeMic" : L"SparkBridge") == 0;
}

// Single-frequency projection. The phase of a loopback packet is unknown.
struct Detector {
    double re = 0, im = 0;
    unsigned frames = 0;
    void add(float value) {
        const double phase = tau * testHz * frames++ / rate;
        re += value * cos(phase);
        im += value * sin(phase);
    }
    bool detected() const {
        return frames >= 12000 && 2 * hypot(re, im) / frames > 0.001;
    }
};

static int test(bool micSink, bool voice, bool levelOnly) {
    ComPtr<IMMDeviceEnumerator> enumerator;
    check(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&enumerator)));
    ComPtr<IMMDeviceCollection> active;
    check(enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &active));
    UINT count = 0;
    check(active->GetCount(&count));
    ComPtr<IMMDevice> endpoint;
    for (UINT i = 0; i < count; ++i) {
        ComPtr<IMMDevice> candidate;
        check(active->Item(i, &candidate));
        if (!isBridge(candidate.Get(), micSink)) continue;
        if (endpoint) throw std::runtime_error("Multiple SparkBridge endpoints");
        endpoint = candidate;
    }
    if (!endpoint) {
        puts("BLOCKED: no active SparkBridge render endpoint. No audio played.");
        return 2;
    }
    ComPtr<IAudioEndpointVolume> volume;
    check(endpoint->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr,
                             reinterpret_cast<void**>(volume.GetAddressOf())));
    BOOL muted = FALSE;
    float level = 0;
    check(volume->GetMute(&muted));
    check(volume->GetMasterVolumeLevelScalar(&level));
    printf("Endpoint muted=%d level=%.3f\n", muted, level);
    ComPtr<IAudioSessionManager2> manager;
    check(endpoint->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr,
                             reinterpret_cast<void**>(manager.GetAddressOf())));
    ComPtr<IAudioSessionEnumerator> sessions;
    check(manager->GetSessionEnumerator(&sessions));
    int total = 0;
    check(sessions->GetCount(&total));
    for (int i = 0; i < total; ++i) {
        ComPtr<IAudioSessionControl> session;
        ComPtr<IAudioSessionControl2> info;
        DWORD pid = 0;
        AudioSessionState state{};
        if (SUCCEEDED(sessions->GetSession(i, &session)) && SUCCEEDED(session.As(&info)) &&
            SUCCEEDED(info->GetProcessId(&pid)) && SUCCEEDED(info->GetState(&state)))
            printf("PID %lu session state %d\n", pid, int(state));
    }
    ComPtr<IAudioClient> output, input;
    ComPtr<IMMDevice> source = endpoint;
    if (voice) {
        source.Reset();
        ComPtr<IMMDeviceCollection> inputs;
        check(enumerator->EnumAudioEndpoints(eCapture, DEVICE_STATE_ACTIVE, &inputs));
        check(inputs->GetCount(&count));
        for (UINT i = 0; i < count; ++i) {
            ComPtr<IMMDevice> candidate;
            check(inputs->Item(i, &candidate));
            if (!isBridge(candidate.Get(), true)) continue;
            if (source) throw std::runtime_error("Multiple voice inputs");
            source = candidate;
        }
        if (!source) throw std::runtime_error("Missing SparkBridgeMic input");
    }
    for (auto* client : {std::addressof(output), std::addressof(input)}) {
        check((client == std::addressof(output) ? endpoint : source)->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
                                 reinterpret_cast<void**>(client->GetAddressOf())));
    }
    WAVEFORMATEX* raw = nullptr;
    check(output->GetMixFormat(&raw));
    std::unique_ptr<WAVEFORMATEX, decltype(&CoTaskMemFree)> format(raw, CoTaskMemFree);
    printf("Shared format: %lu Hz, %u channels, %u bits\n", raw->nSamplesPerSec,
           unsigned(raw->nChannels), unsigned(raw->wBitsPerSample));
    ComPtr<IMMDevice> current;
    if (SUCCEEDED(enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &current)))
        printf("Default media output matches target: %s\n", isBridge(current.Get(), micSink) ? "yes" : "no");
    const bool floating = raw->wFormatTag == WAVE_FORMAT_IEEE_FLOAT ||
        (raw->wFormatTag == WAVE_FORMAT_EXTENSIBLE && raw->cbSize >= 22 &&
         reinterpret_cast<WAVEFORMATEXTENSIBLE*>(raw)->SubFormat == KSDATAFORMAT_SUBTYPE_IEEE_FLOAT);
    if (!floating || raw->nSamplesPerSec != 48000 || (raw->nChannels != 2 && !(micSink && raw->nChannels == 1)) ||
        raw->nBlockAlign != raw->nChannels * sizeof(float) || raw->wBitsPerSample != 32)
        throw std::runtime_error("Unexpected shared mix format");
    if (!levelOnly) check(output->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 1000000, 0, raw, nullptr));
    check(input->Initialize(AUDCLNT_SHAREMODE_SHARED, voice ? 0 : AUDCLNT_STREAMFLAGS_LOOPBACK,
                            1000000, 0, raw, nullptr));
    ComPtr<IAudioRenderClient> render;
    ComPtr<IAudioCaptureClient> capture;
    if (!levelOnly) check(output->GetService(IID_PPV_ARGS(&render)));
    check(input->GetService(IID_PPV_ARGS(&capture)));
    UINT32 size = 0, position = 0;
    if (!levelOnly) check(output->GetBufferSize(&size));
    Detector d;
    check(input->Start());
    const auto deadline = GetTickCount64() + (levelOnly ? 10000 : 1400);
    float peak = 0;
    unsigned ticks = 0, audible = 0;
    while (GetTickCount64() < deadline) {
        UINT32 pending = 0;
        if (!levelOnly) check(output->GetCurrentPadding(&pending));
        if (pending < size) {
            BYTE* bytes = nullptr;
            check(render->GetBuffer(size - pending, &bytes));
            auto samples = reinterpret_cast<float*>(bytes);
            for (UINT32 i = 0; i < size - pending; ++i)
                for (unsigned c = 0; c < raw->nChannels; ++c) samples[raw->nChannels*i+c] = float(0.02 * sin(tau * testHz * (position+i) / rate));
            check(render->ReleaseBuffer(size - pending, 0));
            if (!position) check(output->Start());
            position += size - pending;
        }
        UINT32 n = 0;
        check(capture->GetNextPacketSize(&n));
        while (n) {
            BYTE* bytes = nullptr;
            DWORD flags = 0;
            check(capture->GetBuffer(&bytes, &n, &flags, nullptr, nullptr));
            if (flags & AUDCLNT_BUFFERFLAGS_DATA_DISCONTINUITY) d = {};
            for (UINT32 i = 0; i < n; ++i) {
                const float x = flags & AUDCLNT_BUFFERFLAGS_SILENT ? 0.f : reinterpret_cast<float*>(bytes)[raw->nChannels*i];
                if (!levelOnly) d.add(x);
                else {
                    if (fabsf(x) > peak) peak = fabsf(x);
                    if (++ticks == 24000) {
                        printf("Half-second peak %.5f\n", peak);
                        fflush(stdout);
                        if (peak > 0.003f) ++audible;
                        ticks = 0;
                        peak = 0;
                    }
                }
            }
            check(capture->ReleaseBuffer(n));
            check(capture->GetNextPacketSize(&n));
        }
        Sleep(5);
    }
    if (!levelOnly) check(output->Stop());
    check(input->Stop());
    if (levelOnly) return audible >= 2 ? 0 : 1;
    printf("Loopback frames: %u. 997 Hz: %s\n", d.frames, d.detected() ? "PASS" : "FAIL");
    return d.detected() ? 0 : 1;
}

int main(int argc, char** argv) {
    if (argc == 2 && !strcmp(argv[1], "--self-test")) {
        if (!fifoTest() || !VoiceSimulation::exercise()) return 1;
        puts("Voice FIFO and DMA tests PASS");
        Detector signal, silence, unrelated;
        for (int i = 0; i < 48000; ++i) {
            signal.add(float(0.02 * sin(tau * testHz * i / rate + 0.7)));
            silence.add(0);
            unrelated.add(float(0.02 * sin(tau * 400 * i / rate)));
        }
        if (!signal.detected() || silence.detected() || unrelated.detected()) return 1;
        puts("Detector self-test PASS");
        return 0;
    }
    const bool levelOnly = argc == 2 && !strcmp(argv[1], "--voice-level");
    const bool voice = levelOnly || (argc == 2 && !strcmp(argv[1], "--voice-check"));
    const bool micSink = voice || (argc == 2 && !strcmp(argv[1], "--mic-sink"));
    if (argc != 1 && !micSink) {
        puts("Usage: Loopback.exe [--self-test | --mic-sink | --voice-check | --voice-level]");
        return 3;
    }
    puts(micSink ? "Target: microphone render sink" : "Target: game speakers");
    const HRESULT init = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(init)) return 1;
    int result = 1;
    try { result = test(micSink, voice, levelOnly); }
    catch (HRESULT hr) { printf("WASAPI failure 0x%08lX\n", static_cast<unsigned long>(hr)); }
    catch (const std::exception& e) { puts(e.what()); }
    CoUninitialize();
    return result;
}
