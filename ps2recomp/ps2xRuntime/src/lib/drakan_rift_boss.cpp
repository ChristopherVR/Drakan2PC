#include "drakan_rift_boss.h"

#include "drakan_game.h"
#include "drakan_guest_call.h"
#include "drakan_guest_layout.h"
#include "drakan_lifecycle.h"
#include "drakan_region.h"
#include "input/QuickSlots.h"
#include "drakan_world_globals.h"
#include "runtime/guest_access.h"

#ifdef PS2X_HAVE_DRAKAN_SETTINGS
#include "drakan_netplay.h"
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <utility>
#include <vector>

namespace drakan_rift_boss {
namespace {

const uint32_t kMoveActor = drakan_region::guestAddress(0x17ea70u);
const uint32_t kFlushActors = drakan_region::guestAddress(0x142e50u),
               kWorldUpdateFlushReturn = drakan_region::guestAddress(0x1410fcu);
const uint32_t kPlayAnimation = drakan_region::guestAddress(0x2dc168u),
               kAimTransform = drakan_region::guestAddress(0x13de88u),
               kLaunchProjectile = drakan_region::guestAddress(0x49e638u);
// The message handler of the Primitive Giant controller (inner +0x14). Message 8 is the per-frame update.
const uint32_t kCreatureMessages = drakan_region::guestAddress(0x2df290u), kUpdateMessage = 8u;
constexpr uint32_t kIdleClipField = 194u, kSummonClipField = 222u, kBreathClipsField = 245u;
constexpr uint32_t kHeadClass = 0x1003bu;
constexpr uint32_t kCounterClass = 0x10007u, kTimerClass = 0x1003eu;
const uint32_t kMessageManager = 0x33cu, kOnPayload = drakan_region::guestAddress(0x4fbc48u), kTimerRunning = 0x8u;
constexpr uint32_t kConstrainToGround = 85u;
constexpr uint32_t kVisible = 1u, kPendingRemoval = 0x80000000u;
constexpr uint32_t kActorCell = 0x7cu, kActorSphereCenter = 0xe8u, kNoCell = UINT32_MAX;
// The actor keeps the reciprocal of its per-axis scale beside the matrix; the engine rebuilds the matrix with it.
constexpr uint32_t kActorInverseScale = 0x44u;
constexpr uint32_t kRiftChamberCell = 73u;
constexpr float kAttackRange = 20000.f;
constexpr float kTurnRate = 1.2f; // radians per second
// The converted Chaos, Guided and Rapido projectiles. The spray source uses a PC-only launcher.
std::array<uint32_t, 4> g_projectiles{};
// The authored neck bases sit on the rift portal at the bottom of the chamber, unscaled like the original level.
// Earlier packs moved them to 83000 at scale 0.27 (and before that 1.6); quicksaves keep that transform.
constexpr float kNeckBaseHeight = 58320.53125f;
constexpr world::Vec3 kCounterPosition{349824.f, 97125.f, 162560.f};
constexpr world::Vec3 kEndingTimerPosition{341504.f, 122875.f, 155989.328125f};
constexpr std::array<world::Vec3, 4> kAnchors{{
    {335829.f, kNeckBaseHeight, 174124.f},
    {333780.f, kNeckBaseHeight, 191445.f},
    {351105.f, kNeckBaseHeight, 175530.f},
    {348715.f, kNeckBaseHeight, 189739.f},
}};

struct Clip {
    uint32_t id = 0;
    float time = -1.f;
    uint32_t record = 0;
    bool same(const Clip& other) const { return id == other.id && time == other.time; }
};

struct Head {
    uint32_t handle = 0;
    uint32_t resourceIndex = 0;
    uint32_t ref = 0;
    world::Vec3 anchor;
    bool emerged = false;
    // The native creature update runs until the head has surfaced. It then owns nothing but death.
    bool native = true;
    bool sawSummon = false;
    float upFor = 0.f; // seconds since the head surfaced without its summoning clip
    float untilAttack = 0.f;
    uint32_t idleClip = 0;
    uint32_t summonClip = 0;
    uint32_t breathClip = 0;
    uint32_t projectile = UINT32_MAX;
    bool windingUp = false;
    world::Vec3 aimAt;
    Clip lastClip;
    float stillFor = 0.f; // seconds the clip time has not moved
    bool defeated = false;
};

std::array<Head, kAnchors.size()> heads;
PS2Runtime::RecompiledFunction moveActor = nullptr;
PS2Runtime::RecompiledFunction flushActors = nullptr;
PS2Runtime::RecompiledFunction creatureMessages = nullptr;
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
    const uint32_t engine = guest::read32(ram, drakan_region::worldGlobals().contextPtr);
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

// Layer 0 of the actor's model: clip id and time (model = handle +0x50; record = *(model +0xe8) + s16 *(model +0xdc)
// * 0x80: +0x50 clip, +0x58 time).
Clip currentClip(const uint8_t* ram, uint32_t handle) {
    const uint32_t model = guest::readHeap32(ram, handle + 0x50u);
    const uint32_t layers = guest::readHeap32(ram, model + 0xdcu), records = guest::readHeap32(ram, model + 0xe8u);
    if (!guest::isHeapPtr(layers, 2) || !guest::isHeapPtr(records, 0x80))
        return {};
    const uint32_t record =
        records + static_cast<uint32_t>(static_cast<int16_t>(guest::readHeap16(ram, layers))) * 0x80u;
    if (!guest::isHeapPtr(record, 0x5c))
        return {};
    return {guest::readHeap32(ram, record + 0x50u), guest::readF(ram, record + 0x58u), record};
}

bool visible(const uint8_t* ram, uint32_t handle) {
    return (guest::readHeap32(ram, handle + world::handle::kRefTag) & (kVisible | kPendingRemoval)) == kVisible;
}

void restoreUnitScale(uint8_t* ram, uint32_t handle) {
    for (uint32_t i = 0; i < 3; ++i)
        guest::writeF(ram, handle + kActorInverseScale + 4 * i, 1.f);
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
    if (world::readSnapshot(memory, drakan_region::worldGlobals(), reader, snapshot) != world::ReadStatus::Ok)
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
        const uint32_t clips = guest::readHeap32(event.rdram, values + 4 * kBreathClipsField);
        auto& head = heads[i];
        head = {.handle = actor->handle,
                .resourceIndex = actor->resourceIndex,
                .ref = actor->ref,
                .anchor = anchor,
                .untilAttack = 2.5f + static_cast<float>(i),
                .idleClip = guest::readHeap32(event.rdram, values + 4 * kIdleClipField),
                .summonClip = guest::readHeap32(event.rdram, values + 4 * kSummonClipField)};
        if (clips >> 16)
            head.breathClip = guest::readHeap32(event.rdram, values + 4 * (clips & 0xffffu));
        head.projectile = g_projectiles[i] ? projectileIndex(event.rdram, g_projectiles[i]) : UINT32_MAX;
        // Saves made with the 0.27-scale packs keep 1/0.27 here. The engine rebuilt the matrix with it every frame,
        // so the heads shrank to a stub at the portal between the runtime's corrections.
        restoreUnitScale(event.rdram, actor->handle);
        std::fprintf(stderr, "[rift-boss] found head %zu at %x, projectile index %u\n", i, head.handle,
                     head.projectile);
    }
}

template <class Actor>
bool tracked(const uint8_t* ram, const Actor& actor) {
    return actor.handle && guest::readHeap32(ram, actor.handle) == drakan_region::worldGlobals().handleVtable &&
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

// Engine convention: yaw = atan2(m[2], m[0]); yaw 0 faces -z.
std::array<float, 9> yawMatrix(float yaw) {
    const float c = std::cos(yaw), s = std::sin(yaw);
    return {c, 0.f, s, 0.f, 1.f, 0.f, -s, 0.f, c};
}

float wrapAngle(float a) {
    constexpr float pi = std::numbers::pi_v<float>;
    a = std::fmod(a + pi, 2.f * pi);
    return (a < 0.f ? a + 2.f * pi : a) - pi;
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

// The Giant controller's update walks, turns and path-finds; the heads have no use for any of it. Left running, it
// carried each head along the path it had saved at the old altar height and turned it, and the actor stayed there
// until the end-of-update correction: collision and projectiles saw it there, and the picture showed it turning.
// Once a head has surfaced, the runtime owns its transform, animation and attacks. The update runs again for a dead
// head, which plays its death and sends the death message.
void creatureMessage(uint8_t* ram, R5900Context* ctx, PS2Runtime* runtime) {
    if (ctx->pc == kCreatureMessages && getRegU32(ctx, 5) == kUpdateMessage) {
        const uint32_t actor = getRegU32(ctx, 4);
        const auto head = std::ranges::find(heads, actor, &Head::handle);
        if (head != heads.end() && !head->native && !head->defeated && tracked(ram, *head)) {
            const uint32_t data = creatureData(ram, actor);
            if (data && hasHealth(ram, data)) {
                SET_GPR_U32(ctx, 2, 0);
                ctx->pc = getRegU32(ctx, 31);
                return;
            }
        }
    }
    creatureMessages(ram, ctx, runtime);
}

void moveHead(uint8_t* ram, R5900Context* ctx, PS2Runtime* runtime) {
    if (ctx->pc == kMoveActor) {
        const uint32_t actor = getRegU32(ctx, 4);
        const uint32_t delta = getRegU32(ctx, 5);
        const auto head = std::ranges::find(heads, actor, &Head::handle);
        if (head != heads.end() && guest::isHeapPtr(delta, sizeof(world::Vec3)) && tracked(ram, *head)) {
            // Keep the neck base on the portal: the death clip's root motion would move the whole actor.
            guest::write(ram, delta, correction(ram, *head));
        }
    }
    moveActor(ram, ctx, runtime);
}

void restoreCell(uint8_t* ram, R5900Context& ctx, PS2Runtime& runtime, const Head& head, uint32_t stack) {
    constexpr uint32_t kWorld = 0x31cu, kCellCount = 0x10u, kWorldVtable = 0x24b4u;
    constexpr uint32_t kLookupThis = 0x68u, kLookup = 0x6cu, kRefileThis = 0x88u, kRefile = 0x8cu;
    const uint32_t engine = guest::read32(ram, drakan_region::worldGlobals().contextPtr);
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

drakan_input::GuestCall playClip(uint32_t data, uint32_t clip) {
    return drakan_input::GuestCall(kPlayAnimation)
        .arg(data)
        .arg(clip)
        .arg(0)
        .arg(0)
        .arg(0)
        .argf(-1.f)
        .argf(-1.f)
        .argf(1.f);
}

// Starts the wind-up (the breath clip) or, 1.25 s later, launches the head's projectile at where Arokh was.
void startOrReleaseBreath(uint8_t* ram, R5900Context& ctx, PS2Runtime& runtime, Head& head, uint32_t data,
                          const world::Vec3& mouth, const world::Vec3& player, uint32_t stack,
                          std::vector<drakan_input::GuestCall>& calls) {
    using drakan_input::GuestCall;
    if (!head.windingUp) {
        head.windingUp = true;
        head.untilAttack = 1.25f;
        head.aimAt = {player.x, player.y + 800.f, player.z};
        calls.push_back(playClip(data, head.breathClip));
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
    std::fprintf(stderr, "[rift-boss] head %x breathes at Arokh (%.0f away)\n", head.handle,
                 world::distance(mouth, player));
    calls.push_back(GuestCall(kLaunchProjectile)
                        .arg(cooldown)
                        .arg(head.projectile)
                        .arg(transform)
                        .arg(direction)
                        .arg(head.handle)
                        .arg(0)
                        .argf(0.f));
}

void offerEndingIfCounterGone(uint8_t* ram, PS2Runtime& runtime, uint32_t engine,
                              std::vector<drakan_input::GuestCall>& calls) {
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
    calls.push_back(drakan_input::GuestCall(send)
                        .arg(manager + adjust)
                        .arg(0)
                        .arg(endingTimer.handle)
                        .arg(kOnPayload)
                        .arg(2)
                        .arg(1));
}

void finishActorUpdates(uint8_t* ram, R5900Context* ctx, PS2Runtime* runtime) {
    if (ctx->pc == kFlushActors && getRegU32(ctx, 31) == kWorldUpdateFlushReturn &&
        !std::exchange(resumingActorFlush, false) && !drakan_lifecycle::transitionActive() &&
        std::ranges::any_of(heads, [](const Head& head) { return head.handle != 0; })) {
        const uint32_t stack = getRegU32(ctx, 29) - 0x80u;
        const uint32_t scratch = stack + 0x20u;
        const uint32_t engine = guest::read32(ram, drakan_region::worldGlobals().contextPtr);
        const uint32_t player = guest::readHeap32(ram, engine + drakan_layout::engine::kControlledActor);
        const auto playerPos = guest::read<world::Vec3>(ram, player + world::handle::kPos);
#ifdef PS2X_HAVE_DRAKAN_SETTINGS
        const auto coop = drakan_netplay::coopLink();
        const bool ownsFight = !coop.active || coop.host;
#else
        const bool ownsFight = true;
#endif
        const bool fight = ownsFight && player && !guest::read32(ram, drakan_input::quickslot::kScriptedFlag) &&
                           guest::readHeap32(ram, player + kActorCell) == kRiftChamberCell;
        const float dt =
            std::clamp(guest::readF(ram, drakan_region::guestAddress(drakan_layout::kWorldDt)), 0.f, 0.05f);
        std::vector<drakan_input::GuestCall> calls;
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
            const Clip clip = currentClip(ram, head.handle);
            if (head.native) {
                // Surfacing: the native update plays the summoning clip. Take over once it is done, or once the head
                // has been up for a moment without it (a head that was already up when the save loaded; its flags
                // and clip are not always restored yet when the level-load scan runs).
                head.sawSummon |= clip.id == head.summonClip;
                head.upFor = head.sawSummon ? 0.f : head.upFor + dt;
                if (head.sawSummon ? clip.id != head.summonClip || clip.time < head.lastClip.time : head.upFor > 0.25f)
                    head.native = false;
            }
            const bool alive = data && !head.defeated;

            // Transform: the neck base on the portal, unit scale, upright, turned toward Arokh at a steady rate.
            const auto current = guest::read<std::array<float, 9>>(ram, head.handle + world::handle::kRot);
            float yaw = std::atan2(current[2], current[0]);
            if (alive && !head.native && fight && !head.windingUp && dt > 0.f) {
                const float want = std::atan2(-(playerPos.x - head.anchor.x), -(playerPos.z - head.anchor.z));
                const float turn = wrapAngle(want - yaw);
                yaw += std::clamp(turn, -kTurnRate * dt, kTurnRate * dt);
            }
            const auto rotation = yawMatrix(yaw);
            const auto delta = correction(ram, head);
            const bool moved = std::abs(delta.x) >= 1.f || std::abs(delta.y) >= 1.f || std::abs(delta.z) >= 1.f;
            const bool turned =
                !std::ranges::equal(rotation, current, [](float a, float b) { return std::abs(a - b) < 1e-5f; });
            if (guest::readF(ram, head.handle + kActorInverseScale) != 1.f)
                restoreUnitScale(ram, head.handle);
            if (moved || turned || guest::readHeap32(ram, head.handle + kActorCell) == kNoCell) {
                // The move call updates the spatial lists and bounds for the new position and pose.
                const uint32_t pose = scratch + 0x10u;
                guest::write(ram, pose + sizeof(world::Vec3), rotation);
                guest::write(ram, scratch, delta);
                drakan_guest::callImmediate(ram, *ctx, *runtime,
                                            drakan_input::GuestCall(kMoveActor).arg(head.handle).arg(scratch).arg(pose),
                                            {.original = moveActor, .stack = stack});
                if (guest::readHeap32(ram, head.handle + kActorCell) == kNoCell)
                    restoreCell(ram, *ctx, *runtime, head, stack);
            }
            if (!alive || head.native) {
                head.lastClip = clip;
                continue;
            }
            const auto aim = headAim(ram, head, rotation);
            guest::write(ram, head.handle + kActorSphereCenter, aim);

            // The breath and hit clips loop. Once one has played through (or a clip has stopped), go back to the
            // looping idle; the native update did that before it was turned off.
            // The flush can run more than once a frame, so a clip only counts as stopped after its time has stood
            // still for a while.
            head.stillFor = clip.same(head.lastClip) ? head.stillFor + dt : 0.f;
            const bool finished =
                clip.id == head.lastClip.id && (clip.time < head.lastClip.time || head.stillFor > 0.5f);
            head.lastClip = clip;
            const bool inRange = fight && head.breathClip && head.projectile != UINT32_MAX &&
                                 world::distance(playerPos, aim) <= kAttackRange;
            if (inRange) {
                head.untilAttack -= dt;
                if (!attacker && head.untilAttack <= 0.f) {
                    attacker = &head;
                    attackerData = data;
                    mouth = aim;
                    continue;
                }
            } else if (head.windingUp) {
                head.windingUp = false;
                head.untilAttack = 3.f;
            }
            if (!head.windingUp && finished && head.idleClip && clip.id != head.idleClip) {
                calls.push_back(playClip(data, head.idleClip));
                head.lastClip = {};
            }
        }
        if (attacker)
            startOrReleaseBreath(ram, *ctx, *runtime, *attacker, attackerData, mouth, playerPos, stack, calls);
        if (ownsFight)
            offerEndingIfCounterGone(ram, *runtime, engine, calls);
        if (!calls.empty()) {
            resumingActorFlush = true;
            drakan_guest::runCurrentSequence(ram, *ctx, *runtime, calls, stack);
            return;
        }
    }
    flushActors(ram, ctx, runtime);
}

} // namespace

std::array<uint32_t, 4> targetableHeads(const uint8_t* ram) {
    std::array<uint32_t, kAnchors.size()> result{};
    for (size_t i = 0; i < heads.size(); ++i) {
        const auto& head = heads[i];
        if (tracked(ram, head) && visible(ram, head.handle) &&
            guest::readHeap32(ram, head.handle + kActorCell) != kNoCell &&
            hasHealth(ram, creatureData(ram, head.handle)))
            result[i] = head.handle;
    }
    return result;
}

void setProjectiles(uint32_t chaos, uint32_t guided, uint32_t rapido) {
    g_projectiles = {chaos, chaos, guided, rapido};
}

void install(PS2Runtime& runtime) {
    if (!drakan_region::supports(drakan_region::Feature::OotfEncounters) || !runtime.hasFunction(kMoveActor) ||
        !runtime.hasFunction(kFlushActors) || !runtime.hasFunction(kPlayAnimation) ||
        !runtime.hasFunction(kAimTransform) || !runtime.hasFunction(kLaunchProjectile) ||
        !runtime.hasFunction(kCreatureMessages))
        return;
    moveActor = runtime.lookupFunction(kMoveActor);
    flushActors = runtime.lookupFunction(kFlushActors);
    creatureMessages = runtime.lookupFunction(kCreatureMessages);
    runtime.replaceFunction(kMoveActor, moveHead);
    runtime.replaceFunction(kFlushActors, finishActorUpdates);
    runtime.replaceFunction(kCreatureMessages, creatureMessage);
    using drakan_lifecycle::Kind;
    drakan_lifecycle::subscribe(Kind::BeforeLevelLoad, [](const auto&) { heads = {}; });
    drakan_lifecycle::subscribe(Kind::AfterLevelLoad, findHeads);
    drakan_lifecycle::subscribe(Kind::AfterSaveRestore, findHeads);
}

} // namespace drakan_rift_boss
