#include "drakan_alwarren_flames.h"

#include "drakan_combat_guest.h"
#include "drakan_guest_layout.h"
#include "drakan_input_flow.h"
#include "drakan_lifecycle.h"
#include "drakan_region.h"
#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"
#include "drakan_world_globals.h"
#include "runtime/guest_access.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <vector>

namespace drakan_alwarren_flames {
namespace {
constexpr uint32_t kFlameEmitter = 0x1002b;
constexpr uint32_t kVisible = 1, kOn = 4;
constexpr uint32_t kDamagePerSecond = 0x2c, kLoopSound = 0x64;
constexpr uint32_t kMagicFlameResource = 0x34286;
constexpr uint32_t kLegacyFlameLoop = 0x4000c;
constexpr auto kAlwarren = "OotF 07 - Alwarren";
constexpr uint32_t kAuthoredDamage = std::bit_cast<uint32_t>(1000.0f);

// The Order of the Flame barrier crystal placements. All of their emitters are within 1,500 world units.
constexpr world::Vec3 kCrystals[] = {
    {264192, 50506, 417792}, {225323, 50591, 415803}, {235520, 56909, 493568},
    {292890, 48266, 436250}, {301034, 50579, 495702}, {276548, 50591, 507903},
};
constexpr float kRingRadius = 2000.0f;

const uint32_t kDrawTerrain = drakan_region::guestAddress(0x153828);
const uint32_t kTerrainLayers = drakan_region::guestAddress(0x4dc110u) + 8, kTerrainCount = kTerrainLayers + 8;
constexpr uint32_t kLayerSize = 0x164, kLayerHeights = 0x28, kLayerHeightBase = 0xc;
constexpr uint32_t kLayerType = 0x4c, kLayerFormat = 0x50, kFlatHeights = 0x400000;
constexpr uint32_t kLayerBottom = 0x150, kLayerTop = 0x15c;
constexpr uint32_t kFloodStartLayer = 1249, kFloodEndLayer = 1248;
constexpr uint32_t kLandMorph = 0x10035;
constexpr uint32_t kMorphDuration = 4, kMorphElapsed = 0xc;

struct Fountain {
    uint32_t instance = 0, layer = 0, height = 0;
    uint16_t dry = 0, full = 0;
    float bottom = 0, top = 0;
};

Fountain fountain;
PS2Runtime::RecompiledFunction originalDrawTerrain = nullptr, originalPlayActorSound = nullptr;
const uint32_t kPlayActorSound = drakan_region::guestAddress(0x1b8330);
bool alwarren = false;
std::vector<uint32_t> crystalFlames;
float damageRemainder = 0;

uint32_t resourceOf(const uint8_t* ram, uint32_t actor) {
    if (!guest::isHeapPtr(guest::phys(actor), world::handle::kResIndex + 2))
        return 0;
    const uint32_t ctx = guest::read32(ram, drakan_region::worldGlobals().contextPtr);
    const uint32_t db = guest::readHeap32(ram, ctx + world::ctx::kResourceDb);
    const uint16_t index = guest::readHeap16(ram, actor + world::handle::kResIndex);
    if (index == 0xffff || index > guest::readHeap32(ram, db + world::resdb::kRecordCount))
        return 0;
    const uint32_t table = guest::readHeap32(ram, db + world::resdb::kRecordTable);
    return table ? guest::readHeap32(ram, table + index * world::resdb::kRecordSize + world::resdb::kRecId) : 0;
}

void playActorSound(uint8_t* ram, R5900Context* ctx, PS2Runtime* runtime) {
    // Save restore can start the old serialized loop before the actor fix runs.
    if (alwarren && ctx->pc == kPlayActorSound && GPR_U32(ctx, 5) == kLegacyFlameLoop &&
        resourceOf(ram, GPR_U32(ctx, 6)) == kMagicFlameResource) {
        SET_GPR_U64(ctx, 2, 0u);
        ctx->pc = GPR_U32(ctx, 31);
        return;
    }
    originalPlayActorSound(ram, ctx, runtime);
}

uint32_t instanceOf(const uint8_t* ram, uint32_t actor) {
    const uint32_t inner = guest::readHeap32(ram, actor + world::handle::kInner);
    return guest::readHeap32(ram, inner + world::handle::kInnerData);
}

void bindFountain(const uint8_t* ram, const world::Snapshot& snapshot) {
    const auto morph = std::find_if(snapshot.entities.begin(), snapshot.entities.end(), [](const auto& actor) {
        return actor.classId == kLandMorph && std::abs(actor.position.x - 294840.0f) < 1.0f &&
               std::abs(actor.position.z - 432631.0f) < 1.0f;
    });
    if (morph == snapshot.entities.end())
        return;
    const uint32_t instance = instanceOf(ram, morph->handle);
    const uint32_t layers = guest::read32(ram, kTerrainLayers), count = guest::read32(ram, kTerrainCount);
    if (!guest::isHeapPtr(guest::phys(instance), kMorphElapsed + 4) || !count || count > 4096 ||
        !guest::isHeapPtr(guest::phys(layers), count * kLayerSize))
        return;

    uint32_t start = 0, end = 0;
    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t layer = layers + i * kLayerSize;
        if (guest::read32(ram, layer + kLayerType) != 2 || !(guest::read32(ram, layer + kLayerFormat) & kFlatHeights))
            continue;
        const uint32_t id = guest::read32(ram, layer + 4);
        if (id == kFloodStartLayer)
            start = layer;
        else if (id == kFloodEndLayer)
            end = layer;
    }
    if (!start || !end)
        return;
    const uint32_t height = guest::read32(ram, start + kLayerHeights);
    const uint32_t target = guest::read32(ram, end + kLayerHeights);
    if (!guest::isHeapPtr(guest::phys(height), 2) || !guest::isHeapPtr(guest::phys(target), 2))
        return;
    const float baseDelta = guest::readF(ram, end + kLayerHeightBase) - guest::readF(ram, start + kLayerHeightBase);
    const float full = guest::read16(ram, target) + baseDelta * 0.5f;
    if (!std::isfinite(full) || full < 0 || full > UINT16_MAX)
        return;
    fountain = {instance,
                start,
                height,
                guest::read16(ram, height),
                static_cast<uint16_t>(std::lround(full)),
                guest::readF(ram, start + kLayerBottom),
                guest::readF(ram, start + kLayerTop)};
}

void drawTerrain(uint8_t* ram, R5900Context* ctx, PS2Runtime* runtime) {
    if (ctx->pc == kDrawTerrain && fountain.instance) {
        const float duration = guest::readF(ram, fountain.instance + kMorphDuration);
        const float elapsed = guest::readF(ram, fountain.instance + kMorphElapsed);
        if (duration > 0 && std::isfinite(elapsed)) {
            // The Land Morph advances and saves its clock, but leaves the planar water height at its starting value.
            const float progress = std::clamp(elapsed / duration, 0.0f, 1.0f);
            const auto height =
                static_cast<uint16_t>(std::lround(std::lerp(float(fountain.dry), float(fountain.full), progress)));
            if (guest::read16(ram, fountain.height) != height) {
                const float rise = 2.0f * (height - fountain.dry);
                guest::write16(ram, fountain.height, height);
                guest::writeF(ram, fountain.layer + kLayerBottom, fountain.bottom + rise);
                guest::writeF(ram, fountain.layer + kLayerTop, fountain.top + rise);
            }
        }
    }
    originalDrawTerrain(ram, ctx, runtime);
}

void restoreFlames(const drakan_lifecycle::Event& event) {
    if (!event.ok || event.level != kAlwarren)
        return;

    // A quickload can restore the old invisible handles after Level_Load returns.
    const guest::RamView<world::IGuestMemory> memory(event.rdram);
    world::ReaderState reader;
    world::Snapshot snapshot;
    if (world::readSnapshot(memory, drakan_region::worldGlobals(), reader, snapshot) != world::ReadStatus::Ok)
        return;

    if (event.kind == drakan_lifecycle::Kind::AfterSaveRestore || !event.fromSave)
        bindFountain(event.rdram, snapshot);

    crystalFlames.clear();
    damageRemainder = 0;
    unsigned restored = 0;
    for (const world::EntitySnapshot& actor : snapshot.entities) {
        if (actor.classId != kFlameEmitter ||
            !std::any_of(std::begin(kCrystals), std::end(kCrystals), [&actor](const world::Vec3& crystal) {
                const float dx = actor.position.x - crystal.x;
                const float dy = actor.position.y - crystal.y;
                const float dz = actor.position.z - crystal.z;
                return dx * dx + dy * dy + dz * dz < kRingRadius * kRingRadius;
            }))
            continue;

        crystalFlames.push_back(actor.handle);
        const uint32_t instance = instanceOf(event.rdram, actor.handle);
        if (!guest::isHeapPtr(guest::phys(instance), kDamagePerSecond + sizeof(float)))
            continue;

        const uint32_t flags = actor.handle + world::handle::kRefTag;
        const uint32_t current = guest::readHeap32(event.rdram, flags);
        const uint32_t damage = instance + kDamagePerSecond;
        if (actor.resourceId == kMagicFlameResource &&
            guest::readHeap32(event.rdram, instance + kLoopSound) == kLegacyFlameLoop)
            guest::writeHeap32(event.rdram, instance + kLoopSound, 0);
        if ((current & kVisible) && guest::readHeap32(event.rdram, damage) == kAuthoredDamage)
            continue;

        // Earlier saves can contain visible emitters with the damage cleared. The On/Off bit belongs to the timers.
        guest::writeHeap32(event.rdram, damage, kAuthoredDamage);
        guest::writeHeap32(event.rdram, flags, current | kVisible);
        ++restored;
    }
    if (restored)
        std::fprintf(stderr, "[alwarren-flames] restored %u crystal flame emitters\n", restored);
}
} // namespace

void beforePadMgr(drakan_input::IGuest& input, uint8_t* ram, bool gameplay) {
    if (crystalFlames.empty())
        return;
    if (!gameplay || drakan_lifecycle::transitionActive() || drakan_input_flow::playerHealth(input) <= 0) {
        damageRemainder = 0;
        return;
    }
    const uint32_t engine = guest::read32(ram, drakan_region::worldGlobals().contextPtr);
    const uint32_t player = guest::readHeap32(ram, engine + world::ctx::kPlayerHandle);
    if (guest::readHeap32(ram, player + world::handle::kType) != world::type::kPlayer) {
        damageRemainder = 0;
        return;
    }

    // These PS2 particle emitters draw the jets without sending contact damage to Rynn. Use the plume's width at
    // walking height and the visible reach of the flame. The clear gaps between emitters remain passable.
    constexpr float kContactRadius = 210.0f, kFlameHeight = 1100.0f;
    const uint32_t pos = player + world::handle::kPos;
    const float x = guest::readF(ram, pos), y = guest::readF(ram, pos + 4), z = guest::readF(ram, pos + 8);
    float damage = 0;
    for (const uint32_t actor : crystalFlames) {
        const uint32_t flags = guest::readHeap32(ram, actor + world::handle::kRefTag);
        if ((flags & (0x80000000u | kVisible | kOn)) != (kVisible | kOn))
            continue;
        const uint32_t origin = actor + world::handle::kPos;
        const float dx = x - guest::readF(ram, origin), dy = y - guest::readF(ram, origin + 4),
                    dz = z - guest::readF(ram, origin + 8);
        if (dx * dx + dz * dz > kContactRadius * kContactRadius || dy < 0 || dy > kFlameHeight ||
            resourceOf(ram, actor) != kMagicFlameResource)
            continue;
        damage =
            std::max(damage, std::bit_cast<float>(guest::readHeap32(ram, instanceOf(ram, actor) + kDamagePerSecond)));
    }
    if (damage <= 0) {
        damageRemainder = 0;
        return;
    }
    const float dt = guest::readF(ram, drakan_region::guestAddress(drakan_layout::kWorldDt));
    if (!(dt > 0 && dt <= 0.1f) || input.postBusy())
        return;
    damageRemainder += damage * dt;
    const auto points = static_cast<uint32_t>(damageRemainder);
    if (points && drakan_combat_guest::postPlayerDamage(input, instanceOf(ram, player), points))
        damageRemainder -= static_cast<float>(points);
}

void install(PS2Runtime& runtime) {
    if (!drakan_region::supports(drakan_region::Feature::OotfEncounters))
        return;
    originalDrawTerrain = runtime.lookupFunction(kDrawTerrain);
    if (originalDrawTerrain)
        runtime.replaceFunction(kDrawTerrain, drawTerrain);

    originalPlayActorSound = runtime.lookupFunction(kPlayActorSound);
    if (originalPlayActorSound)
        runtime.replaceFunction(kPlayActorSound, playActorSound);

    using drakan_lifecycle::Kind;
    drakan_lifecycle::subscribe(Kind::BeforeLevelLoad, [](const auto& event) {
        fountain = {};
        crystalFlames.clear();
        damageRemainder = 0;
        alwarren = event.level == kAlwarren;
    });
    drakan_lifecycle::subscribe(Kind::BeforeSaveRestore,
                                [](const auto& event) { alwarren = event.level == kAlwarren; });
    drakan_lifecycle::subscribe(Kind::AfterLevelLoad, restoreFlames);
    drakan_lifecycle::subscribe(Kind::AfterSaveRestore, restoreFlames);
}
} // namespace drakan_alwarren_flames
