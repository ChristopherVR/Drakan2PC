#include "drakan_rift_crystal.h"

#include "drakan_game.h"
#include "drakan_guest_call.h"
#include "drakan_lifecycle.h"
#include "drakan_region.h"
#include "drakan_world_globals.h"
#include "runtime/guest_access.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace drakan_rift_crystal {
namespace {

constexpr char kLevel[] = "OotF 08 - Rift Crystal";
const uint32_t kRelayReceive = drakan_region::guestAddress(0x396c80),
               kBroadcast = drakan_region::guestAddress(0x170310), kOnPayload = drakan_region::guestAddress(0x4fbc48);
const uint32_t kUsePoint = drakan_region::guestAddress(0x31a048);
const uint32_t kSetVisible = drakan_region::guestAddress(0x17e418), kActorEvent = drakan_region::guestAddress(0x17a540);
constexpr uint32_t kMessageManager = 0x33c, kLinkCount = 0x98, kVisible = 1, kPlacedItem = 4;
constexpr uint16_t kOn = 0x1001, kOff = 0x1002, kTestCombination = 0x1101;
constexpr uint32_t kSaveMark = 0x52430000, kReleased = 8;

PS2Runtime::RecompiledFunction originalReceive = nullptr;
PS2Runtime::RecompiledFunction originalUsePoint = nullptr;

struct Placement {
    uint32_t type;
    float x, y, z;
};

// Original level IDs 337, 296, 2252, 415 and 2253. Save loads reorder the registry.
constexpr Placement kLock{0x100e0, 203435, 0, 155479}, kStateCounter{0x10007, 206059, 208278, 131435};
constexpr Placement kDecoy{0x10011, 207870, 209150, 128025}, kCrystal{0x10021, 207870, 209150, 128025};
constexpr Placement kReleaseToggler{0x10079, 210240, 208278, 128128};
constexpr Placement kInitialHider{0x10079, 210292, 208278, 126951};
constexpr Placement kLeftSwitch{0x1000d, 214276, 211428, 121596}, kRightSwitch{0x1000d, 214272, 211428, 134394};

struct Combination {
    uint32_t digit = 0;
    bool released = false;

    void turnLeft() { digit = (digit + 2) % 6; }
    void turnRight() { digit ^= 1; }
    uint32_t word() const { return kSaveMark | digit | (released ? kReleased : 0); }
};

bool hasCombination(uint32_t word) {
    return (word & ~15u) == kSaveMark && (word & 7u) < 6;
}

uint32_t instance(uint8_t* ram, uint32_t actor) {
    return guest::readHeap32(ram, guest::readHeap32(ram, actor + world::handle::kInner) + world::handle::kInnerData);
}

bool near(uint8_t* ram, uint32_t actor, const Placement& place) {
    if (!guest::isHeapPtr(actor, world::handle::kInner + 4))
        return false;
    const uint32_t pos = actor + world::handle::kPos;
    return std::abs(guest::readF(ram, pos) - place.x) < 1.f && std::abs(guest::readF(ram, pos + 4) - place.y) < 1.f &&
           std::abs(guest::readF(ram, pos + 8) - place.z) < 1.f;
}

uint32_t find(uint8_t* ram, uint32_t engine, const Placement& place) {
    const guest::RamView<world::IGuestMemory> memory(ram);
    const auto globals = drakan_region::worldGlobals();
    const uint32_t table = memory.read32(engine + world::ctx::kRegistryTable);
    const uint32_t capacity = memory.read32(engine + world::ctx::kRegistryCapacity);
    const uint32_t last = memory.read32(engine + world::ctx::kRegistryHighWater);
    if (capacity > UINT16_MAX || last >= capacity || !guest::isHeapPtr(table, capacity * 8u))
        return 0;
    for (uint32_t slot = 0; slot <= last; ++slot) {
        const uint32_t actor = memory.read32(table + slot * 8u);
        if (!near(ram, actor, place) || !world::isLiveHandle(memory, globals, actor, slot))
            continue;
        world::EntitySnapshot entity;
        if (world::readEntity(memory, globals, engine, actor, entity) && entity.classId == place.type)
            return actor;
    }
    return 0;
}

bool isChamber(uint8_t* ram, uint32_t engine) {
    return drakan_game::current() == drakan_game::Game::Ootf && guest::isHeapPtr(engine, world::ctx::kResourceDb + 4) &&
           std::memcmp(ram + engine + world::ctx::kLevelName, kLevel, sizeof(kLevel)) == 0;
}

uint32_t savedCombination(uint8_t* ram, uint32_t engine) {
    // The chamber has an unlinked native counter (296). Its instance value already round-trips through RSG/RLT.
    const uint32_t counter = find(ram, engine, kStateCounter);
    return counter && !guest::read32(ram, counter + kLinkCount) ? instance(ram, counter) : 0;
}

void makeSwitchRepeatable(const drakan_lifecycle::Event& event, uint32_t actor) {
    auto* ram = event.rdram;
    const uint32_t props = guest::readHeap32(ram, actor + world::handle::kProps);
    const uint32_t vtable = guest::readHeap32(ram, props + 8);
    const uint32_t getter = guest::readHeap32(ram, vtable + 0x1c);
    const int16_t adjustment = static_cast<int16_t>(guest::readHeap16(ram, vtable + 0x18));
    const auto mode =
        drakan_guest::callImmediate(ram, *event.ctx, *event.runtime,
                                    drakan_input::GuestCall(getter).arg(props + adjustment).arg(0).arg(UINT32_MAX));
    if (mode && guest::isHeapPtr(*mode, 4)) {
        guest::writeHeap32(ram, *mode, 1); // Toggle, as authored for both switches on PC.
        std::fprintf(stderr, "[rift-crystal] restored toggle mode for switch %x\n", actor);
    }
}

void afterLoad(const drakan_lifecycle::Event& event) {
    const uint32_t engine = drakan_lifecycle::engine(event);
    if (!event.ok || !isChamber(event.rdram, engine))
        return;
    for (const auto& lever : {kLeftSwitch, kRightSwitch}) {
        if (const uint32_t actor = find(event.rdram, engine, lever))
            makeSwitchRepeatable(event, actor);
    }
}

void usePoint(uint8_t* ram, R5900Context* ctx, PS2Runtime* runtime) {
    const uint32_t actor = GPR_U32(ctx, 5), output = GPR_U32(ctx, 6);
    if (ctx->pc != kUsePoint || !guest::isHeapPtr(output, 12))
        return originalUsePoint(ram, ctx, runtime);
    const bool left = near(ram, actor, kLeftSwitch);
    if ((!left && !near(ram, actor, kRightSwitch)) ||
        !isChamber(ram, guest::read32(ram, drakan_region::worldGlobals().contextPtr)))
        return originalUsePoint(ram, ctx, runtime);

    // The model's interaction marker rotates into the wall. Keep the native approach on the walkable side.
    guest::writeF(ram, output, 213970.f);
    guest::writeF(ram, output + 4, 211872.f);
    guest::writeF(ram, output + 8, left ? 121900.f : 134100.f);
    ctx->pc = GPR_U32(ctx, 31);
}

void receive(uint8_t* ram, R5900Context* ctx, PS2Runtime* runtime) {
    const uint32_t relay = guest::readHeap32(ram, GPR_U32(ctx, 4) + 8);
    const uint32_t engine = guest::read32(ram, drakan_region::worldGlobals().contextPtr);
    if (ctx->pc != kRelayReceive || !near(ram, relay, kLock) || !isChamber(ram, engine))
        return originalReceive(ram, ctx, runtime);

    const uint32_t state = savedCombination(ram, engine);
    if (!guest::isHeapPtr(state, 4))
        return originalReceive(ram, ctx, runtime);
    const uint32_t word = guest::read32(ram, state);
    Combination combination;
    if (hasCombination(word))
        combination = {word & 7u, (word & kReleased) != 0};
    const uint32_t payload = guest::readHeap32(ram, GPR_U32(ctx, 5) + 4);
    const uint16_t message = guest::readHeap16(ram, payload);
    ctx->pc = GPR_U32(ctx, 31);
    SET_GPR_U32(ctx, 2, 0);

    if (message == kOn)
        combination.turnLeft();
    else if (message == kOff)
        combination.turnRight();
    else if (message != kTestCombination || combination.released)
        return;
    else
        combination.released = combination.digit == 0;
    guest::write32(ram, state, combination.word());

    if (message == kTestCombination) {
        // The original lock broadcasts 1–6 On pulses in one update. The counters act on the final count.
        const uint32_t manager = guest::read32(ram, engine + kMessageManager);
        const auto pulse = drakan_input::GuestCall(kBroadcast).arg(manager).arg(relay).arg(kOnPayload).arg(2).arg(1);
        drakan_guest::runCurrentSequence(ram, *ctx, *runtime,
                                         std::vector<drakan_input::GuestCall>(combination.digit + 1, pulse));
    }
}

void afterRestore(const drakan_lifecycle::Event& event) {
    if (!event.ok || event.level != kLevel)
        return;
    afterLoad(event);
    auto* ram = event.rdram;
    const uint32_t engine = drakan_lifecycle::engine(event);
    if (!isChamber(ram, engine))
        return;
    const uint32_t state = savedCombination(ram, engine);
    if (!guest::isHeapPtr(state, 4))
        return;

    const uint32_t crystal = find(ram, engine, kCrystal);
    const bool placed = crystal && (guest::read32(ram, crystal + world::handle::kRefTag) & kPlacedItem);
    const uint32_t word = guest::read32(ram, state);
    if (!hasCombination(word)) {
        // The startup timers advanced both dials in old saves. Only the relay shortcut's revealed phase was saved.
        const uint32_t released = instance(ram, find(ram, engine, kReleaseToggler));
        const Combination combination{3, crystal && (!placed || guest::readHeap32(ram, released) == 1)};
        guest::write32(ram, state, combination.word());
    }
}

} // namespace

bool restoreVisibility(uint8_t* ram, R5900Context& ctx, PS2Runtime& runtime, uint32_t toggler, uint32_t state) {
    if (!originalReceive)
        return false;
    const bool isSwap = near(ram, toggler, kReleaseToggler);
    if (!isSwap && !near(ram, toggler, kInitialHider))
        return false;
    const uint32_t engine = guest::read32(ram, drakan_region::worldGlobals().contextPtr);
    if (!isChamber(ram, engine))
        return false;

    // Restore the swap from the saved combination. The one-time setup hider must not override it later in the load.
    ctx.pc = GPR_U32(&ctx, 31);
    if (isSwap) {
        const uint32_t word = guest::readHeap32(ram, savedCombination(ram, engine));
        const bool released = hasCombination(word) ? (word & kReleased) != 0 : state == 1;
        const uint32_t crystal = find(ram, engine, kCrystal);
        const bool placed = crystal && (guest::read32(ram, crystal + world::handle::kRefTag) & kPlacedItem);
        std::vector<drakan_input::GuestCall> calls;
        const auto setVisible = [&](uint32_t actor, bool visible) {
            if (!actor || ((guest::read32(ram, actor + world::handle::kRefTag) & kVisible) != 0) == visible)
                return;
            calls.push_back(drakan_input::GuestCall(kSetVisible).arg(actor).arg(visible));
            if (visible)
                calls.push_back(drakan_input::GuestCall(kActorEvent).arg(actor).arg(0));
        };
        if (placed)
            setVisible(crystal, released);
        setVisible(find(ram, engine, kDecoy), placed && !released);
        drakan_guest::runCurrentSequence(ram, ctx, runtime, calls);
    }
    return true;
}

void install(PS2Runtime& runtime) {
    if (!drakan_region::supports(drakan_region::Feature::OotfEncounters) || !drakan_lifecycle::saveRestoreInstalled() ||
        !runtime.hasFunction(kRelayReceive) || !runtime.hasFunction(kBroadcast) || !runtime.hasFunction(kSetVisible) ||
        !runtime.hasFunction(kActorEvent) || !runtime.hasFunction(kUsePoint))
        return;
    originalReceive = runtime.lookupFunction(kRelayReceive);
    runtime.replaceFunction(kRelayReceive, receive);
    originalUsePoint = runtime.lookupFunction(kUsePoint);
    runtime.replaceFunction(kUsePoint, usePoint);
    drakan_lifecycle::subscribe(drakan_lifecycle::Kind::AfterLevelLoad, afterLoad);
    drakan_lifecycle::subscribe(drakan_lifecycle::Kind::AfterSaveRestore, afterRestore);
}

} // namespace drakan_rift_crystal
