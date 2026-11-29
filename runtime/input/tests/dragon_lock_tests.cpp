// When the mounted dragon's target lock is released (input/DragonLock.h): sight with a grace period, range, mount and
// dismount. Pure logic, no guest.
#include "input/DragonLock.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace drakan_input;

static unsigned checks;
static void check(bool b, const char* name) {
    ++checks;
    if (!b) {
        std::fprintf(stderr, "FAIL %s\n", name);
        std::exit(1);
    }
}

static DragonLockSample flying(bool locked, int visible, float dt = 0.1f) {
    DragonLockSample s;
    s.dragonControlled = true;
    s.locked = locked;
    s.play = true;
    s.dt = dt;
    s.distance = 5000.0f;
    s.range = 92160.0f;
    s.visible = visible;
    return s;
}

// Runs `n` samples of `s`; returns the first release (None if none).
static DragonLockRelease run(DragonLockWatch& w, const DragonLockSample& s, int n) {
    for (int i = 0; i < n; ++i)
        if (const auto r = w.step(s); r != DragonLockRelease::None)
            return r;
    return DragonLockRelease::None;
}

// A watch past its first-sample (load) window, flying unlocked.
static DragonLockWatch settled() {
    DragonLockWatch w;
    run(w, flying(false, 1), 10);
    return w;
}

int main() {
    {
        DragonLockWatch w = settled();
        check(run(w, flying(true, 1), 100) == DragonLockRelease::None, "locked and in view: kept (native)");
        check(run(w, flying(true, -1), 100) == DragonLockRelease::None, "an unknown ray result never releases");
    }
    {
        DragonLockWatch w = settled();
        check(run(w, flying(true, 0), 9) == DragonLockRelease::None, "hidden 0.9 s: still locked (grace)");
        check(w.step(flying(true, 0)) == DragonLockRelease::OutOfSight, "hidden 1.0 s: released, out of sight");
        check(run(w, flying(true, 0), 9) == DragonLockRelease::None, "no second request while the first is on its way");
        check(w.step(flying(false, 0)) == DragonLockRelease::None, "the lock cleared");
    }
    {
        DragonLockWatch w = settled();
        run(w, flying(true, 0), 8);
        w.step(flying(true, 1)); // a pillar passed: in view again
        check(run(w, flying(true, 0), 9) == DragonLockRelease::None, "a short gap in the view restarts the grace");
        w.step(flying(true, -1)); // unknown keeps the count
        check(w.step(flying(true, 0)) == DragonLockRelease::OutOfSight, "unknown samples do not reset the grace");
    }
    {
        DragonLockWatch w = settled();
        DragonLockSample s = flying(true, 1);
        s.distance = 100000.0f;
        check(run(w, s, 9) == DragonLockRelease::None && w.step(s) == DragonLockRelease::Range,
              "beyond the native range for 1 s: released, range");
        s.range = 0.0f;
        DragonLockWatch u = settled();
        check(run(u, s, 50) == DragonLockRelease::None, "an unknown range never releases");
    }
    {
        DragonLockWatch w = settled();
        DragonLockSample s = flying(true, 0);
        s.play = false; // menu or scene
        check(run(w, s, 50) == DragonLockRelease::None, "no sight release outside free play");
    }
    {
        DragonLockWatch w;
        check(w.step(flying(true, 1)) == DragonLockRelease::Mount, "first sample (a load) with a lock: released");
        DragonLockWatch v = settled();
        DragonLockSample foot = flying(false, -1);
        foot.dragonControlled = false;
        run(v, foot, 10);
        check(v.step(flying(true, 1)) == DragonLockRelease::Mount, "mounting a locked dragon: released");
        DragonLockWatch d = settled();
        DragonLockSample off = flying(true, -1);
        off.dragonControlled = false; // Rynn controlled, the dragon she left still locked
        check(d.step(off) == DragonLockRelease::Mount, "dismounting a locked dragon: released");
        DragonLockWatch late = settled();
        run(late, foot, 1);
        run(late, flying(false, 1), 6); // mounted, 0.6 s unlocked
        check(late.step(flying(true, 1)) == DragonLockRelease::None, "a lock made after the mount window stays");
        DragonLockWatch load;
        DragonLockSample loading = flying(false, -1);
        loading.play = false; // loading screen: the window does not run out
        run(load, loading, 30);
        check(load.step(flying(true, 1)) == DragonLockRelease::Mount, "a lock restored after a long load: released");
    }
    check(std::strcmp(dragonLockReleaseName(DragonLockRelease::OutOfSight), "out of sight") == 0 &&
              std::strcmp(dragonLockReleaseName(DragonLockRelease::Mount), "mount") == 0,
          "release names for the log");
    std::printf("dragon_lock_test: %u checks passed\n", checks);
    return 0;
}
