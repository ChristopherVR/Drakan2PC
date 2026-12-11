// Drakan: Order of the Flame Magic Crystals (drakan_crystals.h).
#include "drakan_crystals.h"
#include "drakan_combat_guest.h"
#include "drakan_guest_layout.h"
#include "drakan_crystals_policy.h"
#include "drakan_lifecycle.h"
#include "drakan_region.h"
#include "input/GuestInterface.h"
#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"
#include "runtime/guest_access.h"

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <vector>

namespace drakan_crystals {
namespace {

// The mana power-up's message handler (class 0x100ab, event 2 of its handler 392978): (item instance, message); for the
// use message it adds the class's Mana Boost to the player's mana. The item's actor handle is item + 0xc.
const uint32_t kUseHandler = drakan_region::guestAddress(0x392aa0u);
// Public spawn (docs/journal/2026-10-31/actor-spawn.md): (engine, owner, transform*, extra*, extraLen, resIndex).
const uint32_t kFactory = drakan_region::guestAddress(drakan_layout::fn::kSpawnActor),
               kContextPtr = drakan_region::guestAddress(drakan_layout::kEngineContextPtr);
constexpr uint32_t kRynnClass = 0x10009u;
constexpr uint32_t kFrame = 0x60u; // the trampoline's stack frame (transform at +0x10)

std::mutex g_mutex;
std::map<uint32_t, Crystal> g_table; // crystal resource id -> effect
bool g_enabled = false, g_log = true, g_trace = false;
PS2Runtime::RecompiledFunction g_origUse = nullptr;
PS2Runtime::RecompiledFunction g_origPlayerDamage = nullptr;
uint32_t g_slot1 = 0, g_slot2 = 0;

std::deque<uint32_t> g_pending; // effects (resource ids) to spawn at Rynn, one per use, guarded by g_mutex
std::atomic<int> g_logBudget{64};

struct Flight {
    float xform[12] = {};
    uint32_t idx = 0, owner = 0, savedSp = 0, savedRa = 0;
} g_flight;
struct CrystalCast {
    uint32_t effect, instance, caster;
};
std::vector<CrystalCast> g_casts; // EE thread only
std::atomic<uint32_t> g_result{0}, g_serial{0};
bool g_inFlight = false;
uint32_t g_inflightSerial = 0, g_inflightEffect = 0;
unsigned g_ticks = 0, g_postTick = 0;

void logf(const char* fmt, ...) {
    if (!g_log || g_logBudget.fetch_sub(1) <= 0)
        return;
    va_list ap;
    va_start(ap, fmt);
    std::fputs("[crystals] ", stderr);
    std::vfprintf(stderr, fmt, ap);
    std::fputc('\n', stderr);
    va_end(ap);
}

// This file follows pointer chains through objects that may not exist yet: pointers are accepted through KSEG
// too, and a null / low pointer reads 0 instead of low RAM (the strict guest accessors).
bool ramPtr(uint32_t p, uint32_t n = 4) {
    return guest::isHeapPtr(guest::phys(p), n);
}

// The resource record of an actor handle (world-model.md: handle +0x10 = u16 record index into ctx+0x320).
uint32_t recordOf(const uint8_t* ram, uint32_t handle) {
    const uint32_t ctx = guest::readHeap32(ram, kContextPtr);
    const uint32_t res = ramPtr(ctx) ? guest::readHeap32(ram, ctx + 0x320u) : 0;
    if (!ramPtr(handle, 0x14) || !ramPtr(res, 0x14))
        return 0;
    const uint16_t idx = guest::readHeap16(ram, handle + 0x10u);
    if (idx == 0xffffu || idx > guest::readHeap32(ram, res + 0x10u))
        return 0;
    const uint32_t rec = guest::readHeap32(ram, res + 8u) + idx * 0x24u;
    return ramPtr(rec, 0x24) ? rec : 0;
}

uint32_t findResourceIndex(const uint8_t* ram, uint32_t resId) {
    const uint32_t ctx = guest::readHeap32(ram, kContextPtr);
    const uint32_t res = ramPtr(ctx) ? guest::readHeap32(ram, ctx + 0x320u) : 0;
    if (!ramPtr(res, 0x14))
        return 0xffffffffu;
    const uint32_t table = guest::readHeap32(ram, res + 8u), count = guest::readHeap32(ram, res + 0x10u);
    if (!ramPtr(table) || count > 0x20000u)
        return 0xffffffffu;
    for (uint32_t i = 0; i <= count; ++i)
        if (guest::readHeap32(ram, table + i * 0x24u) == resId)
            return i;
    return 0xffffffffu;
}

void hookUse(uint8_t* ram, R5900Context* c, PS2Runtime* rt) {
    if (c->pc == kUseHandler && g_enabled) {
        const uint32_t item = getRegU32(c, 4), msg = getRegU32(c, 5);
        const uint32_t idPtr = guest::readHeap32(ram, msg + 4u);
        if (g_trace) {
            const uint32_t handle = guest::readHeap32(ram, item + 0xcu), rec = recordOf(ram, handle);
            logf("trace: item %x handle %x resource %x message %x id %x user %x", item, handle,
                 rec ? guest::readHeap32(ram, rec) : 0, msg, guest::readHeap16(ram, idPtr),
                 guest::readHeap32(ram, msg));
        }
        if (ramPtr(item, 0x10) && ramPtr(msg, 8) &&
            isUseMessage(guest::readHeap16(ram, idPtr), guest::readHeap32(ram, msg))) {
            const uint32_t handle = guest::readHeap32(ram, item + 0xcu), rec = recordOf(ram, handle);
            const uint32_t resId = rec ? guest::readHeap32(ram, rec) : 0;
            std::lock_guard<std::mutex> lock(g_mutex);
            const auto it = g_table.find(resId);
            if (it != g_table.end()) {
                if (g_pending.size() < 16)
                    g_pending.push_back(it->second.effect);
                logf("%s (resource %x) used: %s effect %x queued", it->second.name.c_str(), resId,
                     it->second.kind.c_str(), it->second.effect);
            }
        }
    }
    g_origUse(ram, c, rt);
}

uint32_t actorInstance(const uint8_t* ram, uint32_t handle) {
    return guest::readHeap32(ram, guest::readHeap32(ram, handle + 0xfcu) + 0x10u);
}

void hookPlayerDamage(uint8_t* ram, R5900Context* c, PS2Runtime* rt) {
    if (c->pc == drakan_region::guestAddress(drakan_combat_guest::kPlayerDamage) && !g_casts.empty()) {
        const uint32_t source = getRegU32(c, 6), victim = getRegU32(c, 4);
        const drakan_lifecycle::Event e{.rdram = ram};
        // A crystal spawns its effect directly. The native damage call names the effect as its source,
        // and the generator can pick the caster as a target.
        const auto cast = std::find_if(g_casts.begin(), g_casts.end(), [&](const CrystalCast& x) {
            return x.effect == source && x.caster == guest::readHeap32(ram, victim + 0x80u) &&
                   actorInstance(ram, x.caster) == victim && drakan_lifecycle::actorAlive(e, x.effect) &&
                   actorInstance(ram, x.effect) == x.instance;
        });
        if (cast != g_casts.end()) {
            SET_GPR_U32(c, 2, 2u); // native damage handler's ignored-hit result
            c->pc = getRegU32(c, 31);
            return;
        }
    }
    g_origPlayerDamage(ram, c, rt);
}

// The spawn takes six arguments and a posted guest call four, so the post lands on this host trampoline (the arena's
// way): stage 1 puts the transform on the dispatcher thread's stack and calls the spawn returning to stage 2.
void stage1(uint8_t* rdram, R5900Context* c, PS2Runtime*) {
    g_flight.savedSp = getRegU32(c, 29);
    g_flight.savedRa = getRegU32(c, 31);
    const uint32_t sp = g_flight.savedSp - kFrame, xf = sp + 0x10u;
    std::memcpy(rdram + (xf & PS2_RAM_MASK), g_flight.xform, sizeof g_flight.xform);
    SET_GPR_U32(c, 29, sp);
    SET_GPR_U32(c, 4, guest::readHeap32(rdram, kContextPtr));
    SET_GPR_U32(c, 5, g_flight.owner);
    SET_GPR_U32(c, 6, xf);
    SET_GPR_U32(c, 7, 0u);
    SET_GPR_U32(c, 8, 0u);
    SET_GPR_U32(c, 9, g_flight.idx);
    SET_GPR_U32(c, 31, g_slot2);
    c->pc = kFactory;
}

void stage2(uint8_t* ram, R5900Context* c, PS2Runtime*) {
    const uint32_t result = getRegU32(c, 2);
    if (result && g_origPlayerDamage) {
        const drakan_lifecycle::Event e{.rdram = ram};
        std::erase_if(g_casts, [&](const CrystalCast& cast) {
            return cast.effect == result || !drakan_lifecycle::actorAlive(e, cast.effect);
        });
        if (const auto instance = actorInstance(ram, result))
            g_casts.push_back({result, instance, g_flight.owner});
    }
    g_result.store(result);
    g_serial.fetch_add(1);
    SET_GPR_U32(c, 29, g_flight.savedSp);
    SET_GPR_U32(c, 31, g_flight.savedRa);
    c->pc = g_flight.savedRa;
}

} // namespace

void selectUseMotion(uint8_t* ram, R5900Context& c) {
    const uint32_t kBeginUse = drakan_region::guestAddress(0x30386cu),
                   kContinueUpperBodyMotion = drakan_region::guestAddress(0x325500u), kDrinkPotion = 0x2081bu;
    const uint32_t caller = getRegU32(&c, 31);
    if (!g_enabled || getRegU32(&c, 5) != kDrinkPotion || (caller != kBeginUse && caller != kContinueUpperBodyMotion))
        return;

    const uint32_t player = getRegU32(&c, 4);
    const uint32_t handle = guest::readHeap32(ram, player + 0x80u);
    const uint32_t ctx = guest::readHeap32(ram, kContextPtr);
    if (!ramPtr(handle) || handle != guest::readHeap32(ram, ctx + 0x4b0u))
        return;

    if (caller == kBeginUse) {
        // The native use action has attached the selected item to Rynn's right hand by this point.
        const uint32_t itemRef = guest::readHeap16(ram, player + drakan_region::build().activeItemRef);
        if (!itemRef || itemRef > guest::readHeap32(ram, ctx + 0x84u))
            return;
        const uint32_t registry = guest::readHeap32(ram, ctx + 0x7cu);
        const uint32_t item = guest::readHeap32(ram, registry + (itemRef - 1u) * 8u);
        const uint32_t rec = recordOf(ram, item);
        std::lock_guard<std::mutex> lock(g_mutex);
        const auto it = g_table.find(guest::readHeap32(ram, rec));
        if (it != g_table.end() && it->second.animation) {
            SET_GPR_U32(&c, 5, (kDrinkPotion & 0xffff0000u) | it->second.animation);
            logf("%s: overhead use (clip %x)", it->second.name.c_str(), getRegU32(&c, 5));
        }
    } else {
        // Continue the same clip after the game dispatches use and detaches the item. The motion setter
        // is called every tick with the native potion clip and the time already reached on that layer.
        const uint32_t model = guest::readHeap32(ram, handle + 0x50u);
        const uint32_t layers = guest::readHeap32(ram, model + 0xdcu);
        const uint32_t records = guest::readHeap32(ram, model + 0xe8u);
        const auto layer = getRegU32(&c, 6);
        if (!ramPtr(layers) || !ramPtr(records) || layer >= 64)
            return;
        const auto row = static_cast<int16_t>(guest::readHeap16(ram, layers + layer * 2u));
        if (row < 0 || row >= 64)
            return;
        const uint32_t active = guest::readHeap32(ram, records + row * 0x80u + 0x50u);
        std::lock_guard<std::mutex> lock(g_mutex);
        const auto it = std::find_if(g_table.begin(), g_table.end(), [&](const auto& entry) {
            return entry.second.animation && active == ((kDrinkPotion & 0xffff0000u) | entry.second.animation);
        });
        if (it != g_table.end())
            SET_GPR_U32(&c, 5, active);
    }
}

void setTables(const std::vector<std::pair<std::string, std::string>>& files) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_table.clear();
    for (const auto& f : files) {
        const size_t n = parseCrystalTable(f.second, g_table);
        std::fprintf(stderr, "[crystals] %s: %zu crystal(s)\n", f.first.c_str(), n);
    }
}

void install(PS2Runtime& rt) {
    if (const char* v = std::getenv("DRAKAN_CRYSTALS"); v && v[0] == '0') {
        std::fprintf(stderr, "[crystals] off (DRAKAN_CRYSTALS=0): crystals keep the native use\n");
        return;
    }
    if (const char* v = std::getenv("DRAKAN_CRYSTALS_LOG"))
        g_log = v[0] != '0';
    g_trace = std::getenv("DRAKAN_CRYSTALS_TRACE") != nullptr; // test aid: every call of the use handler
    if constexpr (!drakan_region::supports(drakan_region::Feature::OotfEncounters)) {
        return;
    }
    g_origUse = rt.lookupFunction(kUseHandler);
    if (!g_origUse) {
        std::fprintf(stderr, "[crystals] off: %x missing\n", kUseHandler);
        return;
    }
    for (uint32_t a = 0x100500u; a < 0x100600u && !(g_slot1 && g_slot2); a += 4) {
        if (rt.hasFunction(a))
            continue;
        if (!g_slot1 && rt.registerFunction(a, &stage1))
            g_slot1 = a;
        else if (g_slot1 && !g_slot2 && rt.registerFunction(a, &stage2))
            g_slot2 = a;
    }
    if (!g_slot1 || !g_slot2) {
        std::fprintf(stderr, "[crystals] off: no free trampoline slots\n");
        return;
    }
    rt.replaceFunction(kUseHandler, &hookUse);
    g_origPlayerDamage = rt.lookupFunction(drakan_region::guestAddress(drakan_combat_guest::kPlayerDamage));
    if (g_origPlayerDamage) {
        rt.replaceFunction(drakan_region::guestAddress(drakan_combat_guest::kPlayerDamage), &hookPlayerDamage);
        const auto clear = [](const drakan_lifecycle::Event&) {
            g_casts.clear();
            std::lock_guard<std::mutex> lock(g_mutex);
            g_pending.clear();
        };
        drakan_lifecycle::subscribe(drakan_lifecycle::Kind::BeforeLevelLoad, clear);
        drakan_lifecycle::subscribe(drakan_lifecycle::Kind::BeforeSaveRestore, clear);
    }
    g_enabled = true;
}

void beforePadMgr(drakan_input::IGuest& guest, uint8_t* rdram, bool gameplay) {
    if (!g_enabled)
        return;
    ++g_ticks;
    if (g_inFlight && g_serial.load() != g_inflightSerial) {
        g_inFlight = false;
        const uint32_t h = g_result.load();
        logf("effect %x spawned at Rynn (tick %u): actor %x (%s)", g_inflightEffect, g_ticks, h, h ? "ok" : "refused");
    }
    if (g_inFlight && !guest.postBusy() && g_ticks > g_postTick + 4)
        g_inFlight = false;
    if (!gameplay || g_inFlight || guest.postBusy() || drakan_lifecycle::transitionActive())
        return;
    uint32_t effect = 0;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        if (g_pending.empty())
            return;
        effect = g_pending.front();
        g_pending.pop_front();
    }
    const uint32_t ctx = guest::readHeap32(rdram, kContextPtr);
    const uint32_t player = ramPtr(ctx) ? guest::readHeap32(rdram, ctx + drakan_layout::engine::kControlledActor) : 0;
    const uint32_t rec = recordOf(rdram, player);
    if (!rec || guest::readHeap32(rdram, rec + 8u) != kRynnClass) {
        logf("effect %x dropped: the controlled actor is not Rynn", effect);
        return;
    }
    const uint32_t idx = findResourceIndex(rdram, effect);
    if (idx == 0xffffffffu) {
        logf("effect %x dropped: no such resource in this level", effect);
        return;
    }
    std::memcpy(g_flight.xform, rdram + ((player + 0x14u) & PS2_RAM_MASK), sizeof g_flight.xform);
    g_flight.idx = idx;
    g_flight.owner = player;
    g_inflightSerial = g_serial.load();
    g_inflightEffect = effect;
    guest.post(drakan_input::GuestCall(g_slot1));
    g_inFlight = true;
    g_postTick = g_ticks;
}

} // namespace drakan_crystals
