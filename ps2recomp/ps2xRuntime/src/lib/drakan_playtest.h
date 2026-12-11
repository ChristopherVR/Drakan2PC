// Drakan: editor play test (docs/reference/modding.md "Play test"). The level editor's "Play from here" starts the game
// on the open level with DRAKAN_START_LEVEL and asks for the player to stand somewhere else:
//   DRAKAN_PLAYTEST_POS="x y z [yaw]"   game units; yaw in radians (0 faces -z, -pi/2 faces +x; measured 2026-11-01),
//   optional.
// Once the level is up and the player is under control the player is moved there at a frame boundary (the same write
// the arena's spawn placement uses: player+0x14.., then the engine's own re-filing into its collision cell). The engine
// puts a player back when no floor is resident at a far target, so the placement is checked and repeated a few times.
// PAL only (uses the generic player pointer at engine+0x4b0); compiled with the GS renderer like drakan_arena.
#pragma once

#include <cstdint>

namespace drakan_input {
class IGuest;
}

namespace drakan_playtest {

// EE thread, every PadMgr_Update (after drakan_arena::beforePadMgr). Handles actor placement and playtest controls.
void beforePadMgr(drakan_input::IGuest& guest, uint8_t* rdram);

// Input-script `place x y z [yaw]` (test aid): move the controlled actor again later in the run, with the same rules
// as DRAKAN_PLAYTEST_POS (checked, repeated, then held). EE thread (the input glue, same thread as beforePadMgr).
void requestPlace(const float pos[3], float yaw, bool hasYaw);

// Pure parser for the environment value (unit tested): up to four floats separated by spaces or commas.
bool parsePose(const char* text, float pos[3], float& yaw, bool& hasYaw);

// DRAKAN_FAST_START=1 (the editor's Play, with DRAKAN_START_LEVEL): true once, the first time the title menu asks, so
// it starts New Game at once instead of waiting for the next auto-press tap. Any thread.
bool takeTitleNewGame();

} // namespace drakan_playtest
