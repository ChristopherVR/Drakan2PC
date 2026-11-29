#include "drakan_level_objectives.h"

#include <cstdio>
#include <mutex>

#include "drakan_game.h"

namespace drakan_level_objectives {

namespace {

struct PackTable {
    std::string pack;
    std::vector<gameui::LevelObjectives> levels;
};

std::mutex g_m;
std::vector<PackTable> g_packs;
std::vector<gameui::LevelObjectives> g_ootf; // built-in, parsed on first use
bool g_ootfParsed = false;

} // namespace

void setPackTables(const std::vector<std::pair<std::string, std::string>>& files) {
    std::vector<PackTable> packs;
    for (const auto& [pack, text] : files) {
        std::vector<std::string> problems;
        PackTable t{pack, gameui::parseObjectivesIni(text, &problems)};
        for (const std::string& p : problems)
            std::fprintf(stderr, "[objectives] mod %s: story/objectives.ini %s (skipped)\n", pack.c_str(), p.c_str());
        std::fprintf(stderr, "[objectives] mod %s: %zu level(s)\n", pack.c_str(), t.levels.size());
        packs.push_back(std::move(t));
    }
    std::lock_guard<std::mutex> l(g_m);
    g_packs = std::move(packs);
}

std::vector<gameui::AuthoredObjective> forLevel(const std::string& level) {
    if (level.empty())
        return {};
    const std::string mod = drakan_game::currentModId();
    const bool ootf = drakan_game::current() == drakan_game::Game::Ootf;
    std::lock_guard<std::mutex> l(g_m);
    for (int pass = 0; pass < 2; ++pass) // the current campaign's pack first, then the others in load order
        for (const PackTable& t : g_packs)
            if ((t.pack == mod) == (pass == 0))
                if (const gameui::LevelObjectives* lo = gameui::findLevelObjectives(t.levels, level))
                    return lo->objectives;
    if (!ootf)
        return {};
    if (!g_ootfParsed) {
        std::vector<std::string> problems;
        g_ootf = gameui::parseObjectivesIni(gameui::builtinObjectivesIni("ootf"), &problems);
        for (const std::string& p : problems)
            std::fprintf(stderr, "[objectives] built-in ootf table %s (skipped)\n", p.c_str());
        g_ootfParsed = true;
    }
    if (const gameui::LevelObjectives* lo = gameui::findLevelObjectives(g_ootf, level))
        return lo->objectives;
    return {};
}

} // namespace drakan_level_objectives
