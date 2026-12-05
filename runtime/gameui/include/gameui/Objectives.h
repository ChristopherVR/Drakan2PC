// What Rynn is meant to do: the objectives the map ("M") and pause screens show, from two sources.
//
//   * The level's journal: the game's quest table (Snapshot::quests). Drakan 2 writes full sentences there ("Find Lady
//     Myschala at the palace in Surdana."); the table grows as quests are given, so a higher record is a newer one.
//   * Authored objectives: per level title, a list written for the screens (a pack's `story/objectives.ini`, or the
//     built-in table of a campaign whose levels carry no journal text, such as Order of the Flame, whose PC levels
//     only name their map markers). An authored objective can follow a journal / map record by its name: `done`
//     completes it when that record is completed, `after` keeps it hidden until that record is completed.
//
// gatherObjectives() merges both into one list and picks the current objective: the first open authored main
// objective, else the newest open journal objective. Engine neutral: plain text in, plain text out.
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace gameui {

struct Snapshot;

enum class OotfMilestone { None, EnterLair, ReleaseArokh };

struct AuthoredObjective {
    std::string text;      // the sentence shown ("Find the Troll Gate.")
    bool optional = false; // listed under Optional Objectives
    std::string done;      // journal / map record name that completes it ("Find Troll Gate"), empty = stays open
    std::string after;     // record name that must be completed before it is shown, empty = shown from the start
    std::string reached;   // enabled marker that completes a discovery objective
    std::string afterSeen; // enabled marker that reveals an objective
    uint32_t keyCode = 0;  // lock code of the key that completes an acquisition objective while carried
    OotfMilestone milestone = OotfMilestone::None;
    OotfMilestone afterMilestone = OotfMilestone::None;
};

struct LevelObjectives {
    std::string level; // level title as in the pack's `levels` ("OotF 04 - Grimstone Mines")
    std::vector<AuthoredObjective> objectives;
};

// The `story/objectives.ini` format:
//   ; comment (also #)
//   [OotF 04 - Grimstone Mines]
//   objective = Find Hider in the mines. | done = Find Hider
//   objective = Destroy the crystal power generator. | after = Find Hider | done = Destroy Crystal Power Gen
//   optional = Free the slaves held in the prisons.
// Keys: `objective` (main) and `optional`, in display order; the text ends at the first '|'; `done` / `after` name
// a record by its journal text or map caption (case and a final '.' do not matter). `reached` and `after_seen` use
// an enabled marker in place of a completed quest. `key` is the decimal lock code of an item Rynn must carry.
// `milestone` uses Order of the Flame campaign progress for completion (enter_lair or release_arokh).
// `after_milestone` reveals an objective when that milestone is reached.
// Unknown keys and lines outside a
// section are reported in `problems` and skipped. A later section with the same title replaces an earlier one.
std::vector<LevelObjectives> parseObjectivesIni(std::string_view text, std::vector<std::string>* problems = nullptr);
// The table entry of `level` (case-insensitive title), null when there is none.
const LevelObjectives* findLevelObjectives(const std::vector<LevelObjectives>& tables, std::string_view level);
// The built-in table of a campaign ("ootf"), empty for any other id (gameui/data/<id>-objectives.ini).
std::string_view builtinObjectivesIni(std::string_view campaign);
// Scope the map and pause lists to the converted level and recognize reached markers in the campaign journal.
void applyOotfObjectiveRules(Snapshot& snapshot, std::string_view level);

// One line of the merged list.
struct ObjectiveItem {
    std::string text;
    bool optional = false;
    bool done = false;
    bool authored = false;
    int id = -1;    // stable target id: the quest record index, or kAuthoredObjectiveId + i for an authored line
    int quest = -1; // the quest record behind it (its map marker), -1 = none
};
constexpr int kAuthoredObjectiveId = 10000;

struct ObjectiveList {
    std::vector<ObjectiveItem> items; // main before optional; within each open before completed, authored first
    int current = -1;                 // index into items of the current objective, -1 when nothing is open
    std::vector<int> linkedQuests;    // records owned by authored objectives, including hidden ones

    const ObjectiveItem* currentItem() const { return current >= 0 ? &items[static_cast<size_t>(current)] : nullptr; }
    int openCount() const;
};

// `fallback` names an objective without resident text (the location name), as objectiveLabel() does.
ObjectiveList gatherObjectives(const Snapshot& s, const std::string& fallback);

} // namespace gameui
