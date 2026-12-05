// Host-only parts of drakan_clip_subtitles (no guest or runtime dependency; unit tested).
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include <settings/Subtitles.h>

namespace drakan_clip_subtitles::detail {

// Gain updates run every tick, and a voice can outlast many other sounds. Remember its play handle until the
// sound instance is reused so the same dialogue cannot start its pages over.
class StartedHandles {
public:
    bool start(uint32_t instance, uint32_t handle) {
        auto [entry, inserted] = handles_.try_emplace(instance, handle);
        if (inserted)
            return true;
        if (entry->second == handle)
            return false;
        entry->second = handle;
        return true;
    }
    // A level load or a save restore: the sound system starts over and may hand out the same handles again.
    void clear() { handles_.clear(); }

private:
    std::unordered_map<uint32_t, uint32_t> handles_;
};

// Whether the pages of a clip still have a voice to follow. The pages run on the audio clock from the clip's start;
// when the instance stops early (a skipped scene stops its sounds, a load drops them) the pages must go with it. One
// look that finds the instance gone may be a torn read of guest memory, so the pages end only after it has been gone
// for `kGoneMs` (host time) in looks at least that far apart.
class ClipWatch {
public:
    static constexpr double kGoneMs = 120.0;
    // `playing`: the instance still has this play's handle and a voice. Returns true once the pages should end.
    bool gone(bool playing, double nowMs) {
        if (playing) {
            goneSince_ = -1.0;
            return false;
        }
        if (goneSince_ < 0.0) {
            goneSince_ = nowMs;
            return false;
        }
        return nowMs - goneSince_ >= kGoneMs;
    }
    void reset() { goneSince_ = -1.0; }

private:
    double goneSince_ = -1.0;
};

// cp1252 / Latin-1 descriptor text -> UTF-8 for the overlay font (0x80..0x9f are not used by subtitle text).
inline std::string latin1ToUtf8(const std::string& in) {
    std::string out;
    out.reserve(in.size() + 8);
    for (const unsigned char c : in) {
        if (c < 0x80)
            out += static_cast<char>(c);
        else {
            out += static_cast<char>(0xc0 | (c >> 6));
            out += static_cast<char>(0x80 | (c & 0x3f));
        }
    }
    return out;
}

// Pages of a descriptor text; `clipSeconds` (the descriptor's clip length) ends a last page that has no end mark.
inline std::vector<dsettings::SubCue> clipCues(const std::string& descriptorText, float clipSeconds) {
    const int endMs = std::isfinite(clipSeconds) && clipSeconds > 0.0f && clipSeconds < 3600.0f
                          ? static_cast<int>(clipSeconds * 1000.0f)
                          : 0;
    return dsettings::parseClipCues(latin1ToUtf8(descriptorText), endMs);
}

} // namespace drakan_clip_subtitles::detail
