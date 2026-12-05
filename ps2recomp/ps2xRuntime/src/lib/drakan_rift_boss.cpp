#include "drakan_rift_boss.h"

#include "drakan_game.h"
#include "drakan_guest_call.h"
#include "drakan_guest_layout.h"
#include "drakan_lifecycle.h"
#include "drakan_region.h"
#include "input/QuickSlots.h"
#include "runtime/guest_access.h"
#include "world/Reader.h"

#ifdef PS2X_HAVE_GSR
#include "drakan_netplay.h"
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace drakan_rift_boss {
namespace {

constexpr uint32_t kMoveActor = 0x17ea70u;
constexpr uint32_t kFlushActors = 0x142e50u, kWorldUpdateFlushReturn = 0x1410fcu;
constexpr uint32_t kPlayAnimation = 0x2dc168u, kAimTransform = 0x13de88u, kLaunchProjectile = 0x49e638u;
constexpr uint32_t kNpcTarget = 0x244u, kBreathClips = 245u;
constexpr uint32_t kHeadClass = 0x1003bu;
constexpr uint32_t kCounterClass = 0x10007u, kTimerClass = 0x1003eu;
constexpr uint32_t kMessageManager = 0x33cu, kOnPayload = 0x4fbc48u, kTimerRunning = 0x8u;
constexpr uint32_t kConstrainToGround = 85u;
constexpr uint32_t kVisible = 1u, kPendingRemoval = 0x80000000u;
constexpr uint32_t kActorCell = 0x7cu, kActorSphereCenter = 0xe8u, kNoCell = UINT32_MAX;
constexpr uint32_t kRiftChamberCell = 73u;
// The converted Chaos, Guided and Rapido projectiles. The spray source uses a PC-only launcher.
constexpr std::array<uint32_t, 4> kProjectiles{0x34906u, 0x34906u, 0x34907u, 0x34908u};
// The authored neck bases sit on the rift portal at the bottom of the chamber, unscaled like the original level.
// Earlier packs moved them to 83000 at scale 0.27 (and before that 1.6); quicksaves keep that transform.
constexpr float kNeckBaseHeight = 58320.53125f;
constexpr float kHeadScale = 1.f;
constexpr world::Vec3 kCounterPosition{349824.f, 97125.f, 162560.f};
constexpr world::Vec3 kEndingTimerPosition{341504.f, 122875.f, 155989.328125f};
constexpr std::array<world::Vec3, 4> kAnchors{{
    {335829.f, kNeckBaseHeight, 174124.f},
    {333780.f, kNeckBaseHeight, 191445.f},
    {351105.f, kNeckBaseHeight, 175530.f},
    {348715.f, kNeckBaseHeight, 189739.f},
}};

struct Head {
    uint32_t handle = 0;
    uint32_t resourceIndex = 0;
    uint32_t ref = 0;
    world::Vec3 anchor;
    bool emerged = false;
    float untilAttack = 0.f;
    uint32_t breathClip = 0;
    uint32_t projectile = UINT32_MAX;
    bool windingUp = false;
    world::Vec3 aimAt;
    bool defeated = false;
};

std::array<Head, kAnchors.size()> heads;
PS2Runtime::RecompiledFunction moveActor = nullptr;
PS2Runtime::RecompiledFunction flushActors = nullptr;
bool resumingActorFlush = false;
world::EntitySnapshot deathCounter, endingTimer;
bool endingOffered = false;

bool hasHeadController(const drakan_lifecycle::Event& event, uint32_t actor) {
    const uint32_t props = guest::readHeap32(event.rdram, actor + world::handle::kProps);
    const uint32_t vtable = guest::readHeap32(event.rdram, props + 8);
    const uint32_t getter = guest::readHeap32(event.rdram, vtable + 0x1c);
    const auto adjust = static_cast<int16_t>(guest::readHeap16(event.rdram, vtable + 0x18));
    const auto value = drakan_guest::callImmediate(
        event.rdram, *event.ctx, *event.runtime,
        drakan_input::GuestCall(getter).arg(props + adjust).arg(kConstrainToGround).arg(UINT32_MAX));
    return value && guest::isHeapPtr(*value) && guest::read32(event.rdram, *value) == 0;
}

uint32_t projectileIndex(const uint8_t* ram, uint32_t resource) {
    const uint32_t engine = guest::read32(ram, drakan_layout::kEngineContextPtr);
    const uint32_t db = guest::readHeap32(ram, engine + world::ctx::kResourceDb);
    const uint32_t table = guest::readHeap32(ram, db + world::resdb::kRecordTable);
    const uint32_t count = guest::readHeap32(ram, db + world::resdb::kRecordCount);
    if (count > 0x20000u || !guest::isHeapPtr(table, (count + 1) * world::resdb::kRecordSize))
        return UINT32_MAX;
    for (uint32_t i = 0; i <= count; ++i) {
        const uint32_t entry = table + i * world::resdb::kRecordSize;
        if (guest::readHeap32(ram, entry) == resource &&
            guest::readHeap32(ram, entry + world::resdb::kRecClass) == 0x10008u)
            return i;
    }
    return UINT32_MAX;
}

void findHeads(const drakan_lifecycle::Event& event) {
    heads = {};
    deathCounter = {};
    endingTimer = {};
    endingOffered = false;
    resumingActorFlush = false;
    if (!event.ok || event.level != "OotF 12 - Rift World" || drakan_game::current() != drakan_game::Game::Ootf)
        return;

    const guest::RamView<world::IGuestMemory> memory(event.rdram);
    world::ReaderState reader;
    world::Snapshot snapshot;
    if (world::readSnapshot(memory, {}, reader, snapshot) != world::ReadStatus::Ok)
        return;

    for (const auto& entity : snapshot.entities) {
        if (entity.classId == kCounterClass && world::distance(entity.position, kCounterPosition) < 1.f)
            deathCounter = entity;
        if (entity.classId == kTimerClass && world::distance(entity.position, kEndingTimerPosition) < 1.f)
            endingTimer = entity;
    }

    for (size_t i = 0; i < kAnchors.size(); ++i) {
        const auto anchor = kAnchors[i];
        const auto actor = std::ranges::find_if(snapshot.entities, [&](const world::EntitySnapshot& entity) {
            return entity.classId == kHeadClass && std::abs(entity.position.x - anchor.x) < 1.f &&
                   std::abs(entity.position.z - anchor.z) < 1.f;
        });
        if (actor == snapshot.entities.end() || !hasHeadController(event, actor->handle))
            continue;
        const uint32_t props = guest::readHeap32(event.rdram, actor->handle + world::handle::kProps);
        const uint32_t values = guest::readHeap32(event.rdram, props + 4);
        const uint32_t clips = guest::readHeap32(event.rdram, values + 4 * kBreathClips);
        auto& head = heads[i];
        head = {actor->handle, actor->resourceIndex, actor->ref, anchor, false, 2.5f + static_cast<float>(i)};
        if (clips >> 16)
            head.breathClip = guest::readHeap32(event.rdram, values + 4 * (clips & 0xffffu));
        head.projectile = projectileIndex(event.rdram, kProjectiles[i]);
    }
}

template <class Actor>
bool tracked(const uint8_t* ram, const Actor& actor) {
    return actor.handle && guest::readHeap32(ram, actor.handle) == world::Globals{}.handleVtable &&
           guest::readHeap16(ram, actor.handle + world::handle::kSelfRef) == actor.ref &&
           guest::readHeap16(ram, actor.handle + world::handle::kResIndex) == actor.resourceIndex;
}

uint32_t creatureData(const uint8_t* ram, uint32_t handle) {
    const uint32_t inner = guest::readHeap32(ram, handle + world::handle::kInner);
    const uint32_t data = guest::readHeap32(ram, inner + world::handle::kInnerData);
    return guest::readHeap32(ram, data + world::handle::kCreatureSelf) == handle ? data : 0;
}

bool hasHealth(const uint8_t* ram, uint32_t data) {
    return static_cast<int32_t>(guest::readHeap32(ram, data + world::handle::kCreatureHp)) > 0;
}

world::Vec3 correction(const uint8_t* ram, const Head& head) {
    const auto position = guest::read<world::Vec3>(ram, head.handle + world::handle::kPos);
    return {head.anchor.x - position.x, head.anchor.y - position.y, head.anchor.z - position.z};
}

world::Vec3 headAim(const uint8_t* ram, const Head& head, const std::array<float, 9>& rotation) {
    constexpr uint32_t kSkeleton = 0x50u, kPoseFlags = 0x8u, kPoseFinal = 0x100000u;
    constexpr uint32_t kPose = 0x10cu, kPoseCount = 0x114u, kPoseStride = 0x6cu;
    constexpr uint32_t kHeadJoint = 11u, kHeadSkeletonJoints = 16u;
    const uint32_t skeleton = guest::readHeap32(ram, head.handle + kSkeleton);
    const uint32_t pose = guest::readHeap32(ram, skeleton + kPose);
    // Use the animated head joint. The standing pose supplies the aim point until a pose is available.
    world::Vec3 local{1500.f, 19000.f, -5000.f};
    if ((guest::readHeap32(ram, skeleton + kPoseFlags) & kPoseFinal) &&
        guest::readHeap32(ram, skeleton + kPoseCount) == kHeadSkeletonJoints &&
        guest::isHeapPtr(pose, kHeadSkeletonJoints * kPoseStride))
        local = guest::read<world::Vec3>(ram, pose + kHeadJoint * kPoseStride);

    return {head.anchor.x + rotation[0] * local.x + rotation[1] * local.y + rotation[2] * local.z,
            head.anchor.y + rotation[3] * local.x + rotation[4] * local.y + rotation[5] * local.z,
            head.anchor.z + rotation[6] * local.x + rotation[7] * local.y + rotation[8] * local.z};
}

void moveHead(uint8_t* ram, R5900Context* ctx, PS2Runtime* runtime) {
    if (ctx->pc == kMoveActor) {
        const uint32_t actor = getRegU32(ctx, 4);
        const uint32_t delta = getRegU32(ctx, 5);
        const auto head = std::ranges::find(heads, actor, &Head::handle);
        if (head != heads.end() && guest::isHeapPtr(delta, sizeof(world::Vec3)) && tracked(ram, *head)) {
            // Keep the neck base in the pit. Native ground placement and the root-motion deltas would move
            // the whole actor, while the original clips need to bend and raise only the neck and head.
            guest::write(ram, delta, correction(ram, *head));
        }
    }
    moveActor(ram, ctx, runtime);
}

void restoreCell(uint8_t* ram, R5900Context& ctx, PS2Runtime& runtime, const Head& head, uint32_t stack) {
    constexpr uint32_t kWorld = 0x31cu, kCellCount = 0x10u, kWorldVtable = 0x24b4u;
    constexpr uint32_t kLookupThis = 0x68u, kLookup = 0x6cu, kRefileThis = 0x88u, kRefile = 0x8cu;
    const uint32_t engine = guest::read32(ram, drakan_layout::kEngineContextPtr);
    const uint32_t world = guest::readHeap32(ram, engine + kWorld);
    const uint32_t vtable = guest::readHeap32(ram, world + kWorldVtable);
    const auto adjusted = [&](uint32_t offset) {
        return world + static_cast<int16_t>(guest::readHeap16(ram, vtable + offset));
    };
    // Older saves can have visible heads whose bases were outside every active layer.
    const auto cell = drakan_guest::callImmediate(ram, ctx, runtime,
                                                  drakan_input::GuestCall(guest::readHeap32(ram, vtable + kLookup))
                                                      .arg(adjusted(kLookupThis))
                                                      .arg(kNoCell)
                                                      .arg(5)
                                                      .argf(head.anchor.x)
                                                      .argf(head.anchor.y)
                                                      .argf(head.anchor.z),
                                                  {.stack = stack});
    if (!cell || *cell >= guest::readHeap32(ram, world + kCellCount))
        return;
    const uint32_t refile = guest::readHeap32(ram, vtable + kRefile);
    if (!runtime.hasFunction(refile))
        return;
    guest::write32(ram, head.handle + kActorCell, *cell);
    drakan_guest::callImmediate(ram, ctx, runtime,
                                drakan_input::GuestCall(refile).arg(adjusted(kRefileThis)).arg(head.handle),
                                {.stack = stack});
}

void startOrReleaseBreath(uint8_t* ram, R5900Context& ctx, PS2Runtime& runtime, Head& head, uint32_t data,
                          const world::Vec3& mouth, const world::Vec3& player, uint32_t stack) {
    using drakan_input::GuestCall;
    if (!head.windingUp) {
        head.windingUp = true;
        head.untilAttack = 1.25f;
        head.aimAt = {player.x, player.y + 800.f, player.z};
        resumingActorFlush = true;
        drakan_guest::runCurrentSequence(ram, ctx, runtime,
                                         {GuestCall(kPlayAnimation)
                                              .arg(data)
                                              .arg(head.breathClip)
                                              .arg(0)
                                              .arg(0)
                                              .arg(0)
                                              .argf(-1.f)
                                              .argf(-1.f)
                                              .argf(1.f)},
                                         stack);
        return;
    }
    head.windingUp = false;
    head.untilAttack = 5.75f;
    const uint32_t transform = stack + 0x20u, direction = stack + 0x50u, cooldown = stack + 0x60u;
    guest::write(ram, transform, mouth);
    guest::write(ram, direction, world::Vec3{head.aimAt.x - mouth.x, head.aimAt.y - mouth.y, head.aimAt.z - mouth.z});
    const auto aimed = drakan_guest::callImmediate(
        ram, ctx, runtime, GuestCall(kAimTransform).arg(transform).arg(direction).arg(2).arg(1).arg(1).arg(0).arg(0),
        {.stack = stack});
    if (!aimed)
        return;
    guest::write(ram, direction, world::Vec3{});
    guest::write(ram, cooldown, world::Vec3{});
    resumingActorFlush = true;
    drakan_guest::runCurrentSequence(ram, ctx, runtime,
                                     {GuestCall(kLaunchProjectile)
                                          .arg(cooldown)
                                          .arg(head.projectile)
                                          .arg(transform)
                                          .arg(direction)
                                          .arg(head.handle)
                                          .arg(0)
                                          .argf(0.f)},
                                     stack);
}

void offerEndingIfCounterGone(uint8_t* ram, R5900Context& ctx, PS2Runtime& runtime, uint32_t engine) {
    if (endingOffered || !tracked(ram, endingTimer) || tracked(ram, deathCounter) ||
        !std::ranges::all_of(heads, [](const Head& head) { return head.defeated; }))
        return;
    const uint32_t flags = guest::readHeap32(ram, endingTimer.handle + world::handle::kRefTag);
    if (flags & (kTimerRunning | kPendingRemoval))
        return;
    const uint32_t manager = guest::readHeap32(ram, engine + kMessageManager);
    const uint32_t table = guest::readHeap32(ram, manager);
    const uint32_t send = guest::readHeap32(ram, table + 0x14);
    if (!runtime.hasFunction(send))
        return;
    const auto adjust = static_cast<int16_t>(guest::readHeap16(ram, table + 0x10));
    // A missing counter can strand the ending after all four real deaths. Start the same
    // five-second timer the level uses, leaving the sequence and credits to the game.
    endingOffered = true;
    resumingActorFlush = true;
    drakan_guest::runCurrentSequence(ram, ctx, runtime,
                                     {drakan_input::GuestCall(send)
                                          .arg(manager + adjust)
                                          .arg(0)
                                          .arg(endingTimer.handle)
                                          .arg(kOnPayload)
                                          .arg(2)
                                          .arg(1)});
}

void finishActorUpdates(uint8_t* ram, R5900Context* ctx, PS2Runtime* runtime) {
    if (ctx->pc == kFlushActors && getRegU32(ctx, 31) == kWorldUpdateFlushReturn &&
        !std::exchange(resumingActorFlush, false) && !drakan_lifecycle::transitionActive() &&
        std::ranges::any_of(heads, [](const Head& head) { return head.handle != 0; })) {
        const uint32_t stack = getRegU32(ctx, 29) - 0x80u;
        const uint32_t scratch = stack + 0x20u;
        const uint32_t engine = guest::read32(ram, drakan_layout::kEngineContextPtr);
        const uint32_t player = guest::readHeap32(ram, engine + drakan_layout::engine::kControlledActor);
        const auto playerPos = guest::read<world::Vec3>(ram, player + world::handle::kPos);
#ifdef PS2X_HAVE_GSR
        const auto coop = drakan_netplay::coopLink();
        const bool ownsFight = !coop.active || coop.host;
#else
        const bool ownsFight = true;
#endif
        const bool fight = ownsFight && player && !guest::read32(ram, drakan_input::quickslot::kScriptedFlag) &&
                           guest::readHeap32(ram, player + kActorCell) == kRiftChamberCell;
        const float dt = std::clamp(guest::readF(ram, drakan_layout::kWorldDt), 0.f, 0.05f);
        Head* attacker = nullptr;
        uint32_t attackerData = 0;
        world::Vec3 mouth;
        for (auto& head : heads) {
            if (!tracked(ram, head))
                continue;
            const uint32_t data = creatureData(ram, head.handle);
            head.defeated |= data && !hasHealth(ram, data);
            const uint32_t flags = guest::readHeap32(ram, head.handle + world::handle::kRefTag);
            head.emerged |= (flags & kVisible) != 0;
            if (!head.emerged || (flags & kPendingRemoval))
                continue;
            const auto delta = correction(ram, head);
            auto rotation = guest::read<std::array<float, 9>>(ram, head.handle + world::handle::kRot);
            const float scale = std::hypot(rotation[0], rotation[1], rotation[2]);
            const bool restoreScale = std::isfinite(scale) && scale > 0.f && std::abs(scale - kHeadScale) > 0.001f;
            const bool moved = std::abs(delta.x) >= 1.f || std::abs(delta.y) >= 1.f || std::abs(delta.z) >= 1.f;
            if (restoreScale || moved || guest::readHeap32(ram, head.handle + kActorCell) == kNoCell) {
                // A save restores the old scale as part of the rotation matrix. The move call updates the
                // spatial lists and bounds for both the new position and the rescaled pose.
                uint32_t pose = 0;
                if (restoreScale) {
                    for (auto& component : rotation)
                        component *= kHeadScale / scale;
                    pose = scratch + 0x10u;
                    guest::write(ram, pose + sizeof(world::Vec3), rotation);
                }
                guest::write(ram, scratch, delta);
                drakan_guest::callImmediate(ram, *ctx, *runtime,
                                            drakan_input::GuestCall(kMoveActor).arg(head.handle).arg(scratch).arg(pose),
                                            {.original = moveActor, .stack = stack});
                if (guest::readHeap32(ram, head.handle + kActorCell) == kNoCell)
                    restoreCell(ram, *ctx, *runtime, head, stack);
            }
            if (data && !head.defeated) {
                const auto aim = headAim(ram, head, rotation);
                guest::write(ram, head.handle + kActorSphereCenter, aim);
                if (fight && head.breathClip && head.projectile != UINT32_MAX && (flags & kVisible) &&
                    guest::readHeap16(ram, data + kNpcTarget) && world::distance(playerPos, aim) <= 15000.f) {
                    head.untilAttack -= dt;
                    if (!attacker && head.untilAttack <= 0.f) {
                        attacker = &head;
                        attackerData = data;
                        mouth = aim;
                    }
                } else if (head.windingUp) {
                    head.windingUp = false;
                    head.untilAttack = 3.f;
                }
            }
        }
        if (attacker)
            startOrReleaseBreath(ram, *ctx, *runtime, *attacker, attackerData, mouth, playerPos, stack);
        if (ownsFight)
            offerEndingIfCounterGone(ram, *ctx, *runtime, engine);
    }
    flushActors(ram, ctx, runtime);
}

} // namespace

std::array<uint32_t, 4> targetableHeads(const uint8_t* ram) {
    std::array<uint32_t, kAnchors.size()> result{};
    for (size_t i = 0; i < heads.size(); ++i) {
        const auto& head = heads[i];
        if (tracked(ram, head) &&
            (guest::readHeap32(ram, head.handle + world::handle::kRefTag) & (kVisible | kPendingRemoval)) == kVisible &&
            guest::readHeap32(ram, head.handle + kActorCell) != kNoCell &&
            hasHealth(ram, creatureData(ram, head.handle)))
            result[i] = head.handle;
    }
    return result;
}

void install(PS2Runtime& runtime) {
    if (!drakan_region::build().identityAddresses || !runtime.hasFunction(kMoveActor) ||
        !runtime.hasFunction(kFlushActors) || !runtime.hasFunction(kPlayAnimation) ||
        !runtime.hasFunction(kAimTransform) || !runtime.hasFunction(kLaunchProjectile))
        return;
    moveActor = runtime.lookupFunction(kMoveActor);
    flushActors = runtime.lookupFunction(kFlushActors);
    runtime.replaceFunction(kMoveActor, moveHead);
    runtime.replaceFunction(kFlushActors, finishActorUpdates);
    using drakan_lifecycle::Kind;
    drakan_lifecycle::subscribe(Kind::BeforeLevelLoad, [](const auto&) { heads = {}; });
    drakan_lifecycle::subscribe(Kind::AfterLevelLoad, findHeads);
    drakan_lifecycle::subscribe(Kind::AfterSaveRestore, findHeads);
}

} // namespace drakan_rift_boss
