#include "gameui/Objectives.h"

#include <algorithm>
#include <charconv>

#include "common/Text.h"
#include "gameui/Model.h"

// kOotfObjectivesIni: data/ootf-objectives.ini as a string (generated at configure time, CMakeLists.txt).
#include "gameui_builtin_objectives.inc"

namespace gameui {

using drakan::common::asciiLower;
using drakan::common::iequals;
using drakan::common::trim;

namespace {

// Record names compare without case, surrounding blanks or a final full stop ("Find Troll Gate" == "find troll gate.").
std::string nameKey(std::string_view s) {
    std::string k = asciiLower(trim(s));
    while (!k.empty() && (k.back() == '.' || k.back() == ' '))
        k.pop_back();
    return k;
}

bool recordNamed(const QuestEntry& q, const std::string& key) {
    return !key.empty() &&
           ((!q.text.empty() && nameKey(q.text) == key) || (!q.caption.empty() && nameKey(q.caption) == key));
}

const QuestEntry* findRecord(const Snapshot& s, const std::string& name) {
    const std::string key = nameKey(name);
    if (key.empty())
        return nullptr;
    for (const QuestEntry& q : s.quests)
        if (q.enabled && recordNamed(q, key))
            return &q;
    return nullptr;
}

bool milestoneReached(const Snapshot& s, OotfMilestone milestone) {
    switch (milestone) {
        case OotfMilestone::EnterLair:
            return s.ootfLairEntered;
        case OotfMilestone::ReleaseArokh:
            return s.ootfArokhReleased;
        case OotfMilestone::None:
            return true;
    }
    return false;
}

} // namespace

std::vector<LevelObjectives> parseObjectivesIni(std::string_view text, std::vector<std::string>* problems) {
    std::vector<LevelObjectives> out;
    LevelObjectives* cur = nullptr;
    int lineNo = 0;
    auto problem = [&](const std::string& what) {
        if (problems)
            problems->push_back("line " + std::to_string(lineNo) + ": " + what);
    };
    size_t pos = 0;
    while (pos <= text.size()) {
        const size_t end = std::min(text.find('\n', pos), text.size());
        std::string line = trim(text.substr(pos, end - pos));
        pos = end + 1;
        ++lineNo;
        if (lineNo == 1 && line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) // UTF-8 byte order mark
            line = trim(line.substr(3));
        if (line.empty() || line[0] == ';' || line[0] == '#')
            continue;
        if (line.front() == '[') {
            const size_t close = line.find(']');
            const std::string level = trim(line.substr(1, close == std::string::npos ? std::string::npos : close - 1));
            if (level.empty()) {
                problem("empty section title");
                cur = nullptr;
                continue;
            }
            auto same = std::find_if(out.begin(), out.end(), [&](const LevelObjectives& l) {
                return asciiLower(l.level) == asciiLower(level);
            });
            if (same != out.end()) {
                same->objectives.clear(); // a later section replaces an earlier one
                cur = &*same;
            } else {
                out.push_back({level, {}});
                cur = &out.back();
            }
            continue;
        }
        const size_t eq = line.find('=');
        if (eq == std::string::npos) {
            problem("expected 'objective = ...'");
            continue;
        }
        const std::string key = asciiLower(trim(line.substr(0, eq)));
        if (key != "objective" && key != "optional") {
            problem("unknown key '" + key + "'");
            continue;
        }
        if (!cur) {
            problem("objective outside a [level] section");
            continue;
        }
        AuthoredObjective o;
        o.optional = key == "optional";
        const std::string value = line.substr(eq + 1);
        size_t p = value.find('|');
        o.text = trim(value.substr(0, p));
        while (p != std::string::npos) {
            const size_t next = value.find('|', p + 1);
            const std::string part = value.substr(p + 1, next == std::string::npos ? std::string::npos : next - p - 1);
            p = next;
            const size_t peq = part.find('=');
            const std::string k = asciiLower(trim(part.substr(0, peq)));
            const std::string v = peq == std::string::npos ? std::string() : trim(part.substr(peq + 1));
            if (k == "done")
                o.done = v;
            else if (k == "after")
                o.after = v;
            else if (k == "reached")
                o.reached = v;
            else if (k == "after_seen")
                o.afterSeen = v;
            else if (k == "milestone" || k == "after_milestone") {
                auto& milestone = k == "milestone" ? o.milestone : o.afterMilestone;
                if (iequals(v, "enter_lair"))
                    milestone = OotfMilestone::EnterLair;
                else if (iequals(v, "release_arokh"))
                    milestone = OotfMilestone::ReleaseArokh;
                else
                    problem("unknown milestone '" + v + "'");
            } else if (k == "key") {
                uint32_t code = 0;
                const auto [ptr, ec] = std::from_chars(v.data(), v.data() + v.size(), code);
                if (ec == std::errc{} && ptr == v.data() + v.size() && code != 0)
                    o.keyCode = code;
                else
                    problem("invalid key lock code '" + v + "'");
            } else
                problem("unknown link '" + k + "'");
        }
        if (o.text.empty()) {
            problem("objective without text");
            continue;
        }
        cur->objectives.push_back(std::move(o));
    }
    return out;
}

const LevelObjectives* findLevelObjectives(const std::vector<LevelObjectives>& tables, std::string_view level) {
    const std::string key = asciiLower(trim(level));
    for (const LevelObjectives& l : tables)
        if (asciiLower(l.level) == key)
            return &l;
    return nullptr;
}

std::string_view builtinObjectivesIni(std::string_view campaign) {
    if (asciiLower(std::string(campaign)) == "ootf")
        return kOotfObjectivesIni;
    return {};
}

void applyOotfObjectiveRules(Snapshot& s, std::string_view level) {
    constexpr std::string_view lair = "OotF 10 - Succubus Lair";
    const auto regionIndex = [&](std::string_view title) {
        const auto region = std::find_if(s.regions.begin(), s.regions.end(),
                                         [&](const MapRegion& r) { return iequals(r.name, title); });
        return region == s.regions.end() ? -1 : region->index;
    };
    s.objectiveRegion = regionIndex(level);
    const bool islandsNight = iequals(level, "OotF 09 - Islands Night");
    const int lairRegion = regionIndex(lair);
    s.ootfLairEntered = iequals(level, lair) ||
                        (lairRegion >= 0 && std::any_of(s.quests.begin(), s.quests.end(), [&](const QuestEntry& q) {
                             return q.enabled && q.region == lairRegion;
                         }));
    // Volcanic's opening scene stops Arokh's actor updates. The rune cage release scene turns them back on.
    s.ootfArokhReleased = iequals(level, "OotF 11 - Volcanic") && s.linkedDragonRunning;

    static const auto markers = [] {
        std::vector<std::string> keys;
        for (const auto& level : parseObjectivesIni(builtinObjectivesIni("ootf")))
            for (const auto& objective : level.objectives)
                if (!objective.reached.empty())
                    keys.push_back(nameKey(objective.reached));
        return keys;
    }();
    for (QuestEntry& q : s.quests) {
        if (!q.enabled)
            continue;
        // The arrival timer plays the quest sound for the lair icon, so converted packs list it as a quest.
        if (islandsNight && s.showsObjectiveRegion(q.region) && recordNamed(q, "succ lair")) {
            q.type = 0;
            q.caption = "Succubus Lair";
        }
        const std::string text = nameKey(q.text), caption = nameKey(q.caption);
        q.discovered = std::find(markers.begin(), markers.end(), text) != markers.end() ||
                       std::find(markers.begin(), markers.end(), caption) != markers.end();
    }
}

int ObjectiveList::openCount() const {
    return static_cast<int>(std::count_if(items.begin(), items.end(), [](const ObjectiveItem& i) { return !i.done; }));
}

ObjectiveList gatherObjectives(const Snapshot& s, const std::string& fallback) {
    ObjectiveList out;
    std::vector<ObjectiveItem> authored, journal;
    for (size_t i = 0; i < s.authored.size(); ++i) {
        const AuthoredObjective& a = s.authored[i];
        const QuestEntry* q = findRecord(s, a.reached.empty() ? a.done : a.reached);
        if (q)
            out.linkedQuests.push_back(q->index);
        if (!a.after.empty()) {
            const QuestEntry* gate = findRecord(s, a.after);
            if (!gate || !gate->completed)
                continue; // not reached yet
        }
        if ((!a.afterSeen.empty() && !findRecord(s, a.afterSeen)) || !milestoneReached(s, a.afterMilestone))
            continue;
        ObjectiveItem it;
        it.text = a.text;
        it.optional = a.optional;
        it.authored = true;
        it.id = kAuthoredObjectiveId + static_cast<int>(i);
        if (q) {
            it.done = !a.reached.empty() || q->completed;
            it.quest = q->index;
        }
        if (a.keyCode && std::find(s.heldKeyCodes.begin(), s.heldKeyCodes.end(), a.keyCode) != s.heldKeyCodes.end())
            it.done = true;
        if (a.milestone != OotfMilestone::None)
            it.done = milestoneReached(s, a.milestone);
        authored.push_back(std::move(it));
    }
    for (const QuestEntry& q : s.quests) {
        if (!q.listed() || !s.showsObjectiveRegion(q.region) ||
            std::find(out.linkedQuests.begin(), out.linkedQuests.end(), q.index) != out.linkedQuests.end())
            continue;
        ObjectiveItem it;
        it.text = objectiveLabel(s, q, fallback);
        it.optional = q.optional;
        it.done = q.done();
        it.id = q.index;
        it.quest = q.index;
        journal.push_back(std::move(it));
    }
    // The current objective, in this order: the first open authored main objective (authors list them in the order
    // they are met); the newest open journal entry that names the location ("... the Brotherhood of the Eternal
    // Word's catacombs." in the Catacombs); the newest open main journal entry (the table grows as quests are
    // given); the newest open optional one; an open authored optional objective.
    const ObjectiveItem* pick = nullptr;
    for (const ObjectiveItem& it : authored)
        if (!it.done && !it.optional) {
            pick = &it;
            break;
        }
    const auto resident = [&](int quest) {
        return std::any_of(s.quests.begin(), s.quests.end(),
                           [&](const QuestEntry& q) { return q.index == quest && !q.text.empty(); });
    };
    const std::string place = asciiLower(trim(fallback));
    if (place.size() >= 4)
        for (auto it = journal.rbegin(); !pick && it != journal.rend(); ++it)
            if (!it->done && resident(it->quest) && asciiLower(it->text).find(place) != std::string::npos)
                pick = &*it;
    for (int optional = 0; optional < 2 && !pick; ++optional)
        for (auto it = journal.rbegin(); !pick && it != journal.rend(); ++it)
            if (!it->done && it->optional == (optional == 1))
                pick = &*it;
    for (const ObjectiveItem& it : authored)
        if (!pick && !it.done)
            pick = &it;
    const int pickId = pick ? pick->id : -1;
    for (int optional = 0; optional < 2; ++optional)
        for (int done = 0; done < 2; ++done)
            for (const std::vector<ObjectiveItem>* src : {&authored, &journal})
                for (const ObjectiveItem& it : *src)
                    if (it.optional == (optional == 1) && it.done == (done == 1)) {
                        if (it.id == pickId)
                            out.current = static_cast<int>(out.items.size());
                        out.items.push_back(it);
                    }
    return out;
}

} // namespace gameui
