#include "../src/lib/drakan_dragon_flight_policy.h"
#include <cassert>
#include <iostream>

using drakan_dragon_flight::callTimeExtension;
using drakan_dragon_flight::dropLookAheadHit;
using drakan_dragon_flight::insideBox;
using drakan_dragon_flight::onAlwarrenLowerCavernFloor;
using drakan_dragon_flight::onAlwarrenWaterfallLedge;

int main() {
    // The PC "Bounding Box" slab of the Islands arrival tunnel as the engine holds it (object + 0xb8): turned a quarter
    // about y, 14,336 x 3,072 x 8,192 units.
    const float corner[3] = {337920.0f, 19488.0f, 818048.0f};
    const float axes[9] = {0.0f, 0.0f, 8192.0f, 0.0f, 3072.0f, 0.0f, -14336.0f, 0.0f, 0.0f};
    const float arrival[3] = {332800.0f, 21017.0f, 819018.0f}; // Arokh after the Grotto exit
    const float above[3] = {332800.0f, 26624.0f, 819018.0f};   // over the slab
    const float beside[3] = {320000.0f, 21017.0f, 819018.0f};  // west of it
    assert(insideBox(corner, axes, arrival));
    assert(!insideBox(corner, axes, above));
    assert(!insideBox(corner, axes, beside));
    // A box with a zero edge holds nothing.
    const float flat[9] = {0.0f, 0.0f, 8192.0f, 0.0f, 0.0f, 0.0f, -14336.0f, 0.0f, 0.0f};
    assert(!insideBox(corner, flat, arrival));

    // Only an object hit that starts inside the object's box is dropped: a miss stays a miss, terrain hits and objects
    // ahead of him still slow him down.
    assert(dropLookAheadHit(true, true, corner, axes, arrival));
    assert(!dropLookAheadHit(true, true, corner, axes, above));
    assert(!dropLookAheadHit(true, false, corner, axes, arrival));
    assert(!dropLookAheadHit(false, true, corner, axes, arrival));
    assert(callTimeExtension(8.0f, 0.0f, 70000.0f) == 32.0f);
    assert(callTimeExtension(8.0f, 0.0f, 300000.0f) == 60.0f);
    assert(callTimeExtension(8.0f, 0.0f, 20480.0f) == 0.0f);
    assert(callTimeExtension(10.0f, 0.0f, 70000.0f) == 0.0f);
    assert(callTimeExtension(0.0f, 0.0f, 70000.0f) == 0.0f);
    assert(onAlwarrenWaterfallLedge(541179.0f, 99191.0f, 477461.0f));   // earlier quicksave
    assert(onAlwarrenWaterfallLedge(542876.0f, 99741.0f, 478934.0f));   // current quicksave
    assert(!onAlwarrenWaterfallLedge(537600.0f, 100024.0f, 449536.0f)); // tunnel detector
    assert(!onAlwarrenWaterfallLedge(541000.0f, 99741.0f, 471500.0f));  // low tunnel before the bend
    assert(!onAlwarrenWaterfallLedge(531000.0f, 85000.0f, 477000.0f));  // below the ledge
    assert(onAlwarrenLowerCavernFloor(1169u));                          // Lightning Crystal chamber
    assert(onAlwarrenLowerCavernFloor(1091u));                          // lower waterway floor under the saved ledge
    assert(onAlwarrenLowerCavernFloor(200u));                           // lower waterway continues under the ramp
    assert(!onAlwarrenLowerCavernFloor(1168u));                         // city passage at the No-Fly Zone detector
    assert(!onAlwarrenLowerCavernFloor(230u));                          // tunnel before it opens into the waterway
    std::cout << "dragon flight policy: ok\n";
    return 0;
}
