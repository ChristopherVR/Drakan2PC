#pragma once

#include <array>
#include <cstdint>

class PS2Runtime;

namespace drakan_rift_boss {
void setProjectiles(uint32_t chaos, uint32_t guided, uint32_t rapido);
void install(PS2Runtime& runtime);
std::array<uint32_t, 4> targetableHeads(const uint8_t* ram);
} // namespace drakan_rift_boss
