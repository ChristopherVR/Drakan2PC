#include "drakan_visibility_restore.h"

#include "drakan_game.h"
#include "drakan_guest_call.h"
#include "drakan_region.h"
#include "drakan_rift_crystal.h"
#include "runtime/guest_access.h"
#include "world/Reader.h"

#include <algorithm>
#include <cstdio>
#include <vector>

namespace drakan_visibility_restore {
namespace {

constexpr uint32_t kRestore = 0x28da60, kRestoreReturn = 0x28dd1c;
constexpr uint32_t kSetVisible = 0x17e418, kActorEvent = 0x17a540;
constexpr uint32_t kGroundObject = 0x10011, kVisible = 1;
constexpr uint32_t kLinks = 0x90, kLinkCount = 0x98;

PS2Runtime::RecompiledFunction originalRestore = nullptr;

struct Target {
    uint32_t handle;
    bool initiallyVisible;
};

std::vector<Target> readGroundTargets(const uint8_t* ram, const world::IGuestMemory& memory, uint32_t toggler) {
    const uint32_t count = memory.read32(toggler + kLinkCount);
    const uint32_t links = memory.read32(toggler + kLinks);
    if (count < 2 || count > UINT16_MAX || !guest::isHeapPtr(links, count * 2u))
        return {};

    const world::Globals globals;
    const uint32_t engine = memory.read32(globals.contextPtr);
    if (!guest::isHeapPtr(engine, world::ctx::kResourceDb + 4))
        return {};
    const uint32_t table = memory.read32(engine + world::ctx::kRegistryTable);
    const uint32_t slots = memory.read32(engine + world::ctx::kRegistryCapacity);
    const uint32_t last = memory.read32(engine + world::ctx::kRegistryHighWater);
    if (slots == 0 || slots > UINT16_MAX || !guest::isHeapPtr(table, slots * 8u))
        return {};

    std::vector<Target> targets;
    targets.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        const uint16_t ref = guest::read16(ram, links + i * 2u);
        if (!ref || ref > slots || ref - 1u > last)
            return {};
        const uint32_t actor = memory.read32(table + (ref - 1u) * 8u);
        if (!guest::isHeapPtr(actor, 0x120) || !world::isLiveHandle(memory, globals, actor, ref - 1u))
            return {};
        world::EntitySnapshot entity;
        world::readEntity(memory, globals, engine, actor, entity);
        if (entity.classId != kGroundObject)
            return {};
        targets.push_back({actor, (memory.read32(actor + world::handle::kRefTag) & kVisible) != 0});
    }
    return targets;
}

bool isToggleMode(uint8_t* ram, R5900Context& ctx, PS2Runtime& runtime, uint32_t toggler) {
    const uint32_t props = guest::readHeap32(ram, toggler + world::handle::kProps);
    const uint32_t vtable = guest::readHeap32(ram, props + 8);
    const uint32_t getter = guest::readHeap32(ram, vtable + 0x1c);
    const int16_t adjustment = static_cast<int16_t>(guest::readHeap16(ram, vtable + 0x18));
    const auto mode = drakan_guest::callImmediate(
        ram, ctx, runtime, drakan_input::GuestCall(getter).arg(props + adjustment).arg(0).arg(UINT32_MAX));
    return mode && guest::isHeapPtr(*mode) && guest::read32(ram, *mode) == 0;
}

void restore(uint8_t* ram, R5900Context* ctx, PS2Runtime* runtime) {
    const uint32_t instance = GPR_U32(ctx, 4), ret = GPR_U32(ctx, 31);
    if (ctx->pc != kRestore || ret != kRestoreReturn || drakan_game::current() != drakan_game::Game::Ootf ||
        !guest::isHeapPtr(instance, 8)) {
        originalRestore(ram, ctx, runtime);
        return;
    }

    const uint32_t state = guest::read32(ram, instance);
    const uint32_t toggler = guest::read32(ram, instance + 4);
    if (drakan_rift_crystal::restoreVisibility(ram, *ctx, *runtime, toggler, state))
        return;
    if ((state != 1 && state != 2) || !guest::isHeapPtr(toggler, kLinkCount + 4)) {
        originalRestore(ram, ctx, runtime);
        return;
    }

    const guest::RamView<world::IGuestMemory> memory(ram);
    const auto targets = readGroundTargets(ram, memory, toggler);
    if (targets.empty() ||
        std::ranges::all_of(targets,
                            [&](const Target& t) { return t.initiallyVisible == targets.front().initiallyVisible; }) ||
        !isToggleMode(ram, *ctx, *runtime, toggler)) {
        originalRestore(ram, ctx, runtime);
        return;
    }

    // Live toggles flip each target individually. Restore records the first target's visibility and ground pieces
    // start with their level flags, so applying that same flip to every piece preserves complementary walls.
    const bool flipped = targets.front().initiallyVisible != (state == 1);
    std::vector<drakan_input::GuestCall> calls;
    calls.reserve(targets.size() * 2);
    for (const auto& target : targets) {
        const bool visible = target.initiallyVisible != flipped;
        calls.push_back(drakan_input::GuestCall(kSetVisible).arg(target.handle).arg(visible));
        if (visible)
            calls.push_back(drakan_input::GuestCall(kActorEvent).arg(target.handle).arg(0));
    }
    std::fprintf(stderr, "[ootf-visibility] restored %zu complementary wall pieces (state %u)\n", targets.size(),
                 state);
    ctx->pc = ret;
    // Activation can stream a model and yield. Resume the save loader after the ordered guest calls finish.
    drakan_guest::runCurrentSequence(ram, *ctx, *runtime, calls);
}

} // namespace

void install(PS2Runtime& runtime) {
    if (!drakan_region::build().identityAddresses || !runtime.hasFunction(kRestore) ||
        !runtime.hasFunction(kSetVisible) || !runtime.hasFunction(kActorEvent))
        return;
    originalRestore = runtime.lookupFunction(kRestore);
    runtime.replaceFunction(kRestore, restore);
}

} // namespace drakan_visibility_restore
