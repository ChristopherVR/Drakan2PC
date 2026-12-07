#pragma once

#include <cstdint>

struct ImDrawList;
struct ImFont;
namespace drakan_input {
struct FrameInput;
}

void drakanAndroidInstallTouch(int width, int height);
void drakanAndroidReadTouch(drakan_input::FrameInput& frame, uint32_t screen, int screenId, bool gameplay, bool dragon,
                            bool dead, bool physicalPadEnabled, uint16_t specialModifier);
void drakanAndroidReadUiTouch(drakan_input::FrameInput& frame);
void drakanAndroidDrawTouch(ImDrawList& draw, ImFont* font, int width, int height, bool hostMenu);
