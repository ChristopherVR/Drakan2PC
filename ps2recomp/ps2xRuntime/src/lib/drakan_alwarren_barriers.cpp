#include "drakan_alwarren_barriers.h"

#include "drakan_game.h"
#include "drakan_lifecycle.h"
#include "drakan_world_globals.h"
#include "runtime/guest_access.h"

#include <algorithm>

namespace drakan_alwarren_barriers {
namespace {
constexpr uint32_t kEnergyDoor = 0x1004au;
constexpr uint32_t kCounter = 0x10007u;
const uint32_t kSetVisible = drakan_region::guestAddress(0x17e418u);
constexpr uint32_t kFading = 0x400000u;
constexpr uint32_t kFadeStart = 0x38u;
constexpr uint32_t kInactive = 0x40u;
constexpr uint32_t kDoorHandle = 0x4cu;
constexpr uint32_t kCrystalCount = 6;

// Alwarren counter 679 receives Off from each crystal lock. The other two gates have no switch links.
constexpr world::Vec3 kCrystalCounter{242230.65625f, 49498, 493003.34375f};
struct Gate {
    world::Vec3 position;
    bool controlledByCrystals;
};
constexpr Gate kGates[] = {
    {{265216, 50000, 422912}, true},
    {{234496, 49000, 457728}, false},
    {{254976, 48000, 490496}, true},
    {{287744, 48000, 484352}, false},
};

uint32_t instanceOf(const uint8_t* ram, uint32_t handle) {
    const uint32_t inner = guest::readHeap32(ram, handle + world::handle::kInner);
    return guest::readHeap32(ram, inner + world::handle::kInnerData);
}

void restoreGates(const drakan_lifecycle::Event& event) {
    if (!event.ok || event.level != "OotF 07 - Alwarren" || drakan_game::current() != drakan_game::Game::Ootf)
        return;

    auto* ram = event.rdram;
    const guest::RamView<world::IGuestMemory> memory(ram);
    world::ReaderState reader;
    world::Snapshot snapshot;
    if (world::readSnapshot(memory, drakan_region::worldGlobals(), reader, snapshot) != world::ReadStatus::Ok)
        return;
    const auto counter = std::ranges::find_if(snapshot.entities, [](const world::EntitySnapshot& actor) {
        return actor.classId == kCounter && world::distance(actor.position, kCrystalCounter) < 1.0f;
    });
    const uint32_t locks =
        counter == snapshot.entities.end() ? 0 : guest::readHeap32(ram, instanceOf(ram, counter->handle));
    const bool crystalsPending = locks > 0 && locks <= kCrystalCount;

    for (const auto& actor : snapshot.entities) {
        if (actor.classId != kEnergyDoor || !drakan_lifecycle::actorAlive(event, actor.handle))
            continue;
        const bool shouldBeActive = std::ranges::any_of(kGates, [&](const Gate& gate) {
            return world::distance(actor.position, gate.position) < 1.0f &&
                   (!gate.controlledByCrystals || crystalsPending);
        });
        if (!shouldBeActive)
            continue;
        const uint32_t door = instanceOf(ram, actor.handle);
        if (guest::readHeap32(ram, door + kDoorHandle) != actor.handle)
            continue;
        const uint32_t flagsAt = actor.handle + world::handle::kRefTag;
        const uint32_t flags = guest::readHeap32(ram, flagsAt);
        if (!(flags & kFading) && guest::readHeap32(ram, door + kFadeStart) == 0)
            continue;
        // The Energy Door's On handler clears both fade fields and restores visibility.
        guest::writeHeap32(ram, flagsAt, flags & ~kFading);
        guest::writeHeap32(ram, door + kFadeStart, 0);
        guest::writeHeap32(ram, door + kInactive, 0);
        drakan_lifecycle::callGuest(event, kSetVisible, actor.handle, 1);
    }
}
} // namespace

void install() {
    using drakan_lifecycle::Kind;
    drakan_lifecycle::subscribe(Kind::AfterLevelLoad, restoreGates);
    drakan_lifecycle::subscribe(Kind::AfterSaveRestore, restoreGates);
}
} // namespace drakan_alwarren_barriers
