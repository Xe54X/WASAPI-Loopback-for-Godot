#include <initguid.h>          // ← самый первый, до всего остального
#include "wasapi_loopback.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <cstring>

using namespace godot;

void WASAPILoopback::_bind_methods() {
    ClassDB::bind_method(D_METHOD("start"), &WASAPILoopback::start);
    ClassDB::bind_method(D_METHOD("stop"), &WASAPILoopback::stop);
    ClassDB::bind_method(D_METHOD("get_buffer"), &WASAPILoopback::get_buffer);
    ClassDB::bind_method(D_METHOD("get_sample_rate"), &WASAPILoopback::get_sample_rate);
    ClassDB::bind_method(D_METHOD("get_channels"), &WASAPILoopback::get_channels);
    ClassDB::bind_method(D_METHOD("get_bits_per_sample"), &WASAPILoopback::get_bits_per_sample);
}

WASAPILoopback::WASAPILoopback() {}

WASAPILoopback::~WASAPILoopback() {
    stop();
}

bool WASAPILoopback::init_wasapi() {
    HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr)) {
        UtilityFunctions::printerr("CoInitializeEx failed: ", (int)hr);
        return false;
    }

    hr = CoCreateInstance(
        CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL,
        IID_IMMDeviceEnumerator, (void**)&pEnumerator);
    if (FAILED(hr)) {
        UtilityFunctions::printerr("CoCreateInstance failed: ", (int)hr);
        return false;
    }

    hr = pEnumerator->GetDefaultAudioEndpoint(eRender, eConsole, &pRenderDevice);
    if (FAILED(hr)) {
        UtilityFunctions::printerr("GetDefaultAudioEndpoint failed: ", (int)hr);
        return false;
    }

    hr = pRenderDevice->Activate(IID_IAudioClient, CLSCTX_ALL, NULL, (void**)&pAudioClient);
    if (FAILED(hr)) {
        UtilityFunctions::printerr("Activate failed: ", (int)hr);
        return false;
    }

    hr = pAudioClient->GetMixFormat(&pAudioFormat);
    if (FAILED(hr)) {
        UtilityFunctions::printerr("GetMixFormat failed: ", (int)hr);
        return false;
    }

    sample_rate = pAudioFormat->nSamplesPerSec;
    channels = pAudioFormat->nChannels;
    bits_per_sample = pAudioFormat->wBitsPerSample;

    hr = pAudioClient->Initialize(
        AUDCLNT_SHAREMODE_SHARED,
        AUDCLNT_STREAMFLAGS_LOOPBACK,
        0, 0, pAudioFormat, NULL);
    if (FAILED(hr)) {
        UtilityFunctions::printerr("Initialize (loopback) failed: ", (int)hr);
        return false;
    }

    hr = pAudioClient->GetService(IID_IAudioCaptureClient, (void**)&pCaptureClient);
    if (FAILED(hr)) {
        UtilityFunctions::printerr("GetService failed: ", (int)hr);
        return false;
    }

    return true;
}

void WASAPILoopback::cleanup_wasapi() {
    if (pAudioClient) pAudioClient->Stop();
    if (pCaptureClient) pCaptureClient->Release();
    if (pAudioFormat) CoTaskMemFree(pAudioFormat);
    if (pAudioClient) pAudioClient->Release();
    if (pRenderDevice) pRenderDevice->Release();
    if (pEnumerator) pEnumerator->Release();
    CoUninitialize();
    pCaptureClient = nullptr;
    pAudioClient = nullptr;
    pRenderDevice = nullptr;
    pEnumerator = nullptr;
    pAudioFormat = nullptr;
}

void WASAPILoopback::capture_loop() {
    if (!init_wasapi()) {
        running = false;
        return;
    }

    HRESULT hr = pAudioClient->Start();
    if (FAILED(hr)) {
        UtilityFunctions::printerr("Start failed: ", (int)hr);
        cleanup_wasapi();
        running = false;
        return;
    }

    while (running) {
        Sleep(10);
        UINT32 packetSize = 0;
        pCaptureClient->GetNextPacketSize(&packetSize);
        while (packetSize != 0) {
            BYTE* pData = NULL;
            UINT32 frameCount = 0;
            DWORD flags = 0;
            hr = pCaptureClient->GetBuffer(&pData, &frameCount, &flags, NULL, NULL);
            if (SUCCEEDED(hr)) {
                if (flags & AUDCLNT_BUFFERFLAGS_SILENT) {
                    size_t bytes = frameCount * pAudioFormat->nBlockAlign;
                    std::lock_guard<std::mutex> lock(buffer_mutex);
                    size_t old_size = pcm_buffer.size();
                    pcm_buffer.resize(old_size + bytes, 0);
                } else if (pData) {
                    size_t bytes = frameCount * pAudioFormat->nBlockAlign;
                    std::lock_guard<std::mutex> lock(buffer_mutex);
                    pcm_buffer.insert(pcm_buffer.end(), pData, pData + bytes);
                }
                pCaptureClient->ReleaseBuffer(frameCount);
            }
            pCaptureClient->GetNextPacketSize(&packetSize);
        }
    }

    pAudioClient->Stop();
    cleanup_wasapi();
}

void WASAPILoopback::start() {
    if (running) return;
    running = true;
    capture_thread = std::thread(&WASAPILoopback::capture_loop, this);
}

void WASAPILoopback::stop() {
    if (!running) return;
    running = false;
    if (capture_thread.joinable()) {
        capture_thread.join();
    }
}

PackedByteArray WASAPILoopback::get_buffer() {
    std::lock_guard<std::mutex> lock(buffer_mutex);
    PackedByteArray result;
    if (!pcm_buffer.empty()) {
        result.resize(pcm_buffer.size());
        memcpy(result.ptrw(), pcm_buffer.data(), pcm_buffer.size());
        pcm_buffer.clear();
    }
    return result;
}