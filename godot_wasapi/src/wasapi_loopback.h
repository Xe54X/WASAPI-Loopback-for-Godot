#pragma once
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <thread>
#include <mutex>
#include <atomic>
#include <vector>

namespace godot {

class WASAPILoopback : public RefCounted {
    GDCLASS(WASAPILoopback, RefCounted)

private:
    std::thread capture_thread;
    std::atomic<bool> running{false};
    std::mutex buffer_mutex;
    std::vector<uint8_t> pcm_buffer;

    // WASAPI объекты
    IMMDeviceEnumerator* pEnumerator = nullptr;
    IMMDevice* pRenderDevice = nullptr;
    IAudioClient* pAudioClient = nullptr;
    IAudioCaptureClient* pCaptureClient = nullptr;
    WAVEFORMATEX* pAudioFormat = nullptr;

    // Параметры формата
    uint32_t sample_rate = 48000;
    uint16_t channels = 2;
    uint16_t bits_per_sample = 32;

    void capture_loop();
    bool init_wasapi();
    void cleanup_wasapi();

protected:
    static void _bind_methods();

public:
    WASAPILoopback();
    ~WASAPILoopback();

    void start();
    void stop();
    PackedByteArray get_buffer();
    int get_sample_rate() const { return sample_rate; }
    int get_channels() const { return channels; }
    int get_bits_per_sample() const { return bits_per_sample; }
};

}