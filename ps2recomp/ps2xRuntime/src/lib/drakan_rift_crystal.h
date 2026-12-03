#pragma once

#include <cstdint>

class PS2Runtime;
struct R5900Context;

namespace drakan_rift_crystal {
void install(PS2Runtime& runtime);
bool restoreVisibility(uint8_t* ram, R5900Context& ctx, PS2Runtime& runtime, uint32_t toggler, uint32_t state);
} // namespace drakan_rift_crystal
