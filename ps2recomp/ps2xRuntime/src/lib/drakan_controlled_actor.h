// The native game identifies dragon control from the current
// context actor's resource class, not from the last optional camera-look call.
#pragma once
#include "drakan_region.h"
#include "runtime/ps2_memory.h"
#include "drakan_guest_layout.h"

#include <cstdint>

namespace drakan_controlled_actor {
inline bool ram(uint32_t address, uint32_t bytes) {
    const uint32_t p = address & 0x1fffffffu;
    return p >= 0x100000u && p < PS2_RAM_SIZE && bytes <= PS2_RAM_SIZE - p;
}
struct State {
    bool dragon = false;
    bool dragonGameplay = false;
};
template <class Guest>
State read(Guest& g) {
    State result;
    const uint32_t context = g.read32(drakan_region::guestAddress(drakan_layout::kEngineContextPtr));
    if (!ram(context, 0x4b8))
        return result;
    const uint32_t handle = g.read32(context + drakan_layout::engine::kControlledActor);
    if (!ram(handle, 0x100))
        return result;
    const uint32_t resources = g.read32(context + 0x320);
    if (!ram(resources, 0x14))
        return result;
    const uint32_t index = g.read16(handle + 0x10);
    // Native resource count is an inclusive limit (0x3d2798).
    if (index == 0xffffu || index > g.read32(resources + 0x10))
        return result;
    const uint32_t table = g.read32(resources + 8);
    const uint32_t offset = index * 0x24u;
    if (!ram(table, offset + 0x24u))
        return result;
    result.dragon = g.read32(table + offset + 8) == 0x1001cu;
    const uint32_t inner = g.read32(handle + 0xfc);
    const uint32_t data = ram(inner, 0x14) ? g.read32(inner + 0x10) : 0;
    const uint32_t cameraHandle = g.read32(context + drakan_layout::engine::kCameraActor);
    const uint32_t cameraInner = ram(cameraHandle, 0x100) ? g.read32(cameraHandle + 0xfc) : 0;
    const uint32_t camera = ram(cameraInner, 0x14) ? g.read32(cameraInner + 0x10) : 0;
    if (!result.dragon || !ram(data, 0x98) || !ram(camera, 0x150))
        return result;
    const uint32_t cameraMode = g.read32(camera + 0x14c);
    // The flight mode can persist during a scene. Exclude camera overrides and native menus too.
    constexpr uint32_t kCameraOverrides = 0x80u | 0x2000u | 0x20000u;
    result.dragonGameplay = (cameraMode == 1 || cameraMode == 6) &&
                            !(g.read32(camera + drakan_region::build().camera.cameraFlags) & kCameraOverrides) &&
                            g.read32(drakan_region::guestAddress(drakan_layout::kActiveScreenPtr)) == 0 &&
                            g.read32(drakan_region::guestAddress(0x4fbafcu)) == 0 &&
                            g.read32(drakan_region::guestAddress(0x4fb730u)) != 0;
    return result;
}
} // namespace drakan_controlled_actor
