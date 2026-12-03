// Native per-vertex model lighting (PAL). See drakan_vertex_lighting.h.
#include "drakan_vertex_lighting.h"

#include "drakan_config.h"
#include "drakan_region.h"
#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"

#include <atomic>
#include <bit>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace drakan_vertex_lighting {
namespace {

constexpr uint32_t kNormals = 0x185a00u;     // (a0 object) -> packed normals of the lit model, or 0
constexpr uint32_t kLoopCaller = 0x187050u;  // return address of the call at 0x187048 in the relight routine
constexpr uint32_t kRelight = 0x186260u;     // (a0 object, a1 light set)
constexpr uint32_t kNormalScale = 0x51d664u; // float: 0x151bc8 decodes a normal byte as (float)(int8) * scale
constexpr uint32_t kMaxLights = 64u;         // a set larger than this is left to the guest loop

// Light set (a1 of the relight routine): +4 eye direction, +0x14 ambient, +0x20 slot count, slots of 0x34 from +0x24.
// Slot: +0 type (0 directional), +4 direction or position, +0x10 colour, +0x1c radius^2, +0x20 1/radius^2,
// +0x24 half vector, +0x30 specular flag.
constexpr uint32_t kSetEye = 0x4u, kSetAmbient = 0x14u, kSetCount = 0x20u, kSlotBase = 0x24u, kSlotSize = 0x34u;
// Object: +0x78 vertex colour words, +0xb0 optional per-vertex mask (table at +8), +0x114 alpha factor.
constexpr uint32_t kObjColours = 0x78u, kObjMask = 0xb0u, kObjAlpha = 0x114u;
// Relight routine frame: +0x68 vertex positions (12 bytes each), +0x6c vertex count, +0x74 specular on.
constexpr uint32_t kFramePositions = 0x68u, kFrameCount = 0x6cu, kFrameSpecular = 0x74u;

std::atomic<bool> g_installed{false};
bool g_enabled = true;
bool g_verify = false;
double g_toggleSeconds =
    0; // DRAKAN_NATIVE_VERTEX_LIGHTING_TOGGLE=<s>: native and guest loop take turns (A/B in one run)
std::chrono::steady_clock::time_point g_toggleStart{};
bool g_toggleNative = true;
PS2Runtime::RecompiledFunction g_normals = nullptr;
PS2Runtime::RecompiledFunction g_relight = nullptr;

struct Vec {
    float x = 0, y = 0, z = 0;
};

struct Slot {
    uint32_t type = 0, specular = 0;
    Vec vector, colour, half;
    float radiusSquared = 0, inverseRadiusSquared = 0;
};

struct Context {
    uint8_t* ram;
    R5900Context* ctx;
    PS2Runtime* rt;
    uint32_t rd32(uint32_t a) const { return Ps2Rd32(ram, rt, ctx, a); }
    float rf(uint32_t a) const { return std::bit_cast<float>(rd32(a)); }
    Vec rv(uint32_t a) const { return {rf(a), rf(a + 4), rf(a + 8)}; }
    int8_t rs8(uint32_t a) const { return static_cast<int8_t>(Ps2Rd8(ram, rt, ctx, a)); }
};

// C.OLE.S on the R5900 (no NaN; exponent 0 is zero).
inline bool le(float a, float b) {
    return ps2_fkey(a) <= ps2_fkey(b);
}
inline float dot(Vec a, Vec n) {
    return ps2_fadd(ps2_fadd(ps2_fmul(a.x, n.x), ps2_fmul(a.y, n.y)), ps2_fmul(a.z, n.z));
}
inline void addScaled(Vec& acc, float f, Vec c) {
    acc.x = ps2_fadd(acc.x, ps2_fmul(f, c.x));
    acc.y = ps2_fadd(acc.y, ps2_fmul(f, c.y));
    acc.z = ps2_fadd(acc.z, ps2_fmul(f, c.z));
}
inline uint32_t channel(float v) {
    const float c = le(0.0f, v) ? ps2_fmul(ps2_fmin(v, 1.0f), 255.0f) : 0.0f;
    return static_cast<uint32_t>(ps2_cvt_w_s(c));
}

// Point light without the specular term (0x187538 and 0x18779c): (2q - q^2) * (1 - d^2 / r^2), q = (L.N)^2 / d^2.
inline void pointDiffuse(Vec& d, const Slot& s, Vec pos, Vec n) {
    const float dx = ps2_fsub(s.vector.x, pos.x), dy = ps2_fsub(s.vector.y, pos.y), dz = ps2_fsub(s.vector.z, pos.z);
    const float d2 = ps2_fadd(ps2_fadd(ps2_fmul(dx, dx), ps2_fmul(dy, dy)), ps2_fmul(dz, dz));
    if (le(s.radiusSquared, d2))
        return;
    const float ln = dot({dx, dy, dz}, n);
    if (le(ln, 0.0f))
        return;
    const float q = ps2_fdiv(ps2_fmul(ln, ln), d2);
    const float att = ps2_fsub(1.0f, ps2_fmul(d2, s.inverseRadiusSquared));
    const float w = ps2_fmul(ps2_fsub(ps2_fadd(q, q), ps2_fmul(q, q)), att);
    addScaled(d, w, s.colour);
}

struct Object {
    uint32_t colours = 0, mask = 0, positions = 0, normals = 0;
    int32_t count = 0;
    bool specular = false;
    float alpha = 0, normalScale = 0;
    Vec ambient, eye;
    int lights = 0;
    Slot slot[kMaxLights];
};

bool load(const Context& c, uint32_t object, uint32_t set, uint32_t sp, uint32_t normals, Object& o) {
    const int32_t lights = static_cast<int32_t>(c.rd32(set + kSetCount));
    if (lights > static_cast<int32_t>(kMaxLights))
        return false;
    o.lights = lights;
    o.colours = c.rd32(object + kObjColours);
    o.mask = c.rd32(object + kObjMask);
    if (o.mask)
        o.mask = c.rd32(o.mask + 8);
    o.alpha = c.rf(object + kObjAlpha);
    o.positions = c.rd32(sp + kFramePositions);
    o.count = static_cast<int32_t>(c.rd32(sp + kFrameCount));
    o.specular = c.rd32(sp + kFrameSpecular) != 0;
    o.normals = normals;
    o.normalScale = c.rf(kNormalScale);
    o.ambient = c.rv(set + kSetAmbient);
    o.eye = c.rv(set + kSetEye);
    for (int i = 0; i < lights; ++i) {
        const uint32_t a = set + kSlotBase + uint32_t(i) * kSlotSize;
        Slot& s = o.slot[i];
        s.type = c.rd32(a);
        s.vector = c.rv(a + 4);
        s.colour = c.rv(a + 0x10);
        s.radiusSquared = c.rf(a + 0x1c);
        s.inverseRadiusSquared = c.rf(a + 0x20);
        s.half = c.rv(a + 0x24);
        s.specular = c.rd32(a + 0x30);
    }
    if (lights <= 0) // the non-specular path reads slot 0 whatever the count
        o.slot[0] = Slot{0, 0, c.rv(set + kSlotBase + 4), c.rv(set + kSlotBase + 0x10), {}, 0, 0};
    return true;
}

// The loop 0x1870a0 .. 0x1879c4 for one vertex. Returns false when the guest leaves the vertex alone.
bool lightVertex(const Context& c, const Object& o, int32_t i, uint32_t& word) {
    const uint32_t nb = o.normals + uint32_t(i) * 4u;
    const Vec n{ps2_fmul(static_cast<float>(int32_t(c.rs8(nb))), o.normalScale),
                ps2_fmul(static_cast<float>(int32_t(c.rs8(nb + 1))), o.normalScale),
                ps2_fmul(static_cast<float>(int32_t(c.rs8(nb + 2))), o.normalScale)};
    if ((std::bit_cast<uint32_t>(n.x) | std::bit_cast<uint32_t>(n.y) | std::bit_cast<uint32_t>(n.z)) == 0u)
        return false;
    if (o.mask && c.rd32(o.mask + uint32_t(i) * 4u) == 0u)
        return false;
    const Vec pos = c.rv(o.positions + uint32_t(i) * 12u);
    Vec d = o.ambient;
    if (o.specular) {
        Vec spec;
        for (int j = 0; j < o.lights; ++j) {
            const Slot& s = o.slot[j];
            if (!s.specular) {
                if (s.type) {
                    pointDiffuse(d, s, pos, n);
                } else {
                    const float ln = dot(s.vector, n);
                    if (!le(ln, 0.0f))
                        addScaled(d, ln, s.colour);
                }
                continue;
            }
            if (!s.type) { // 0x1871c0
                const float ln = dot(s.vector, n);
                if (le(ln, 0.0f))
                    continue;
                addScaled(d, ln, s.colour);
                const float hn = dot(s.half, n);
                if (le(hn, 0.0f))
                    continue;
                float p = ps2_fmul(hn, hn);
                p = ps2_fmul(p, p);
                p = ps2_fmul(p, p);
                addScaled(spec, p, s.colour);
                continue;
            }
            // 0x1872cc: point light with the specular term
            const float dx = ps2_fsub(s.vector.x, pos.x), dy = ps2_fsub(s.vector.y, pos.y),
                        dz = ps2_fsub(s.vector.z, pos.z);
            const float d2 = ps2_fadd(ps2_fadd(ps2_fmul(dx, dx), ps2_fmul(dy, dy)), ps2_fmul(dz, dz));
            const float dist = ps2_fsqrt(d2);
            const float dist2 = ps2_fmul(dist, dist);
            const float inv = ps2_fdiv(1.0f, dist);
            const Vec l{ps2_fmul(dx, inv), ps2_fmul(dy, inv), ps2_fmul(dz, inv)};
            if (le(s.radiusSquared, dist2))
                continue;
            const float ln = dot(l, n);
            if (le(ln, 0.0f))
                continue;
            const float att = ps2_fsub(1.0f, ps2_fmul(dist2, s.inverseRadiusSquared));
            const Vec h{ps2_fadd(l.x, o.eye.x), ps2_fadd(l.y, o.eye.y), ps2_fadd(l.z, o.eye.z)};
            addScaled(d, ps2_fmul(ln, att), s.colour);
            const float hn = dot(h, n);
            if (le(hn, 0.0f))
                continue;
            const float hh = ps2_fadd(ps2_fadd(ps2_fmul(h.x, h.x), ps2_fmul(h.y, h.y)), ps2_fmul(h.z, h.z));
            float p = ps2_fdiv(ps2_fmul(hn, hn), hh);
            p = ps2_fmul(p, p);
            p = ps2_fmul(p, p);
            p = ps2_fmul(p, att);
            addScaled(spec, p, s.colour);
        }
        d.x = ps2_fadd(d.x, spec.x);
        d.y = ps2_fadd(d.y, spec.y);
        d.z = ps2_fadd(d.z, spec.z);
    } else {
        // 0x187678: slot 0 is taken as the directional sun without looking at its type
        const float ln = dot(o.slot[0].vector, n);
        if (!le(ln, 0.0f))
            addScaled(d, ln, o.slot[0].colour);
        for (int j = 1; j < o.lights; ++j) {
            const Slot& s = o.slot[j];
            if (s.type) {
                pointDiffuse(d, s, pos, n);
            } else {
                const float l2 = dot(s.vector, n);
                if (!le(l2, 0.0f))
                    addScaled(d, l2, s.colour);
            }
        }
    }
    // 0x187894: clamp, pack (7-bit channels), then the object's alpha in the top byte
    word = ((channel(d.x) >> 1) & 0xffu) | ((channel(d.y) << 7) & 0xff00u) | (((channel(d.z) >> 1) << 16) & 0xff0000u) |
           0x80000000u;
    const float a = ps2_fmul(static_cast<float>(int32_t((word & 0xff000000u) >> 23)), o.alpha);
    uint32_t alpha = static_cast<uint32_t>(ps2_cvt_w_s(a)) >> 1;
    if ((alpha ^ 0x7fu) == 0u)
        alpha = 0x80u;
    word = (word & 0x00ffffffu) | ((alpha << 24) & 0xff000000u);
    return true;
}

// ---- verification (DRAKAN_NATIVE_VERTEX_LIGHTING_VERIFY) ----
struct Pending {
    bool armed = false;
    uint32_t object = 0;
    std::vector<std::pair<uint32_t, uint32_t>> words; // address, native colour word
};
Pending g_pending;
uint64_t g_calls = 0, g_vertices = 0, g_compared = 0, g_mismatches = 0, g_fallbacks = 0;
std::chrono::steady_clock::time_point g_nextReport{};

void report() {
    const auto now = std::chrono::steady_clock::now();
    if (now < g_nextReport)
        return;
    g_nextReport = now + std::chrono::seconds(5);
    std::fprintf(stderr,
                 "[vertex-lighting] %llu models, %llu vertices native; verify: %llu words compared, %llu differ; "
                 "%llu left to the guest\n",
                 static_cast<unsigned long long>(g_calls), static_cast<unsigned long long>(g_vertices),
                 static_cast<unsigned long long>(g_compared), static_cast<unsigned long long>(g_mismatches),
                 static_cast<unsigned long long>(g_fallbacks));
}

void normalsHook(uint8_t* ram, R5900Context* ctx, PS2Runtime* rt) {
    if (g_toggleSeconds > 0) {
        const double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - g_toggleStart).count();
        const bool native = (static_cast<long long>(t / g_toggleSeconds) & 1) == 0;
        if (native != g_toggleNative) {
            g_toggleNative = native;
            std::fprintf(stderr, "[vertex-lighting] now %s\n", native ? "native" : "guest");
        }
        if (!native) {
            g_normals(ram, ctx, rt);
            return;
        }
    }
    const bool ours = g_enabled && GPR_U32(ctx, 31) == kLoopCaller;
    g_normals(ram, ctx, rt);
    if (!ours || ctx->pc != kLoopCaller)
        return;
    const uint32_t normals = GPR_U32(ctx, 2);
    if (!normals)
        return;
    const Context c{ram, ctx, rt};
    static Object o; // the game thread only
    if (!load(c, GPR_U32(ctx, 21), GPR_U32(ctx, 20), GPR_U32(ctx, 29), normals, o)) {
        ++g_fallbacks;
        return;
    }
    ++g_calls;
    if (g_verify) {
        g_pending.armed = true;
        g_pending.object = GPR_U32(ctx, 21);
        g_pending.words.clear();
    }
    for (int32_t i = 0; i < o.count; ++i) {
        uint32_t word = 0;
        if (!lightVertex(c, o, i, word))
            continue;
        const uint32_t at = o.colours + uint32_t(i) * 4u;
        if (g_verify)
            g_pending.words.emplace_back(at, word);
        else
            Ps2Wr32(ram, rt, ctx, at, word);
    }
    g_vertices += o.count > 0 ? uint64_t(o.count) : 0u;
    if (!g_verify)
        SET_GPR_U64(ctx, 2, 0); // the routine skips its own loop and runs the same tail
}

void relightVerify(uint8_t* ram, R5900Context* ctx, PS2Runtime* rt) {
    const uint32_t ra = GPR_U32(ctx, 31);
    g_pending.armed = false;
    g_relight(ram, ctx, rt);
    if (ctx->pc == ra && g_pending.armed) {
        for (const auto& [at, word] : g_pending.words) {
            ++g_compared;
            const uint32_t guest = Ps2Rd32(ram, rt, ctx, at);
            if (guest != word && ++g_mismatches <= 20)
                std::fprintf(stderr, "[vertex-lighting] object %08x colour at %08x: guest %08x native %08x\n",
                             g_pending.object, at, guest, word);
        }
    }
    g_pending.armed = false;
    report();
}

} // namespace

void install(PS2Runtime& rt) {
    if constexpr (!drakan_region::build().identityAddresses)
        return;
    if (g_installed.exchange(true))
        return;
    g_enabled = drakan_cfg::getBool("video", "native_vertex_lighting", "DRAKAN_NATIVE_VERTEX_LIGHTING", true);
    const char* v = std::getenv("DRAKAN_NATIVE_VERTEX_LIGHTING_VERIFY");
    g_verify = g_enabled && v && *v == '1';
    if (!g_enabled || !rt.hasFunction(kNormals) || !rt.hasFunction(kRelight)) {
        std::fprintf(stderr, "[vertex-lighting] native per-vertex lighting off\n");
        return;
    }
    g_normals = rt.lookupFunction(kNormals);
    rt.replaceFunction(kNormals, &normalsHook);
    if (g_verify) {
        g_relight = rt.lookupFunction(kRelight);
        rt.replaceFunction(kRelight, &relightVerify);
    }
    g_nextReport = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    if (const char* t = std::getenv("DRAKAN_NATIVE_VERTEX_LIGHTING_TOGGLE"))
        g_toggleSeconds = std::atof(t);
    g_toggleStart = std::chrono::steady_clock::now();
    std::fprintf(stderr, "[vertex-lighting] native per-vertex lighting on%s\n", g_verify ? " (verify)" : "");
}

} // namespace drakan_vertex_lighting
