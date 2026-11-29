#pragma once

#include "drakan_pose_mirror.h"

class PS2Runtime;

namespace drakan_ladder {
void install(PS2Runtime& runtime);

// Active ladder handle for the native Grotto climb. Returns zero outside that climb.
uint32_t grottoLadder(const uint8_t* ram, uint32_t player);
uint32_t grottoPlayer(const uint8_t* ram, uint32_t model);

using Pose = drakan_dual_wield::pose::Affine;
bool alignPose(const uint8_t* ram, uint32_t player, uint32_t clip, float time, Pose (&joints)[65]);
float rootMotionScale(uint32_t clip);
} // namespace drakan_ladder
