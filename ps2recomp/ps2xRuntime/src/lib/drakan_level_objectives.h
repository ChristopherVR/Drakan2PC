// Drakan: the authored objectives of the level being played (gameui/Objectives.h), for the modern map and pause
// screens. Sources, first match wins: the current campaign pack's `story/objectives.ini`, any other enabled pack's,
// then the built-in table of the current campaign (Order of the Flame: runtime/gameui/data/ootf-objectives.ini).
// The disc game has none: Drakan 2's levels write their objectives into the journal.
#pragma once
#include <string>
#include <utility>
#include <vector>

#include "gameui/Objectives.h"

namespace drakan_level_objectives {

// After the mod packs are loaded: every enabled pack's `story/objectives.ini` (`first` = pack id), in load order.
void setPackTables(const std::vector<std::pair<std::string, std::string>>& files);
// The objectives of `level` (the level title, the stem of the context's level path: "OotF 04 - Grimstone Mines") in
// the current game; empty when no table has the level. Any thread.
std::vector<gameui::AuthoredObjective> forLevel(const std::string& level);

} // namespace drakan_level_objectives
