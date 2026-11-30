#include "drakan_dragon_flight.h"
#include "drakan_guest_layout.h"
#include "drakan_dragon_flight_policy.h"
#include "drakan_game.h"
#include "drakan_lifecycle.h"
#include "drakan_region.h"
#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace drakan_dragon_flight {
namespace {
using Fn = PS2Runtime::RecompiledFunction;
// 0x372d38 (cell, from, delta, hit out, hit object out, polygons, terrain triangle out, ...): world ray, 1 on a hit.
constexpr uint32_t kWorldRay = 0x372d38u;
constexpr uint32_t kLookAheadBegin = 0x274250u, kLookAheadEnd = 0x274710u; // the dragon's look-ahead (the caller)
constexpr uint32_t kWorldBox = 0xb8u; // object + 0xb8: its world box (minimum corner, three scaled edges)
constexpr uint32_t kDragonAi = 0x267cf0u;
constexpr uint32_t kGroundedUpdate = 0x274c18u;
constexpr uint32_t kDragonFlags = 0x590u, kNoFly = 0x1u, kExplicitCall = 0x4u, kApproachTimeout = 0x8e0u;
constexpr uint32_t kVerticalInput = 0x50cu, kClimb = 0x1u;
constexpr uint32_t kWorld = 0x31cu, kActorLayer = 0x7cu;
constexpr uint32_t kLayerTable = 0x8u, kLayerCount = 0x10u, kLayerStride = 0x164u, kLayerId = 0x4u;
Fn g_origRay = nullptr, g_origAi = nullptr, g_origGroundedUpdate = nullptr;
uint32_t g_extendedCall = 0;
bool g_alwarren = false;
bool g_trace = false;
std::atomic<int> g_lines{0}, g_dropped{0};
int g_limit = 400;

struct Ram {
    uint8_t* data;
    static bool ok(uint32_t a, uint32_t n = 4) {
        a &= 0x1fffffffu;
        return a >= 0x100000u && a < PS2_RAM_SIZE && n <= PS2_RAM_SIZE - a;
    }
    uint32_t u32(uint32_t a) const {
        uint32_t v = 0;
        if (ok(a))
            std::memcpy(&v, data + (a & 0x1fffffffu), 4);
        return v;
    }
    float f32(uint32_t a) const {
        const uint32_t b = u32(a);
        float v;
        std::memcpy(&v, &b, 4);
        return v;
    }
};

uint32_t actorData(const Ram& ram, uint32_t actor) {
    return ram.u32(ram.u32(actor + 0xfcu) + 0x10u);
}

void dragonAiEntry(uint8_t* rdram, R5900Context* c, PS2Runtime* rt) {
    const Ram ram{rdram};
    const uint32_t dragon = getRegU32(c, 4);
    const bool calling = (ram.u32(dragon + kDragonFlags) & kExplicitCall) != 0;
    if (!calling && g_extendedCall == dragon)
        g_extendedCall = 0;
    if (calling && g_extendedCall != dragon && ram.u32(dragon + 0x98u) == 13u &&
        drakan_game::current() == drakan_game::Game::Ootf) {
        const uint32_t context = ram.u32(drakan_layout::kEngineContextPtr);
        const uint32_t rynn = ram.u32(context + drakan_layout::engine::kControlledActor);
        const uint32_t ref = ram.u32(actorData(ram, rynn) + 0x4d8u) & 0xffffu;
        const uint32_t table = ram.u32(context + 0x7cu);
        const uint32_t handle = ram.u32(dragon + 0x80u);
        if (Ram::ok(handle, 0x20u) && rynn != handle && ref && ref <= ram.u32(context + 0x84u) &&
            Ram::ok(table, ref * 8u) && ram.u32(table + (ref - 1) * 8u) == handle) {
            const float remaining = ram.f32(dragon + kApproachTimeout);
            const float dx = ram.f32(handle + 0x14u) - ram.f32(rynn + 0x14u);
            const float dz = ram.f32(handle + 0x1cu) - ram.f32(rynn + 0x1cu);
            if (const float extra = callTimeExtension(remaining, dx, dz);
                extra > 0.0f && Ram::ok(dragon + kApproachTimeout)) {
                const float timeout = remaining + extra;
                std::memcpy(rdram + ((dragon + kApproachTimeout) & 0x1fffffffu), &timeout, sizeof(timeout));
                g_extendedCall = dragon;
                std::fprintf(stderr, "[dragon-call] Extended distant approach by %.1f seconds (%.0f units)\n",
                             static_cast<double>(extra), static_cast<double>(std::hypot(dx, dz)));
            }
        }
    }
    g_origAi(rdram, c, rt);
}

uint32_t terrainLayerId(const Ram& ram, uint32_t engine, uint32_t actor) {
    const uint32_t world = ram.u32(engine + kWorld);
    const uint32_t index = ram.u32(actor + kActorLayer);
    const uint32_t count = ram.u32(world + kLayerCount);
    const uint32_t layers = ram.u32(world + kLayerTable);
    if (index >= count || count > 0x4000u || !Ram::ok(layers, count * kLayerStride))
        return 0;
    return ram.u32(layers + index * kLayerStride + kLayerId);
}

void groundedUpdateEntry(uint8_t* rdram, R5900Context* c, PS2Runtime* rt) {
    if (g_alwarren) {
        const Ram ram{rdram};
        const uint32_t dragon = getRegU32(c, 4);
        const uint32_t flags = ram.u32(dragon + kDragonFlags);
        const uint32_t handle = ram.u32(dragon + 0x80u);
        const uint32_t engine = ram.u32(drakan_layout::kEngineContextPtr);
        if ((flags & kNoFly) && Ram::ok(handle, kActorLayer + 4) &&
            handle == ram.u32(engine + drakan_layout::engine::kControlledActor)) {
            const bool lowerCavern = onAlwarrenLowerCavernFloor(terrainLayerId(ram, engine, handle));
            const bool upperTakeoff =
                (ram.u32(dragon + kVerticalInput) & kClimb) &&
                onAlwarrenWaterfallLedge(ram.f32(handle + 0x14u), ram.f32(handle + 0x18u), ram.f32(handle + 0x1cu));
            if (lowerCavern || upperTakeoff) {
                // Detector 3063 grounds Arokh on the way out of the city. The next caverns have no detector
                // to restore flight, so use the floor layer to handle arrival and loaded saves.
                const uint32_t restored = flags & ~kNoFly;
                std::memcpy(rdram + ((dragon + kDragonFlags) & PS2_RAM_MASK), &restored, sizeof(restored));
                std::fprintf(stderr, "[dragon-flight] cleared the Alwarren %s takeoff restriction\n",
                             lowerCavern ? "lower cavern" : "waterfall");
            }
        }
    }
    g_origGroundedUpdate(rdram, c, rt);
}

void rayEntry(uint8_t* rdram, R5900Context* c, PS2Runtime* rt) {
    const uint32_t ra = getRegU32(c, 31);
    if (ra < drakan_region::guestAddress(kLookAheadBegin) || ra >= drakan_region::guestAddress(kLookAheadEnd)) {
        g_origRay(rdram, c, rt);
        return;
    }
    const Ram r{rdram};
    const uint32_t fromAt = getRegU32(c, 5), deltaAt = getRegU32(c, 6), hitAt = getRegU32(c, 7),
                   objAt = getRegU32(c, 8);
    const float from[3] = {r.f32(fromAt), r.f32(fromAt + 4), r.f32(fromAt + 8)};
    const float delta[3] = {r.f32(deltaAt), r.f32(deltaAt + 4), r.f32(deltaAt + 8)};
    g_origRay(rdram, c, rt);
    if (c->pc != ra) // preempted inside the ray (it waits on a semaphore): leave the result to the engine
        return;
    const bool hit = getRegU32(c, 2) != 0;
    const uint32_t obj = r.u32(objAt);
    float box[12] = {};
    if (obj && Ram::ok(obj + kWorldBox, 48))
        for (int k = 0; k < 12; ++k)
            box[k] = r.f32(obj + kWorldBox + 4u * static_cast<uint32_t>(k));
    const bool drop = dropLookAheadHit(hit, obj != 0, box, box + 3, from);
    if (drop) {
        SET_GPR_U32(c, 2, 0u);
        if (g_dropped.fetch_add(1) % 600 == 0)
            std::fprintf(stderr, "[dragon-ray] look-ahead starts inside object %x (at %.0f %.0f %.0f): hit ignored\n",
                         obj, static_cast<double>(r.f32(obj + 0x14)), static_cast<double>(r.f32(obj + 0x18)),
                         static_cast<double>(r.f32(obj + 0x1c)));
    }
    if (g_trace && g_lines.fetch_add(1) < g_limit)
        std::fprintf(
            stderr,
            "[dragon-ray] from %.0f %.0f %.0f delta %.0f %.0f %.0f -> %d hit %.0f %.0f %.0f object %x (at %.0f "
            "%.0f %.0f)%s\n",
            static_cast<double>(from[0]), static_cast<double>(from[1]), static_cast<double>(from[2]),
            static_cast<double>(delta[0]), static_cast<double>(delta[1]), static_cast<double>(delta[2]), hit ? 1 : 0,
            static_cast<double>(r.f32(hitAt)), static_cast<double>(r.f32(hitAt + 4)),
            static_cast<double>(r.f32(hitAt + 8)), obj, static_cast<double>(r.f32(obj + 0x14)),
            static_cast<double>(r.f32(obj + 0x18)), static_cast<double>(r.f32(obj + 0x1c)),
            drop ? " inside: ignored" : "");
}
} // namespace

void install(PS2Runtime& rt) {
    if (!drakan_region::build().identityAddresses)
        return;
    if (rt.hasFunction(kDragonAi)) {
        g_extendedCall = 0;
        g_origAi = rt.lookupFunction(kDragonAi);
        rt.replaceFunction(kDragonAi, &dragonAiEntry);
    }
    if (rt.hasFunction(kGroundedUpdate)) {
        g_alwarren = false;
        using drakan_lifecycle::Kind;
        drakan_lifecycle::subscribe(Kind::BeforeLevelLoad, [](const auto&) { g_alwarren = false; });
        drakan_lifecycle::subscribe(Kind::AfterLevelLoad, [](const auto& event) {
            g_alwarren =
                event.ok && event.level == "OotF 07 - Alwarren" && drakan_game::current() == drakan_game::Game::Ootf;
        });
        g_origGroundedUpdate = rt.lookupFunction(kGroundedUpdate);
        rt.replaceFunction(kGroundedUpdate, &groundedUpdateEntry);
    }
    if (!rt.hasFunction(drakan_region::guestAddress(kWorldRay)))
        return;
    const char* e = std::getenv("DRAKAN_DRAGON_RAY_TRACE");
    g_trace = e && *e && *e != '0';
    if (const char* n = std::getenv("DRAKAN_DRAGON_RAY_LINES"); n && *n)
        g_limit = std::atoi(n);
    g_origRay = rt.lookupFunction(drakan_region::guestAddress(kWorldRay));
    rt.replaceFunction(drakan_region::guestAddress(kWorldRay), &rayEntry);
}

} // namespace drakan_dragon_flight
