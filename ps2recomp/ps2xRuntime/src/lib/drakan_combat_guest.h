#pragma once

#include <cstdint>

class PS2Runtime;

namespace drakan_input {
class IGuest;
}

namespace drakan_combat_guest {

inline constexpr uint32_t kPlayerDamage = 0x314ab0u;

bool installPlayerDamage(PS2Runtime& runtime);

// The native method loads effects and sounds, so run it on the guest scheduler.
bool postPlayerDamage(drakan_input::IGuest& guest, uint32_t playerData, uint32_t damage);

} // namespace drakan_combat_guest
