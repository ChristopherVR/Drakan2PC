#pragma once

#include <cstdint>

class PS2Runtime;
namespace drakan_input {
class IGuest;
}

namespace drakan_alwarren_flames {
void install(PS2Runtime& runtime);
void beforePadMgr(drakan_input::IGuest& input, uint8_t* ram, bool gameplay);
} // namespace drakan_alwarren_flames
