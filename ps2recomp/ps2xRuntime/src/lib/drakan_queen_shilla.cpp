#include "drakan_queen_shilla.h"

#include "drakan_game.h"
#include "drakan_guest_call.h"
#include "drakan_guest_layout.h"
#include "drakan_lifecycle.h"
#include "drakan_region.h"
#include "runtime/guest_access.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>

namespace drakan_queen_shilla {
namespace {

using drakan_input::GuestCall;
using guest::readF;
using guest::readHeap16;
using guest::readHeap32;
using guest::writeHeap32;

constexpr uint32_t kFlierThink = 0x2a53c8u, kMoveActor = 0x17ea70u, kPlayAnimation = 0x2dc168u;
constexpr uint32_t kLand = 0x2a8a98u, kTakeOff = 0x2abc18u, kSetFlightMode = 0x2b2690u;
constexpr uint32_t kAimTransform = 0x13de88u, kLaunchProjectile = 0x49e638u;
constexpr uint32_t kFireball = 0x30000u | 12031u; // Volcanic's RESOURES.ODB: Orc Fireball 01
constexpr uint32_t kFlightIdle = 1u;
constexpr uint32_t kActor = 0x23cu, kTarget = 0x244u, kHealth = 0x24cu, kFlags = 0x288u;
constexpr uint32_t kHome = 0x30cu, kPosition = world::handle::kPos;
constexpr uint32_t kStrikeActive = 1u, kStrikeArmed = 4u;
constexpr uint32_t kPhysicalAttack = kStrikeActive | kStrikeArmed;
constexpr float kBridgeFloor = 160000.f, kFlightHeight = 4300.f;
constexpr float kDeckMinZ = 402000.f, kDeckMaxZ = 433000.f;
constexpr char kLevel[] = "OotF 11 - Volcanic";

enum class Phase { Flying, Cast, Approach, Dive, Grounded, Takeoff };
enum class ClipField : uint32_t { Hover = 70, Cast = 87 };

// The converter emits these clips in order in the Queen's animation bank.
enum class QueenClip : uint32_t { Spell = 0, Bounce = 1, Drop = 2, Spin = 3, BellyCharge = 9 };

struct Point {
    float x, y, z;
};

struct Encounter {
    uint32_t flier = 0;
    Phase phase = Phase::Flying;
    float seconds = 0.f;
    float approachTime = 0.f;
    Point from = {}, landing = {};
    bool impact = false;
    bool castReleased = false;
    bool groundStrike = false;
    float chargeTime = 0.f;
};

Encounter g_fight;
PS2Runtime::RecompiledFunction g_original = nullptr;
PS2Runtime::RecompiledFunction g_originalTakeoff = nullptr;

Point point(const uint8_t* ram, uint32_t address) {
    return guest::read<Point>(ram, address);
}

float horizontalDistance(Point a, Point b) {
    return std::hypot(a.x - b.x, a.z - b.z);
}

bool onBridge(Point p) {
    return p.x >= 270000.f && p.x <= 278000.f && p.z >= kDeckMinZ && p.z <= kDeckMaxZ && p.y >= kBridgeFloor &&
           p.y < kBridgeFloor + 2200.f;
}

uint32_t target(const uint8_t* ram, uint32_t engine, uint32_t flier) {
    const uint32_t ref = readHeap16(ram, flier + kTarget);
    if (!ref || ref > readHeap32(ram, engine + world::ctx::kRegistryHighWater) + 1u)
        return 0;
    const uint32_t table = readHeap32(ram, engine + world::ctx::kRegistryTable);
    return readHeap32(ram, table + (ref - 1u) * 8u);
}

uint32_t fireballIndex(const uint8_t* ram, uint32_t engine) {
    const uint32_t db = readHeap32(ram, engine + world::ctx::kResourceDb);
    const uint32_t table = readHeap32(ram, db + 8u), count = readHeap32(ram, db + 0x10u);
    if (count > 0x20000u || !guest::isHeapPtr(table, (count + 1u) * 0x24u))
        return ~0u;
    for (uint32_t i = 0; i <= count; ++i)
        if (readHeap32(ram, table + i * 0x24u) == kFireball && readHeap32(ram, table + i * 0x24u + 8u) == 0x10008u)
            return i;
    return ~0u;
}

bool isQueen(const uint8_t* ram, uint32_t engine, uint32_t flier) {
    if (!guest::isHeapPtr(flier, kHome + sizeof(Point)))
        return false;
    // The native controller preserves the placed home across a save restore. Match the arena's object instead of
    // the converted resource number, which changes as the pack adds classes.
    const Point home = point(ram, flier + kHome);
    return std::abs(home.x - 247617.34f) < 1.f && std::abs(home.y - 160448.75f) < 1.f && home.z == 431104.f &&
           guest::isHeapPtr(engine, world::ctx::kLevelName + sizeof(kLevel)) &&
           std::memcmp(ram + engine + world::ctx::kLevelName, kLevel, sizeof(kLevel)) == 0 &&
           drakan_game::current() == drakan_game::Game::Ootf;
}

bool think(uint8_t* ram, R5900Context& c, PS2Runtime& rt) {
    const uint32_t engine = readHeap32(ram, drakan_layout::kEngineContextPtr);
    const uint32_t flier = getRegU32(&c, 4);
    if (drakan_lifecycle::transitionActive() || !isQueen(ram, engine, flier) ||
        static_cast<int32_t>(readHeap32(ram, flier + kHealth)) <= 0)
        return false;

    const uint32_t actor = readHeap32(ram, flier + kActor);
    const uint32_t player = readHeap32(ram, engine + drakan_layout::engine::kControlledActor);
    if (!guest::isHeapPtr(actor, kPosition + sizeof(Point)) || !guest::isHeapPtr(player, kPosition + sizeof(Point)))
        return false;
    const Point rynn = point(ram, player + kPosition);
    const Point queen = point(ram, actor + kPosition);
    const float dt = std::clamp(readF(ram, engine + 0x24u), 0.f, 0.05f);
    if (dt <= 0.f)
        return false;

    const uint32_t stack = getRegU32(&c, 29) - 0x80u;
    const uint32_t scratch = stack + 0x20u;
    const uint32_t direction = scratch + 0x30u;
    const uint32_t cooldown = direction + 0x10u;
    std::vector<GuestCall> motions;
    const auto call = [&](const GuestCall& args) {
        return drakan_guest::callImmediate(ram, c, rt, args, {.stack = stack});
    };
    const auto clipAt = [&](ClipField field) {
        const uint32_t properties = readHeap32(ram, actor + 0x54u);
        const uint32_t vt = readHeap32(ram, properties + 8u);
        const int16_t adjust = static_cast<int16_t>(readHeap16(ram, vt + 0x18u));
        const auto value = call(
            GuestCall(readHeap32(ram, vt + 0x1cu)).arg(properties + adjust).arg(static_cast<uint32_t>(field)).arg(~0u));
        return value ? readHeap32(ram, *value) : 0u;
    };
    const auto playClip = [&](uint32_t clip) {
        if (clip && clip != ~0u)
            motions.push_back(
                GuestCall(kPlayAnimation).arg(flier).arg(clip).arg(0).arg(0).arg(0).argf(-1.f).argf(-1.f).argf(1.f));
    };
    const auto play = [&](ClipField field) { playClip(clipAt(field)); };
    const auto playQueen = [&](QueenClip clip) {
        const uint32_t base = clipAt(ClipField::Cast);
        if (base && base != ~0u)
            playClip(base + static_cast<uint32_t>(clip));
    };
    const auto moveBy = [&](Point delta, bool facePlayer) {
        guest::write(ram, scratch, delta);
        uint32_t pose = 0;
        if (facePlayer && horizontalDistance(queen, rynn) > 1.f) {
            const float yaw = std::atan2(queen.x - rynn.x, queen.z - rynn.z);
            const float x = std::sin(yaw), z = std::cos(yaw);
            const std::array<float, 9> rotation = {z, 0.f, x, 0.f, 1.f, 0.f, -x, 0.f, z};
            pose = scratch + sizeof(Point);
            guest::write(ram, pose + sizeof(Point), rotation);
        }
        call(GuestCall(kMoveActor).arg(actor).arg(scratch).arg(pose));
    };
    const auto move = [&](Point goal, float t, bool facePlayer = true) {
        t = std::min(t, 1.f);
        const Point step = {std::lerp(g_fight.from.x, goal.x, t) - queen.x,
                            std::lerp(g_fight.from.y, goal.y, t) - queen.y,
                            std::lerp(g_fight.from.z, goal.z, t) - queen.z};
        moveBy(step, facePlayer);
    };
    const auto armStrike = [&] {
        writeHeap32(ram, flier + kFlags, readHeap32(ram, flier + kFlags) | kPhysicalAttack);
        g_fight.impact = true;
    };
    const auto enter = [](Phase phase, Point position) {
        g_fight.phase = phase;
        g_fight.seconds = 0.f;
        g_fight.from = position;
    };
    const auto approach = [&] {
        constexpr float lead = 420.f;
        g_fight.landing = {std::clamp(rynn.x - lead * readF(ram, player + 0x28u), 273000.f, 275900.f),
                           kBridgeFloor + 440.f,
                           std::clamp(rynn.z - lead * readF(ram, player + 0x40u), kDeckMinZ, kDeckMaxZ)};
        g_fight.approachTime = std::clamp(horizontalDistance(queen, g_fight.landing) / 6200.f, 0.85f, 3.f);
        enter(Phase::Approach, queen);
        playQueen(QueenClip::Spin);
    };

    g_fight.seconds += dt;
    if (g_fight.phase == Phase::Flying) {
        if (g_fight.seconds < 2.4f || !onBridge(rynn) || horizontalDistance(queen, rynn) > 23000.f ||
            target(ram, engine, flier) != player)
            return false;
        g_fight.flier = flier;
        g_fight.castReleased = false;
        enter(Phase::Cast, queen);
        playQueen(QueenClip::Spell);
    }

    // The class's movement tick runs separately. Keep it from carrying the previous flight's velocity into the dive.
    guest::write(ram, flier + 0xacu, Point{});
    guest::write(ram, flier + 0xdcu, Point{});
    if (g_fight.impact) {
        writeHeap32(ram, flier + kFlags, readHeap32(ram, flier + kFlags) & ~kPhysicalAttack);
        g_fight.impact = false;
    }
    switch (g_fight.phase) {
        case Phase::Cast:
            move({g_fight.from.x, std::max(g_fight.from.y, kBridgeFloor + kFlightHeight), g_fight.from.z},
                 g_fight.seconds / 0.45f);
            if (!g_fight.castReleased && g_fight.seconds >= 0.55f) {
                g_fight.castReleased = true;
                const uint32_t weapon = fireballIndex(ram, engine);
                const float range = horizontalDistance(queen, rynn);
                if (weapon != ~0u && onBridge(rynn) && range <= 23000.f) {
                    const float offset = std::min(0.4f, 850.f / std::max(range, 1.f));
                    const Point origin = {std::lerp(queen.x, rynn.x, offset), queen.y + 700.f,
                                          std::lerp(queen.z, rynn.z, offset)};
                    guest::write(ram, scratch, origin);
                    guest::write(ram, direction,
                                 Point{rynn.x - origin.x, rynn.y + 450.f - origin.y, rynn.z - origin.z});
                    call(GuestCall(kAimTransform).arg(scratch).arg(direction).arg(2).arg(1).arg(1).arg(0).arg(0));
                    guest::write(ram, direction, Point{});
                    writeHeap32(ram, cooldown, 0);
                    writeHeap32(ram, cooldown + 4u, 0);
                    writeHeap32(ram, cooldown + 8u, 0);
                    motions.push_back(GuestCall(kLaunchProjectile)
                                          .arg(cooldown)
                                          .arg(weapon)
                                          .arg(scratch)
                                          .arg(direction)
                                          .arg(actor)
                                          .arg(0)
                                          .argf(0.f));
                }
            }
            if (g_fight.seconds >= 1.25f) {
                if (onBridge(rynn))
                    approach();
                else
                    enter(Phase::Flying, queen);
            }
            break;
        case Phase::Approach: {
            const Point above = {g_fight.landing.x, kBridgeFloor + kFlightHeight, g_fight.landing.z};
            move(above, g_fight.seconds / g_fight.approachTime);
            if (g_fight.seconds >= g_fight.approachTime) {
                enter(Phase::Dive, above);
                playQueen(QueenClip::Drop);
            }
            break;
        }
        case Phase::Dive:
            move(g_fight.landing, g_fight.seconds / 0.72f);
            if (g_fight.seconds >= 0.72f) {
                motions.push_back(GuestCall(kLand).arg(flier).arg(1));
                playQueen(QueenClip::Bounce);
                // The native collision pass uses the Queen's physical attack damage and consumes the hit on contact.
                armStrike();
                g_fight.groundStrike = false;
                g_fight.chargeTime = 0.f;
                enter(Phase::Grounded, g_fight.landing);
            }
            break;
        case Phase::Grounded:
            if (g_fight.seconds >= 4.8f) {
                motions.push_back(GuestCall(kTakeOff).arg(flier));
                enter(Phase::Takeoff, queen);
            } else if (g_fight.seconds >= 1.f && onBridge(rynn)) {
                const float range = horizontalDistance(queen, rynn);
                if (!g_fight.groundStrike && !g_fight.chargeTime && range <= 2400.f) {
                    g_fight.chargeTime = g_fight.seconds + 0.55f;
                    playQueen(QueenClip::BellyCharge);
                }
                float speed = 1500.f;
                if (!g_fight.groundStrike && g_fight.chargeTime && g_fight.seconds >= g_fight.chargeTime) {
                    armStrike();
                    g_fight.groundStrike = true;
                    speed = 3600.f;
                }
                const float step = std::clamp(range - 900.f, 0.f, speed * dt) / std::max(1.f, range);
                const Point next = {std::clamp(std::lerp(queen.x, rynn.x, step), 273000.f, 275900.f), queen.y,
                                    std::clamp(std::lerp(queen.z, rynn.z, step), kDeckMinZ, kDeckMaxZ)};
                moveBy({next.x - queen.x, 0.f, next.z - queen.z}, true);
            }
            break;
        case Phase::Takeoff: {
            const Point above = {g_fight.from.x, kBridgeFloor + kFlightHeight, g_fight.from.z};
            move(above, g_fight.seconds / 0.9f, false);
            if (g_fight.seconds >= 0.9f) {
                call(GuestCall(kSetFlightMode).arg(flier).arg(kFlightIdle));
                play(ClipField::Hover);
                enter(Phase::Flying, above);
            }
            break;
        }
        case Phase::Flying:
            break;
    }
    c.pc = getRegU32(&c, 31);
    // Starting a native clip can stream its data. Keep the transitions on the guest thread so they can wait.
    drakan_guest::runCurrentSequence(ram, c, rt, motions, stack);
    return true;
}

void update(uint8_t* ram, R5900Context* c, PS2Runtime* rt) {
    if (c->pc == kFlierThink && think(ram, *c, *rt))
        return;
    g_original(ram, c, rt);
}

void takeoff(uint8_t* ram, R5900Context* c, PS2Runtime* rt) {
    const uint32_t flier = getRegU32(c, 4);
    // The stock flier tries to take off immediately when hit on the ground. Keep the recovery window open.
    if (c->pc == kTakeOff && flier == g_fight.flier && g_fight.phase == Phase::Grounded &&
        static_cast<int32_t>(readHeap32(ram, flier + kHealth)) > 0) {
        c->pc = getRegU32(c, 31);
        return;
    }
    g_originalTakeoff(ram, c, rt);
}

} // namespace

void install(PS2Runtime& runtime) {
    if (!drakan_region::build().identityAddresses || !runtime.hasFunction(kFlierThink) ||
        !runtime.hasFunction(kTakeOff))
        return;
    using drakan_lifecycle::Kind;
    drakan_lifecycle::subscribe(Kind::BeforeLevelLoad, [](const auto&) { g_fight = {}; });
    drakan_lifecycle::subscribe(Kind::BeforeSaveRestore, [](const auto&) { g_fight = {}; });
    g_original = runtime.lookupFunction(kFlierThink);
    g_originalTakeoff = runtime.lookupFunction(kTakeOff);
    runtime.replaceFunction(kFlierThink, &update);
    runtime.replaceFunction(kTakeOff, &takeoff);
}

} // namespace drakan_queen_shilla
