#include "drakan_ladder.h"

#include "drakan_game.h"
#include "drakan_guest_layout.h"
#include "ps2_function_variants.h"
#include "ps2_runtime_macros.h"
#include "runtime/guest_access.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace drakan_ladder {
namespace {
constexpr uint32_t kLadderTick = 0x32f450u;
constexpr uint32_t kLadderHandle = 0x388u, kStep = 0xaf4u;
constexpr float kRungPitch = 156.0f, kFirstRung = 184.0f, kRungTop = 14.0f;
constexpr char kLevel[] = "OotF 05 - Grotto";
PS2Runtime::RecompiledFunction g_nativeTick = nullptr;
PS2Runtime::RecompiledFunction g_grottoTick = nullptr;

bool ptr(uint32_t address, uint32_t bytes = 4) {
    return guest::isHeapPtr(guest::phys(address), bytes);
}

void ladderTick(uint8_t* ram, R5900Context* ctx, PS2Runtime* runtime) {
    // The player pointer is in s2 after the prologue, including at the guest call's resume labels.
    const uint32_t player = getRegU32(ctx, ctx->pc == kLadderTick ? 4 : 18);
    const auto tick = grottoLadder(ram, player) ? g_grottoTick : g_nativeTick;
    tick(ram, ctx, runtime);
}

struct Vec {
    float x, y, z;
    Vec operator+(Vec b) const { return {x + b.x, y + b.y, z + b.z}; }
    Vec operator-(Vec b) const { return {x - b.x, y - b.y, z - b.z}; }
    Vec operator*(float s) const { return {x * s, y * s, z * s}; }
    float dot(Vec b) const { return x * b.x + y * b.y + z * b.z; }
    Vec cross(Vec b) const { return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x}; }
    float length() const { return std::sqrt(dot(*this)); }
};

Vec load(const float* p) {
    return {p[0], p[1], p[2]};
}

void store(float* p, Vec v) {
    p[0] = v.x;
    p[1] = v.y;
    p[2] = v.z;
}

void turn(Pose& joint, Vec from, Vec to) {
    const Vec a = from * (1.0f / from.length()), b = to * (1.0f / to.length());
    const Vec axis = a.cross(b);
    const float denominator = 1.0f + a.dot(b);
    if (denominator < 1e-4f)
        return;
    for (int i = 0; i < 9; i += 3) {
        const Vec old = load(joint.r + i);
        const Vec cross = axis.cross(old);
        store(joint.r + i, old + cross + axis.cross(cross) * (1.0f / denominator));
    }
}

// Solve the elbow/knee in the native bend plane. Translate the contact joint and its descendants together,
// retaining the clip's hand/boot orientation and the lengths of the upper and lower limb.
void plant(Pose* joints, int base, int mid, int end, int last, int contact, Vec target, float weight) {
    if (weight <= 0.0f)
        return;
    const Vec origin = load(joints[base].p), bend = load(joints[mid].p), oldEnd = load(joints[end].p);
    const Vec contactDelta = (target - load(joints[contact].p)) * weight;
    const Vec reach = oldEnd + contactDelta - origin;
    const float length = reach.length(), upper = (bend - origin).length(), lower = (oldEnd - bend).length();
    if (!(length > 1.0f && upper > 1.0f && lower > 1.0f))
        return;
    const Vec direction = reach * (1.0f / length);
    const Vec pole = bend - origin - direction * (bend - origin).dot(direction);
    const float poleLength = pole.length();
    if (!(poleLength > 0.01f))
        return;
    const float distance = std::clamp(length, std::fabs(upper - lower) + 0.1f, upper + lower - 0.1f);
    const float along = (upper * upper - lower * lower + distance * distance) / (2.0f * distance);
    const float sideways = std::sqrt(std::max(0.0f, upper * upper - along * along));
    const Vec newBend = origin + direction * along + pole * (sideways / poleLength);
    const Vec newEnd = origin + direction * distance;
    turn(joints[base], bend - origin, newBend - origin);
    turn(joints[mid], oldEnd - bend, newEnd - newBend);
    store(joints[mid].p, newBend);
    for (int i = end; i <= last; ++i)
        store(joints[i].p, load(joints[i].p) + newEnd - oldEnd);
}

float smooth(float x) {
    x = std::clamp(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}
} // namespace

uint32_t grottoLadder(const uint8_t* ram, uint32_t player) {
    if (!ptr(player, kLadderHandle + 4) || !(guest::read32(ram, player + 0x94) & 0x40u))
        return 0;
    const uint32_t ladder = guest::read32(ram, player + kLadderHandle);
    if (!ptr(ladder, 0x44) || guest::read32(ram, ladder) != drakan_layout::kHandleVtable ||
        guest::readF(ram, ladder + 0x14) != 224251.0f || guest::readF(ram, ladder + 0x18) != 33520.0f ||
        guest::readF(ram, ladder + 0x1c) != 157403.0f || drakan_game::current() != drakan_game::Game::Ootf)
        return 0;
    const uint32_t engine = guest::read32(ram, drakan_layout::kEngineContextPtr);
    return ptr(engine, world::ctx::kLevelName + sizeof(kLevel)) &&
                   std::memcmp(ram + guest::ramOffset(engine + world::ctx::kLevelName), kLevel, sizeof(kLevel)) == 0
               ? ladder
               : 0;
}

uint32_t grottoPlayer(const uint8_t* ram, uint32_t model) {
    if (!g_grottoTick || !ptr(model, 0x100))
        return 0;
    const uint32_t engine = guest::read32(ram, drakan_layout::kEngineContextPtr);
    if (!ptr(engine, world::ctx::kPlayerHandle + 4) || guest::read32(ram, engine + world::ctx::kPlayerHandle) != model)
        return 0;
    const uint32_t inner = guest::read32(ram, model + world::handle::kInner);
    const uint32_t player = ptr(inner, 0x14) ? guest::read32(ram, inner + world::handle::kInnerData) : 0;
    return grottoLadder(ram, player) ? player : 0;
}

float rootMotionScale(uint32_t clip) {
    switch (clip & 0xffffu) {
        case 1879:
        case 1882:
            return kRungPitch / 205.5f;
        case 1878:
        case 1880:
            return kRungPitch / 199.5f;
        default:
            return 1.0f;
    }
}

bool alignPose(const uint8_t* ram, uint32_t player, uint32_t clip, float time, Pose (&joints)[65]) {
    if (!g_grottoTick || !ptr(player, kStep + 4))
        return false;
    clip &= 0xffffu;
    if (clip < 1877 || clip > 1882 || !std::isfinite(time))
        return false;
    const int step = guest::read<int32_t>(ram, player + kStep);
    if (step < 0 || step > 26)
        return false;
    const uint32_t ladder = guest::read32(ram, player + kLadderHandle);
    const uint32_t model = guest::read32(ram, player + 0x80);
    if (!ptr(ladder, 0x20) || !ptr(model, 0x50))
        return false;
    const float ladderY = guest::readF(ram, ladder + 0x18) - guest::readF(ram, model + 0x18);
    const float ladderZ = guest::readF(ram, model + 0x1c) - guest::readF(ram, ladder + 0x1c);
    const bool leftHigh = clip == 1880 || clip == 1881 || clip == 1882;
    const bool leftHandMoves = clip == 1879 || clip == 1882, rightHandMoves = clip == 1878 || clip == 1880;
    constexpr float duration[] = {1.667f, 1.267f, 1.219f, 1.188f, 1.563f, 1.300f};
    const float phase = time / duration[clip - 1877];
    const float swingContact = 1.0f - smooth((phase - 0.12f) / 0.20f) * (1.0f - smooth((phase - 0.70f) / 0.22f));
    const int swingRungs = phase < 0.5f ? 0 : (clip == 1879 || clip == 1880 ? 2 : -2);

    const auto contact = [&](int base, int mid, int end, int last, int joint, int rung, bool foot, bool moving) {
        rung += step + (moving ? swingRungs : 0);
        if (rung < 0 || rung > 30)
            return;
        const float x = std::clamp(joints[joint].p[0], -145.0f, 145.0f);
        // Fingertips close around the rung center. The toe joint sits above the boot sole.
        const float y = ladderY + kFirstRung + kRungPitch * float(rung) + (foot ? kRungTop + 7.0f : 0.0f);
        const float z = ladderZ + (foot ? 12.0f : 0.0f);
        plant(joints, base, mid, end, last, joint, {x, y, z}, moving ? swingContact : 1.0f);
    };
    contact(16, 17, 18, 31, 22, leftHigh ? 5 : 4, false, leftHandMoves);
    contact(34, 35, 36, 49, 40, leftHigh ? 4 : 5, false, rightHandMoves);
    contact(60, 61, 62, 63, 63, leftHigh ? 0 : 1, true, rightHandMoves);
    contact(54, 55, 56, 57, 57, leftHigh ? 1 : 0, true, leftHandMoves);
    return true;
}

void install(PS2Runtime& runtime) {
    const auto variants = ps2FunctionVariants("ootf_grotto_ladder");
    if (variants.size() != 1 || variants.front().start != kLadderTick || !runtime.hasFunction(kLadderTick))
        return;
    g_nativeTick = runtime.lookupFunction(kLadderTick);
    g_grottoTick = variants.front().fn;
    for (uint32_t pc = kLadderTick; pc < variants.front().end; pc += 4) {
        if (runtime.hasFunction(pc) && runtime.lookupFunction(pc) == g_nativeTick)
            runtime.replaceFunction(pc, &ladderTick);
    }
}
} // namespace drakan_ladder
