#include "spu2/AudioOutput.h"

#include <aaudio/AAudio.h>
#include <array>
#include <chrono>

namespace spu2 {

std::vector<OutputDevice> AudioOutput::enumerateDevices() {
    return {{"default", "Android audio", true}};
}

void AudioOutput::threadMain() {
    using namespace std::chrono_literals;
    constexpr int kFrames = 480;
    constexpr int kSampleRate = 48000;
    AAudioStream* stream = nullptr;
    if (opt_.useDevice) {
        AAudioStreamBuilder* builder = nullptr;
        auto result = AAudio_createStreamBuilder(&builder);
        if (result == AAUDIO_OK) {
            AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_OUTPUT);
            AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_FLOAT);
            AAudioStreamBuilder_setSampleRate(builder, kSampleRate);
            AAudioStreamBuilder_setChannelCount(builder, 2);
            result = AAudioStreamBuilder_openStream(builder, &stream);
            AAudioStreamBuilder_delete(builder);
        }
        if (result == AAUDIO_OK)
            result = AAudioStream_requestStart(stream);
        if (result != AAUDIO_OK) {
            err_ = AAudio_convertResultToText(result);
            if (stream)
                AAudioStream_close(stream);
            stream = nullptr;
        }
    }
    rate_ = kSampleRate;
    while (nameLock_.test_and_set(std::memory_order_acquire)) {
    }
    name_ = stream ? "Android audio" : "Silent audio";
    nameLock_.clear(std::memory_order_release);
    {
        std::lock_guard lock(devM_);
        curId_ = "default";
    }
    running_ = stream != nullptr;
    ready_ = true;
    std::array<float, kFrames * 2> samples{};
    auto next = std::chrono::steady_clock::now();
    while (!stop_) {
        renderBlock(samples.data(), kFrames);
        if (stream && AAudioStream_write(stream, samples.data(), kFrames, 10000000) < 0) {
            AAudioStream_close(stream);
            stream = nullptr;
            running_ = false;
        }
        next += 10ms;
        const auto now = std::chrono::steady_clock::now();
        if (next < now)
            next = now;
        std::this_thread::sleep_until(next);
    }
    if (stream)
        AAudioStream_close(stream);
    running_ = false;
}

} // namespace spu2
