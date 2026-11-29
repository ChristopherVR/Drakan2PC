#include "input/DragonLock.h"

#include <algorithm>
#include <cmath>

namespace drakan_input {

const char* dragonLockReleaseName(DragonLockRelease r) {
    switch (r) {
        case DragonLockRelease::OutOfSight:
            return "out of sight";
        case DragonLockRelease::Range:
            return "range";
        case DragonLockRelease::Mount:
            return "mount";
        case DragonLockRelease::None:
            break;
    }
    return "";
}

DragonLockRelease DragonLockWatch::step(const DragonLockSample& s) {
    const float dt = std::isfinite(s.dt) ? std::clamp(s.dt, 0.0f, 0.25f) : 0.0f;
    if (!seen_ || s.dragonControlled != wasDragon_)
        mountWindow_ = kMountWindowSeconds; // mounted, dismounted, or the first sample (a load)
    else if (s.play)
        mountWindow_ = std::max(0.0f, mountWindow_ - dt); // it counts play time: a loading screen does not use it up
    seen_ = true;
    wasDragon_ = s.dragonControlled;
    wait_ = std::max(0.0f, wait_ - dt);
    if (!s.locked) {
        hidden_ = far_ = 0.0f;
        wait_ = 0.0f;
        return DragonLockRelease::None;
    }
    if (wait_ > 0.0f)
        return DragonLockRelease::None;
    DragonLockRelease r = DragonLockRelease::None;
    if (mountWindow_ > 0.0f) {
        r = DragonLockRelease::Mount;
    } else if (s.dragonControlled && s.play) {
        if (s.visible == 0)
            hidden_ += dt;
        else if (s.visible == 1)
            hidden_ = 0.0f;
        if (s.range > 0.0f && s.distance > s.range)
            far_ += dt;
        else if (s.distance >= 0.0f)
            far_ = 0.0f;
        if (hidden_ >= kGraceSeconds)
            r = DragonLockRelease::OutOfSight;
        else if (far_ >= kGraceSeconds)
            r = DragonLockRelease::Range;
    }
    if (r != DragonLockRelease::None) {
        hidden_ = far_ = 0.0f;
        wait_ = kRetrySeconds;
    }
    return r;
}

} // namespace drakan_input
