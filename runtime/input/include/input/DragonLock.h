// When the mounted dragon's native target lock is released (owner's choice, 2026-11-29). The native lock (Toggle
// Targeting 0x400b -> 0x45ef50, acquired by the dragon's target search 0x45f568) keeps its target while it stays within
// the class's lock range and screen box, but never tests the line of sight again, so a creature that went behind rock
// kept the view and Arokh's heading. This class decides when the integration releases it through the game's own
// 0x45ef50(data, 0, 0):
//  * out of sight: the target has been hidden from the camera (its terrain layer is not on the view layer's visible
//    list, or the engine's ray 0x372b70 is blocked) for kGraceSeconds without a break, so a pillar passing between
//    them does not drop it;
//  * range: it has been farther than the native lock range (class property 0xa2 x 2048) for the same time;
//  * mount: a lock on the dragon within kMountWindowSeconds of play after Rynn mounts or dismounts him, or after
//    the first sample (the integration resets the watch after a load), so he always starts unlocked.
// Pure logic: the integration reads the RAM, runs the ray and makes the call (docs/reference/input.md).
#pragma once

#include <cstdint>

namespace drakan_input {

enum class DragonLockRelease { None, OutOfSight, Range, Mount };

const char* dragonLockReleaseName(DragonLockRelease r); // "out of sight", "range", "mount" ("" for None)

struct DragonLockSample {
    bool dragonControlled = false; // the controlled actor is the dragon this sample
    bool locked = false;           // the watched dragon's +0x90 bit 0x4000
    bool play = false;             // free play: no menu, no scripted scene; sight and range only count then
    float dt = 0.0f;               // seconds since the previous sample
    float distance = -1.0f;        // dragon to target, < 0 unknown
    float range = 0.0f;            // native lock range, <= 0 unknown
    int visible = -1;              // 1 visible, 0 hidden, -1 unknown (the ray did not run)
};

class DragonLockWatch {
public:
    static constexpr float kGraceSeconds = 1.0f;
    static constexpr float kMountWindowSeconds = 0.5f;
    static constexpr float kRetrySeconds = 1.0f; // after a release request, before another one

    DragonLockRelease step(const DragonLockSample& s);
    void reset() { *this = DragonLockWatch{}; }
    float hiddenSeconds() const { return hidden_; }

private:
    bool seen_ = false;
    bool wasDragon_ = false;
    float mountWindow_ = 0.0f;
    float hidden_ = 0.0f;
    float far_ = 0.0f;
    float wait_ = 0.0f;
};

} // namespace drakan_input
