#pragma once

#include <array>
#include <cstdint>

class PS2Runtime;

namespace drakan_rift_boss {
void install(PS2Runtime& runtime);
std::array<uint32_t, 4> targetableHeads(const uint8_t* ram);
} // namespace drakan_rift_boss
