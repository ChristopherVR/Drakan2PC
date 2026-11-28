// Model detail rules (world/ModelDetail.h): pure functions, synthetic numbers only.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

#include "world/ModelDetail.h"

namespace {

int g_failed = 0;
#define CHECK(c)                                                                                                       \
    do {                                                                                                               \
        if (!(c)) {                                                                                                    \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);                                          \
            ++g_failed;                                                                                                \
        }                                                                                                              \
    } while (0)

using namespace world::model_detail;

bool sameBits(float a, float b) {
    return std::memcmp(&a, &b, sizeof(a)) == 0;
}

// The engine's selector, as read from guest 0x102c90: one step per call.
unsigned selectorStep(unsigned slot, float d2, const float* table, unsigned count) {
    if (slot > 0 && d2 < table[slot] - kLodHysteresisSquared)
        return slot - 1;
    if (slot + 1 < count && table[slot + 1] + kLodHysteresisSquared <= d2)
        return slot + 1;
    return slot;
}

void testOffIsIdentity() {
    const float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
    for (const float v : {0.0f, -1.0f, 1.0f, 36.0e6f, 1.44e8f, 3.0e19f, nan, inf, -inf, 1.0e-30f}) {
        CHECK(sameBits(lodDistanceSquared(v, 1.0f), v));
        CHECK(sameBits(drawDistance(v, 1.0f), v));
        CHECK(sameBits(lodDistanceSquared(v, 0.5f), v)); // below 1 is off too
        CHECK(sameBits(drawDistance(v, 0.0f), v));
    }
    CHECK(clampLodFactor(nan) == 1.0f && clampDrawFactor(inf) == 1.0f);
    CHECK(clampLodFactor(0.2f) == 1.0f && clampLodFactor(100.0f) == kMaxLodFactor);
    CHECK(clampDrawFactor(-3.0f) == 1.0f && clampDrawFactor(9.0f) == kMaxDrawFactor);
    CHECK(clampLodFactor(kDefaultLodFactor) == kDefaultLodFactor);
    CHECK(clampDrawFactor(kDefaultDrawFactor) == kDefaultDrawFactor);
}

void testLodFactorMovesSwitches() {
    // A villager's table: 0 / 6000 / 12000, stored squared.
    const float table[3] = {0.0f, 6000.0f * 6000.0f, 12000.0f * 12000.0f};
    auto settle = [&](float distance, float factor, unsigned slot) {
        for (int i = 0; i < 8; ++i)
            slot = selectorStep(slot, lodDistanceSquared(distance * distance, factor), table, 3);
        return slot;
    };
    CHECK(settle(7000.0f, 1.0f, 0) == 1 && settle(13000.0f, 1.0f, 0) == 2);
    CHECK(settle(7000.0f, 4.0f, 2) == 0 && settle(23000.0f, 4.0f, 2) == 0);
    CHECK(settle(25000.0f, 4.0f, 0) == 1 && settle(49000.0f, 4.0f, 0) == 2);
    CHECK(settle(13000.0f, 2.0f, 0) == 1 && settle(25000.0f, 2.0f, 0) == 2);
    // The switch points scale exactly with the factor (hysteresis aside).
    CHECK(settle(4.0f * 6000.0f + 400.0f, 4.0f, 0) == 1);
    CHECK(settle(4.0f * 6000.0f - 400.0f, 4.0f, 1) == 0);
}

void testBelowLod() {
    const float table[3] = {0.0f, 6000.0f * 6000.0f, 12000.0f * 12000.0f};
    // LOD 1 is forbidden: from any distance and any starting slot the model ends on LOD 0 and stays there.
    for (const float distance : {100.0f, 5900.0f, 6100.0f, 20000.0f, 90000.0f})
        for (unsigned start = 0; start < 3; ++start) {
            unsigned slot = start;
            for (int i = 0; i < 8; ++i)
                slot = selectorStep(slot, belowLod(distance * distance, table[1]), table, 3);
            CHECK(slot == 0);
        }
    // LOD 2 is forbidden: LOD 1 is still reached, LOD 2 never.
    for (unsigned start = 0; start < 3; ++start) {
        unsigned slot = start;
        for (int i = 0; i < 8; ++i)
            slot = selectorStep(slot, belowLod(90000.0f * 90000.0f, table[2]), table, 3);
        CHECK(slot == 1);
    }
    CHECK(belowLod(100.0f, table[1]) == 100.0f); // near distances pass through
    // A switch distance inside the hysteresis band (Rynn's 2300 is outside it; 1000 is inside) clamps to zero.
    CHECK(belowLod(5.0e6f, 1000.0f * 1000.0f) == 0.0f);
    CHECK(belowLod(std::numeric_limits<float>::quiet_NaN(), table[1]) < table[1]);
    CHECK(belowLod(7.0f, std::numeric_limits<float>::infinity()) == 7.0f);
}

void testLookChangingLod() {
    using Lists = std::vector<std::vector<uint16_t>>;
    CHECK(firstLookChangingLod(Lists{}) == 0);
    CHECK(firstLookChangingLod(Lists{{0, 1, 2}}) == 0);
    // Lower LODs on a subset of the full model's sheets: fine.
    CHECK(firstLookChangingLod(Lists{{1, 0, 0, 2, 2, 2}, {1, 0, 2, 2}, {2}}) == 0);
    // Extra low-detail sheets at the end of the list (indices 3 and 4) from LOD 1 on.
    CHECK(firstLookChangingLod(Lists{{0, 1, 2}, {3, 4, 2}, {3, 4, 2}}) == 1);
    // Only the last LOD differs.
    CHECK(firstLookChangingLod(Lists{{0, 1}, {1, 0, 1}, {5}}) == 2);
    CHECK(firstLookChangingLod(Lists{{0, 1}, {}, {}}) == 0);
}

void testDrawDistance() {
    CHECK(drawDistance(35000.0f, 1.5f) == 52500.0f);
    CHECK(drawDistance(7071.0f, 4.0f) == 28284.0f);
    // The engine's "no limit" value and everything that is not a positive finite distance stay as they are.
    float unlimited;
    const uint32_t bits = 0x5f0ac723u;
    std::memcpy(&unlimited, &bits, 4);
    CHECK(sameBits(drawDistance(unlimited, 4.0f), unlimited));
    CHECK(drawDistance(0.0f, 4.0f) == 0.0f && drawDistance(-5.0f, 4.0f) == -5.0f);
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CHECK(std::isnan(drawDistance(nan, 2.0f)));
    CHECK(drawDistance(140000.0f, kMaxDrawFactor) < kUnlimitedDrawDistance);
}

void testTaperedDrawDistance() {
    const float cap = kDefaultTaperCap;
    // Off (cap 0 or not a number) and factor 1 are the untapered rule, bit for bit.
    for (const float v : {0.0f, 8000.0f, 35000.0f, 75000.0f, 100000.0f, 140000.0f}) {
        CHECK(sameBits(taperedDrawDistance(v, 2.0f, 0.0f), drawDistance(v, 2.0f)));
        CHECK(sameBits(taperedDrawDistance(v, 2.0f, -1.0f), drawDistance(v, 2.0f)));
        CHECK(sameBits(taperedDrawDistance(v, 2.0f, std::numeric_limits<float>::quiet_NaN()), drawDistance(v, 2.0f)));
        CHECK(sameBits(taperedDrawDistance(v, 1.0f, cap), v));
    }
    // Own distances on the Drakan 2 disc (Surdana meadow, docs/journal/2026-11-15): flowers and small props at 8,000
    // to 30,000 and the villagers at 25,000 and 35,000 keep the full factor at 1.5 and 2.
    CHECK(taperedDrawDistance(8000.0f, 2.0f, cap) == 16000.0f);
    CHECK(taperedDrawDistance(25000.0f, 1.5f, cap) == 37500.0f);
    CHECK(taperedDrawDistance(30000.0f, 2.0f, cap) == 60000.0f);
    CHECK(taperedDrawDistance(35000.0f, 1.5f, cap) == 52500.0f);
    CHECK(taperedDrawDistance(35000.0f, 2.0f, cap) == 70000.0f);
    // Mid-size props stop at the cap; large props (75,000, 100,000, 140,000) keep their own distance.
    CHECK(taperedDrawDistance(50000.0f, 2.0f, cap) == cap);
    CHECK(taperedDrawDistance(35000.0f, 4.0f, cap) == cap);
    CHECK(taperedDrawDistance(75000.0f, 1.5f, cap) == 75000.0f);
    CHECK(taperedDrawDistance(100000.0f, 2.0f, cap) == 100000.0f);
    CHECK(taperedDrawDistance(140000.0f, kMaxDrawFactor, cap) == 140000.0f);
    // "No limit", zero, negative and NaN stay as they are.
    float unlimited;
    const uint32_t bits = 0x5f0ac723u;
    std::memcpy(&unlimited, &bits, 4);
    CHECK(sameBits(taperedDrawDistance(unlimited, 2.0f, cap), unlimited));
    CHECK(taperedDrawDistance(0.0f, 2.0f, cap) == 0.0f && taperedDrawDistance(-5.0f, 2.0f, cap) == -5.0f);
    CHECK(std::isnan(taperedDrawDistance(std::numeric_limits<float>::quiet_NaN(), 2.0f, cap)));
    // Never below the own distance, never above the untapered one, and growing with distance and factor.
    float previous = 0.0f;
    for (float d = 500.0f; d < 400000.0f; d += 500.0f) {
        for (const float f : {1.25f, 1.5f, 2.0f, 3.0f, 4.0f}) {
            const float t = taperedDrawDistance(d, f, cap);
            CHECK(t >= d && t <= drawDistance(d, f));
            CHECK(taperedDrawDistance(d, f + 0.25f, cap) >= t);
        }
        const float t = taperedDrawDistance(d, 2.0f, cap);
        CHECK(t >= previous);
        previous = t;
    }
}

void testEffectDrawDistance() {
    const float far = 75.0f * 2048.0f; // Wartok Canyons and the other converted levels: 75 cells
    // A trail puff's own size-based distance (26,000 to 45,000) reaches 70,000 units.
    CHECK(effectDrawDistance(26000.0f, far) == kEffectDrawDistance);
    CHECK(effectDrawDistance(45000.0f, far) == kEffectDrawDistance);
    // A nearer view distance (fog) is the limit instead; no view distance yet: 70,000.
    CHECK(effectDrawDistance(26000.0f, 40000.0f) == 40000.0f);
    CHECK(effectDrawDistance(26000.0f, 0.0f) == kEffectDrawDistance);
    CHECK(effectDrawDistance(26000.0f, std::numeric_limits<float>::quiet_NaN()) == kEffectDrawDistance);
    // Further already, "no limit", zero, negative and NaN stay as they are.
    CHECK(effectDrawDistance(90000.0f, far) == 90000.0f);
    float unlimited;
    const uint32_t bits = 0x5f0ac723u;
    std::memcpy(&unlimited, &bits, 4);
    CHECK(sameBits(effectDrawDistance(unlimited, far), unlimited));
    CHECK(effectDrawDistance(0.0f, far) == 0.0f && effectDrawDistance(-5.0f, far) == -5.0f);
    CHECK(std::isnan(effectDrawDistance(std::numeric_limits<float>::quiet_NaN(), far)));
}

} // namespace

int main() {
    testOffIsIdentity();
    testLodFactorMovesSwitches();
    testBelowLod();
    testLookChangingLod();
    testDrawDistance();
    testTaperedDrawDistance();
    testEffectDrawDistance();
    if (g_failed)
        std::fprintf(stderr, "world_model_detail_test: %d check(s) failed\n", g_failed);
    else
        std::printf("world_model_detail_test: all checks passed\n");
    return g_failed ? 1 : 0;
}
