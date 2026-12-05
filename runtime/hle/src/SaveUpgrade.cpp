#include "hle/SaveUpgrade.h"
#include "hle/ModPack.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include "common/Text.h"

namespace hle::mods {

using drakan::common::asciiLower;
using drakan::common::trim;
namespace {
constexpr size_t kNpcWeaponRef = 0x6c;
constexpr u32 kEmptyWeapon = 0xffffffffu;
constexpr size_t kSavedItemType = 0x56;
constexpr size_t kSavedItemOverrides = 0x5c;
constexpr size_t kMeleeSaveMinSize = 590;
constexpr size_t kLegacyMeleeSaveMinSize = 594;
constexpr size_t kMeleeChargesFromEnd = 0x7c;
constexpr u32 kSaveStatsKey = 0x739acd45u;

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    size_t pos = 0;
    while (true) {
        const size_t end = s.find(sep, pos);
        out.push_back(trim(s.substr(pos, end == std::string::npos ? std::string::npos : end - pos)));
        if (end == std::string::npos)
            return out;
        pos = end + 1;
    }
}
std::vector<std::string> words(const std::string& s) {
    std::vector<std::string> out;
    size_t pos = 0;
    while (pos < s.size()) {
        const size_t a = s.find_first_not_of(" \t", pos);
        if (a == std::string::npos)
            break;
        const size_t b = s.find_first_of(" \t", a);
        out.push_back(s.substr(a, b == std::string::npos ? std::string::npos : b - a));
        pos = b == std::string::npos ? s.size() : b;
    }
    return out;
}
bool toU32(const std::string& s, int base, u32& out) {
    if (s.empty() || s[0] == '-' || s[0] == '+')
        return false;
    char* end = nullptr;
    const unsigned long long v = std::strtoull(s.c_str(), &end, base);
    if (!end || *end || v > 0xFFFFFFFFull)
        return false;
    out = static_cast<u32>(v);
    return true;
}
bool toFloat(const std::string& s, float& out) {
    if (s.empty())
        return false;
    char* end = nullptr;
    out = std::strtof(s.c_str(), &end);
    return end && !*end;
}
u32 rd32(const u8* p) {
    return static_cast<u32>(p[0]) | static_cast<u32>(p[1]) << 8 | static_cast<u32>(p[2]) << 16 |
           static_cast<u32>(p[3]) << 24;
}
u16 rd16(const u8* p) {
    return static_cast<u16>(p[0] | p[1] << 8);
}
void wr32(std::vector<u8>& v, size_t at, u32 x) {
    for (size_t i = 0; i < 4; ++i)
        v[at + i] = static_cast<u8>(x >> (8 * i));
}

// Saved object overrides precede the fixed melee tail. The index list follows the parameter data words.
u32 savedWeaponCharges(const std::vector<u8>& data, const SaveRevisionRule& rule, size_t tail) {
    const u32 count = rd32(&data[kSavedItemOverrides]);
    if (!count)
        return rule.defaultCharges;
    const u32 words = rd32(&data[kSavedItemOverrides + 4]);
    constexpr size_t values = kSavedItemOverrides + 8;
    if (words < count || static_cast<u64>(values) + 4ull * words + 2ull * count > tail)
        return 0;
    const size_t fields = values + 4 * static_cast<size_t>(words);
    for (size_t i = 0; i < count; ++i)
        if (rd16(&data[fields + 2 * i]) == rule.chargeField)
            return rd32(&data[values + 4 * i]);
    return rule.defaultCharges;
}
bool readDatabases(const std::vector<u8>& data, std::vector<std::string>& databases) {
    if (data.size() < 4)
        return false;
    const u32 count = rd32(data.data());
    size_t pos = 4;
    for (u32 i = 0; i < count; ++i) {
        if (data.size() - pos < 2)
            return false;
        const u16 size = rd16(&data[pos]);
        pos += 2;
        if (size == 0 || size > data.size() - pos)
            return false;
        std::string name(reinterpret_cast<const char*>(&data[pos]), size);
        name.erase(std::find(name.begin(), name.end(), '\0'), name.end());
        std::replace(name.begin(), name.end(), '\\', '/');
        databases.push_back(asciiLower(std::move(name)));
        pos += size;
    }
    return pos == data.size();
}

constexpr size_t kInventoryColumns = 8, kInventoryRows = 3, kInventoryCells = kInventoryColumns * kInventoryRows;
constexpr size_t kInventoryCellSize = 16, kInventoryHandle = 8, kItemSelfGap = 0xe0;
constexpr u32 kEmptyCell = 0xffffffffu, kBellHammerClass = 0x425f, kBellDetector = 6167;
constexpr u32 kRiftCrystalClass = 0x4397, kVolcanicRunebladeClass = 0x46b4;
constexpr u32 kRynnResource = 0xa50;

// True when the item record names `handle` as itself (two copies, kItemSelfGap apart).
bool namesSelf(const std::vector<u8>& item, u32 handle) {
    for (size_t p = 0; p + kItemSelfGap + 4 <= item.size(); ++p)
        if (rd32(&item[p]) == handle && rd32(&item[p + kItemSelfGap]) == handle)
            return true;
    return false;
}

struct GridHit {
    size_t grid = 0, origin = 0; // grid 0: the item is not in a recognised grid
    bool equipped = false;
    std::array<u32, kInventoryCells> handles{};
};

// The raw inventory grid of a Rynn record that holds `item`. An item found in two cells is not trusted.
GridHit findInGrid(const std::vector<u8>& rynn, const std::vector<u8>& item) {
    constexpr size_t gridSize = kInventoryCells * kInventoryCellSize;
    GridHit hit;
    for (size_t at = 0x40; at + gridSize <= rynn.size(); at += 2) {
        const u32 selected = rd32(&rynn[at - 0x10]);
        if (rd32(&rynn[at - 4]) != kEmptyCell || rd32(&rynn[at - 0x14]) != kEmptyCell ||
            (selected != kEmptyCell && selected > 0x1c) || rd32(&rynn[at - 0xc]) > 2)
            continue;
        bool valid = true;
        size_t target = kInventoryCells;
        for (size_t i = 0; i < kInventoryCells; ++i) {
            const u8* cell = &rynn[at + i * kInventoryCellSize];
            const u32 handle = rd32(cell + kInventoryHandle);
            hit.handles[i] = handle;
            if (rd32(cell) > 1 || rd32(cell + 4) > 1 ||
                (handle > 0x53 && (handle <= 0x600000 || handle >= 0x10000000 || handle % 16))) {
                valid = false;
                break;
            }
            if (handle <= 0x53 || !namesSelf(item, handle))
                continue;
            if (target != kInventoryCells)
                return {};
            target = i;
            hit.equipped = rd32(cell) || rd32(cell + 4);
        }
        if (valid && target < kInventoryCells) {
            hit.grid = at;
            hit.origin = target;
            return hit;
        }
    }
    return {};
}

// A Rynn record has both a raw grid (row-major, with continuation markers) and a column-major stream of save slots.
// The native loader rebuilds the grid from the latter. Keep every saved actor slot in place when removing an item.
bool clearCarriedKey(std::vector<u8>& rynn, const std::vector<u8>& key, u32 keySlot, size_t records) {
    constexpr size_t gridSize = kInventoryCells * kInventoryCellSize;
    const GridHit hit = findInGrid(rynn, key);
    if (!hit.grid || hit.equipped)
        return false;
    const size_t grid = hit.grid, origin = hit.origin;
    const auto& handles = hit.handles;
    // A quest key has only its raw inventory reference. Decline an unfamiliar layout with extra references.
    for (size_t at = 0; at + 4 <= rynn.size(); at += 2)
        if (rd32(&rynn[at]) == handles[origin] && at != grid + origin * kInventoryCellSize + kInventoryHandle)
            return false;
    size_t word = 0;
    for (size_t at = grid + gridSize; at + 4 * kInventoryCells <= rynn.size(); at += 2) {
        size_t cursor = at, target = 0;
        bool valid = true;
        for (size_t i = 0; i < kInventoryCells && valid; ++i) {
            const size_t cell = (i % kInventoryRows) * kInventoryColumns + i / kInventoryRows;
            if (cursor + 4 > rynn.size()) {
                valid = false;
                break;
            }
            const u32 slot = rd32(&rynn[cursor]);
            if (handles[cell] <= 0x53) {
                valid = slot == kEmptyCell;
                cursor += 4;
            } else {
                valid = slot < records && (slot == keySlot) == (cell == origin) && cursor + 8 <= rynn.size() &&
                        rd32(&rynn[cursor + 4]) > 0 && rd32(&rynn[cursor + 4]) <= 0x23;
                if (cell == origin)
                    target = cursor;
                cursor += 8;
            }
        }
        if (!valid)
            continue;
        if (word)
            return false;
        word = target;
    }
    if (!word)
        return false;
    for (size_t i = 0; i < kInventoryCells; ++i) {
        const u32 marker = handles[i];
        const bool continuation = marker > 0 && marker <= 0x53 && i % kInventoryColumns >= marker / 10 &&
                                  i / kInventoryColumns >= marker % 10 &&
                                  i - marker / 10 - marker % 10 * kInventoryColumns == origin;
        if (i == origin || continuation)
            std::fill_n(rynn.begin() + grid + i * kInventoryCellSize, kInventoryCellSize, 0);
    }
    wr32(rynn, word, kEmptyCell);
    rynn.erase(rynn.begin() + word + 4, rynn.begin() + word + 8);
    return true;
}
} // namespace

bool parseSaveRevisionRule(const std::string& line, SaveRevisionRule::Kind kind, SaveRevisionRule& out) {
    const std::vector<std::string> f = split(line, '|');
    SaveRevisionRule r;
    r.kind = kind;
    u32 rev = 0;
    if (f.size() < 3 || !toU32(f[0], 10, rev) || rev == 0 || rev > 1000000 || f[1].empty())
        return false;
    r.revision = static_cast<int>(rev);
    r.level = f[1];
    if (kind == SaveRevisionRule::Kind::RestoreWeaponCharges) {
        const auto values = words(f[2]);
        u32 classId = 0, field = 0, charges = 0, minSize = 0;
        if (f.size() != 3 || f[1] != "*" || values.size() < 3 || values.size() > 4 || !toU32(values[0], 16, classId) ||
            classId == 0 || classId > 0xffff || !toU32(values[1], 10, field) || field > 0xffff ||
            !toU32(values[2], 10, charges) || charges > 0x7fffffffu ||
            (values.size() == 4 && (!toU32(values[3], 10, minSize) || minSize < kMeleeSaveMinSize || minSize > 0xffff)))
            return false;
        r.fromClass = static_cast<u16>(classId);
        r.chargeField = static_cast<u16>(field);
        r.defaultCharges = charges;
        r.minWeaponRecordSize = static_cast<u16>(minSize);
    } else if (kind == SaveRevisionRule::Kind::ReclassObjects || kind == SaveRevisionRule::Kind::RestoreNpcWeapons) {
        const std::vector<std::string> cls = f.size() == 4 ? words(f[3]) : std::vector<std::string>();
        u32 id = 0, from = 0, to = 0;
        if (f.size() != 4 || !toU32(f[2], 10, id) || id == 0 || cls.size() != 2 || !toU32(cls[0], 16, from) ||
            !toU32(cls[1], 16, to) || !from || !to || from > 0xFFFF || to > 0xFFFF ||
            (kind == SaveRevisionRule::Kind::ReclassObjects && from == to))
            return false;
        r.ids.push_back(id);
        r.needs.push_back(0);
        r.fromClass = static_cast<u16>(from);
        r.toClass = static_cast<u16>(to);
    } else if (kind != SaveRevisionRule::Kind::ReplaceEffects) {
        if (f.size() != 3)
            return false;
        for (const std::string& w : words(f[2])) {
            const size_t at = w.find('@');
            u32 id = 0, need = 0;
            if (!toU32(w.substr(0, at), 10, id) || id == 0 ||
                (at != std::string::npos &&
                 (kind != SaveRevisionRule::Kind::AddObjects || !toU32(w.substr(at + 1), 10, need) || need == 0)))
                return false;
            r.ids.push_back(id);
            r.needs.push_back(need);
        }
        if (r.ids.size() < (kind == SaveRevisionRule::Kind::RelinkPowerUps ? 2u : 1u))
            return false;
    } else {
        const std::vector<std::string> xz = f.size() == 4 ? words(f[3]) : std::vector<std::string>();
        const std::vector<std::string> cls = words(f[2]);
        u32 from = 0, to = 0;
        if (f.size() != 4 || cls.size() != 2 || !toU32(cls[0], 16, from) || !toU32(cls[1], 16, to) || !from || !to ||
            from > 0xFFFF || to > 0xFFFF || from == to || xz.size() != 2 || !toFloat(xz[0], r.x) ||
            !toFloat(xz[1], r.z))
            return false;
        r.fromClass = static_cast<u16>(from);
        r.toClass = static_cast<u16>(to);
    }
    out = std::move(r);
    return true;
}

std::string formatSaveRevisionRule(const SaveRevisionRule& r) {
    std::string s = std::to_string(r.revision) + " | " + r.level + " | ";
    if (r.kind == SaveRevisionRule::Kind::RestoreWeaponCharges) {
        char classId[8];
        std::snprintf(classId, sizeof classId, "%x", static_cast<unsigned>(r.fromClass));
        s += std::string(classId) + " " + std::to_string(r.chargeField) + " " + std::to_string(r.defaultCharges);
        if (r.minWeaponRecordSize)
            s += " " + std::to_string(r.minWeaponRecordSize);
        return s;
    }
    if (r.kind == SaveRevisionRule::Kind::ReclassObjects || r.kind == SaveRevisionRule::Kind::RestoreNpcWeapons) {
        char b[64];
        std::snprintf(b, sizeof b, "%u | %x %x", r.ids.empty() ? 0u : r.ids[0], r.fromClass, r.toClass);
        return s + b;
    }
    if (r.kind != SaveRevisionRule::Kind::ReplaceEffects) {
        for (size_t i = 0; i < r.ids.size(); ++i) {
            s += (i ? " " : "") + std::to_string(r.ids[i]);
            if (i < r.needs.size() && r.needs[i])
                s += "@" + std::to_string(r.needs[i]);
        }
        return s;
    }
    char b[64];
    std::snprintf(b, sizeof b, "%x %x | %.0f %.0f", r.fromClass, r.toClass, static_cast<double>(r.x),
                  static_cast<double>(r.z));
    return s + b;
}

bool ruleLevelMatches(const std::string& ruleLevel, const std::string& saveStem) {
    const std::string want = asciiLower(trim(saveStem)), have = asciiLower(trim(ruleLevel));
    if (want.empty())
        return false;
    if (want == have)
        return true;
    return saveStem.size() >= 24 && have.compare(0, want.size(), want) == 0;
}

std::vector<const SaveRevisionRule*> rulesFor(const std::vector<SaveRevisionRule>& rules, SaveRevisionRule::Kind kind,
                                              const std::string& saveStem, int saveRevision) {
    std::vector<const SaveRevisionRule*> out;
    for (const SaveRevisionRule& r : rules)
        if (r.kind == kind && r.revision > saveRevision &&
            (kind == SaveRevisionRule::Kind::RestoreWeaponCharges || ruleLevelMatches(r.level, saveStem)))
            out.push_back(&r);
    return out;
}

bool upgradeSave(const std::vector<u8>& in, const std::vector<const SaveRevisionRule*>& rules, std::vector<u8>& out,
                 SaveUpgradeReport& report, std::string& err, std::span<const SaveClassRemap> remaps,
                 const SaveVisibilityRepair* visibility, OotfBellProgress bell, OotfRiftCrystalProgress crystal) {
    out.clear();
    report = {};
    std::vector<std::pair<u32, u32>> ids; // (id, required id or 0)
    std::vector<const SaveRevisionRule*> replace, relink, reclass, restoreWeapons;
    std::map<u16, const SaveRevisionRule*> chargeRules;
    std::vector<u32> togglers;
    for (const SaveRevisionRule* r : rules) {
        if (r->kind == SaveRevisionRule::Kind::ReclassObjects)
            reclass.push_back(r);
        else if (r->kind == SaveRevisionRule::Kind::RestoreNpcWeapons)
            restoreWeapons.push_back(r);
        else if (r->kind == SaveRevisionRule::Kind::RestoreWeaponCharges)
            chargeRules.try_emplace(r->fromClass, r);
        else if (r->kind == SaveRevisionRule::Kind::AddObjects)
            for (size_t i = 0; i < r->ids.size(); ++i)
                ids.emplace_back(r->ids[i], i < r->needs.size() ? r->needs[i] : 0u);
        else if (r->kind == SaveRevisionRule::Kind::ResetTogglers)
            togglers.insert(togglers.end(), r->ids.begin(), r->ids.end());
        else
            (r->kind == SaveRevisionRule::Kind::ReplaceEffects ? replace : relink).push_back(r);
    }
    if (in.size() < 16 || std::memcmp(in.data(), "SRSC", 4) != 0) {
        err = "not an SRSC container";
        return false;
    }
    const u32 idx = rd32(&in[6]), cnt = rd32(&in[10]);
    if (idx < 16 || idx > in.size() || static_cast<u64>(cnt) * 14 > in.size() - idx) {
        err = "index out of range";
        return false;
    }
    struct Ent {
        u16 type, id, sub;
        u32 off, size;
    };
    std::vector<Ent> ents;
    size_t records = 0;
    int statics = -1, pairs = -1, dbs = -1;
    for (u32 i = 0; i < cnt; ++i) {
        const u8* q = &in[static_cast<size_t>(idx) + static_cast<size_t>(i) * 14];
        const Ent e{rd16(q), rd16(q + 2), rd16(q + 4), rd32(q + 6), rd32(q + 10)};
        if (static_cast<u64>(e.off) + e.size > idx) {
            err = "entry outside the data region";
            return false;
        }
        if (e.type == 0x102)
            ++records;
        if (e.type == 0x22)
            dbs = static_cast<int>(ents.size());
        if (e.type == 0x24 || e.type == 0x21) {
            int& at = e.type == 0x24 ? statics : pairs;
            if (at >= 0) {
                err = "more than one object table";
                return false;
            }
            at = static_cast<int>(ents.size());
        }
        ents.push_back(e);
    }
    if (statics < 0 || pairs < 0) {
        err = "no object tables (0x24 / 0x21)";
        return false;
    }
    const Ent se = ents[static_cast<size_t>(statics)];
    const Ent pe = ents[static_cast<size_t>(pairs)];
    std::vector<u8> st, pd;
    if (!unzlib(&in[se.off], se.size, st) || !unzlib(&in[pe.off], pe.size, pd)) {
        err = "object tables do not inflate";
        return false;
    }
    if (st.size() < 4 || st.size() != 4 + 4 * static_cast<size_t>(rd32(st.data()))) {
        err = "unexpected 0x24 layout";
        return false;
    }
    const u32 nStatic = rd32(st.data());
    if (pd.size() < 16) {
        err = "unexpected 0x21 layout";
        return false;
    }
    const u32 total = rd32(pd.data()), nPairs = rd32(&pd[12]);
    if (16 + 8 * static_cast<u64>(nPairs) > pd.size() || total != records + nStatic) {
        err = "0x21 does not match the records and the 0x24 table";
        return false;
    }
    std::vector<std::pair<u32, u32>> list;
    list.reserve(nPairs + ids.size());
    std::vector<bool> slotNamed(total, false);
    for (u32 i = 0; i < nPairs; ++i) {
        list.emplace_back(rd32(&pd[16 + 8 * static_cast<size_t>(i)]), rd32(&pd[20 + 8 * static_cast<size_t>(i)]));
        if (list.back().second < total)
            slotNamed[list.back().second] = true;
    }
    const auto named = [&](u32 id) {
        return std::any_of(list.begin(), list.end(), [&](const auto& p) { return p.first == id; });
    };
    for (const auto& [id, need] : ids)
        if (!named(id) && (!need || named(need)) &&
            std::find(report.added.begin(), report.added.end(), id) == report.added.end())
            report.added.push_back(id);
    std::vector<SrscPatch> patches;
    const bool bellRang = bell == OotfBellProgress::PastRiftEntrance ||
                          (bell == OotfBellProgress::Islands &&
                           std::find(list.begin(), list.end(), std::pair{kBellDetector, kEmptyCell}) != list.end());
    if ((bellRang || crystal != OotfRiftCrystalProgress::Unchecked) && dbs >= 0) {
        const Ent& databases = ents[static_cast<size_t>(dbs)];
        std::vector<std::string> names;
        std::vector<u8> bytes;
        if (unzlib(&in[databases.off], databases.size, bytes) && readDatabases(bytes, names)) {
            const Ent* player = nullptr;
            std::vector<u8> rynn;
            std::vector<std::pair<u32, std::vector<u8>>> hammers, crystals;
            std::vector<std::vector<u8>> blades;
            for (const Ent& e : ents) {
                if (e.type != 0x102 || !e.id || e.id > records || !unzlib(&in[e.off], e.size, bytes) ||
                    bytes.size() < 12)
                    continue;
                const u32 resource = rd32(bytes.data()), db = resource >> 16, cls = resource & 0xffffu;
                const bool resources = db < names.size() && names[db].ends_with("/resources/resources");
                // Only the 0x1000 bit of the low half of Rynn's record tag is fixed; the rest are her object flags.
                if (resource == kRynnResource && (rd16(&bytes[8]) & 0xff00) == 0x1000) {
                    if (player) {
                        player = nullptr;
                        break;
                    }
                    player = &e;
                    rynn = std::move(bytes);
                } else if (bellRang && cls == kBellHammerClass && resources && bytes.size() > kSavedItemType + 1 &&
                           rd16(&bytes[kSavedItemType]) == 0xa) {
                    hammers.emplace_back(e.id - 1u, std::move(bytes));
                } else if (crystal != OotfRiftCrystalProgress::Unchecked && resources && cls == kRiftCrystalClass) {
                    crystals.emplace_back(e.id - 1u, std::move(bytes));
                } else if (crystal == OotfRiftCrystalProgress::IfRunebladeCarried && resources &&
                           cls == kVolcanicRunebladeClass) {
                    blades.push_back(std::move(bytes));
                }
            }
            if (player) {
                for (const auto& [slot, hammer] : hammers)
                    report.bellHammersRemoved += clearCarriedKey(rynn, hammer, slot, records);
                // The Rift Crystal becomes part of the Runeblade when Rynn takes the blade (a story change).
                const bool spent = crystal == OotfRiftCrystalProgress::PastRunebladePickup ||
                                   std::any_of(blades.begin(), blades.end(), [&](const std::vector<u8>& blade) {
                                       return findInGrid(rynn, blade).grid != 0;
                                   });
                if (spent)
                    for (const auto& [slot, item] : crystals)
                        report.riftCrystalsRemoved += clearCarriedKey(rynn, item, slot, records);
                if (report.bellHammersRemoved || report.riftCrystalsRemoved)
                    patches.push_back({player->type, player->id, player->sub, zlibStored(rynn), false});
            }
        }
    }
    if (!remaps.empty()) {
        std::vector<std::string> databases;
        std::vector<u8> d;
        if (dbs < 0 || !unzlib(&in[ents[dbs].off], ents[dbs].size, d) || !readDatabases(d, databases)) {
            err = "could not read the save's database table (0x22)";
            return false;
        }
        for (const Ent& e : ents) {
            if (e.type != 0x102)
                continue;
            if (!unzlib(&in[e.off], e.size, d) || d.size() < 4) {
                err = "could not read a saved class record (0x102)";
                return false;
            }
            const u32 word = rd32(d.data()), db = word >> 16;
            if (db >= databases.size()) {
                err = "saved class names an unknown database";
                return false;
            }
            for (const SaveClassRemap& remap : remaps) {
                if ((word & 0xFFFF) != remap.from || !databases[db].ends_with(remap.database))
                    continue;
                u16 to = remap.to;
                // A later revision may reclass this placed object again. Apply both transitions to one record.
                for (const auto* rule : reclass) {
                    if (rule->fromClass != to || rule->ids.empty())
                        continue;
                    const bool sameObject = std::any_of(list.begin(), list.end(), [&](const auto& pair) {
                        return pair.first == rule->ids.front() && pair.second < records && pair.second + 1 == e.id;
                    });
                    if (sameObject) {
                        to = rule->toClass;
                        ++report.reclassed;
                        break;
                    }
                }
                wr32(d, 0, (word & 0xFFFF0000u) | to);
                patches.push_back({e.type, e.id, e.sub, zlibStored(d), false});
                ++report.reclassified;
                break;
            }
        }
    }
    // Spawned records (no pair names their slot = record id - 1) of a replaced class near the rule's spot.
    if (!replace.empty())
        for (const Ent& e : ents) {
            if (e.type != 0x102 || e.id == 0 || e.id > total || slotNamed[e.id - 1u])
                continue;
            std::vector<u8> d;
            if (!unzlib(&in[e.off], e.size, d) || d.size() < 24)
                continue;
            const u32 word = rd32(d.data());
            float x, z;
            std::memcpy(&x, &d[12], 4);
            std::memcpy(&z, &d[20], 4);
            for (const SaveRevisionRule* r : replace)
                if ((word & 0xFFFF) == r->fromClass && std::fabs(x - r->x) <= kEffectRadius &&
                    std::fabs(z - r->z) <= kEffectRadius) {
                    wr32(d, 0, (word & 0xFFFF0000u) | r->toClass);
                    patches.push_back({e.type, e.id, e.sub, zlibStored(d), false});
                    ++report.replaced;
                    break;
                }
        }
    // Dragons: the slots of the power-ups (named by a pair, or appended above) back into the emptied link list.
    std::map<u32, u32> slotOf;
    for (const auto& [id, slot] : list)
        slotOf.emplace(id, slot);
    for (size_t i = 0; i < report.added.size(); ++i)
        slotOf.emplace(report.added[i], total + static_cast<u32>(i));
    const auto recordFor = [&](u32 id) {
        const auto slot = slotOf.find(id);
        if (slot == slotOf.end() || slot->second >= records)
            return ents.end();
        return std::find_if(ents.begin(), ents.end(),
                            [&](const Ent& e) { return e.type == 0x102 && e.id == slot->second + 1; });
    };
    // Dynamic scenery can retain a hidden bit after its startup visibility was corrected in the level.
    if (visibility && dbs >= 0) {
        const auto slot = slotOf.find(visibility->object);
        if (slot != slotOf.end() && slot->second < records) {
            const auto e = std::find_if(ents.begin(), ents.end(),
                                        [&](const Ent& x) { return x.type == 0x102 && x.id == slot->second + 1; });
            const Ent& db = ents[static_cast<size_t>(dbs)];
            std::vector<std::string> databases;
            std::vector<u8> d, names;
            if (e != ents.end() && unzlib(&in[e->off], e->size, d) && d.size() >= 12 &&
                unzlib(&in[db.off], db.size, names) && readDatabases(names, databases)) {
                const u32 resource = rd32(d.data()), database = resource >> 16;
                const u32 flags = rd32(&d[8]);
                if ((resource & 0xffffu) == visibility->classId && database < databases.size() &&
                    databases[database].ends_with(visibility->database) && !(flags & 1)) {
                    wr32(d, 8, flags | 1);
                    patches.push_back({e->type, e->id, e->sub, zlibStored(d), false});
                    report.visibilityRestored = true;
                }
            }
        }
    }
    // Level objects: the record their pair names, when still of the old class, gets the rule's class.
    for (const SaveRevisionRule* r : reclass) {
        const auto e = r->ids.empty() ? ents.end() : recordFor(r->ids[0]);
        std::vector<u8> d;
        if (e == ents.end() || !unzlib(&in[e->off], e->size, d) || d.size() < 4 ||
            (rd32(d.data()) & 0xFFFF) != r->fromClass)
            continue;
        wr32(d, 0, (rd32(d.data()) & 0xFFFF0000u) | r->toClass);
        patches.push_back({e->type, e->id, e->sub, zlibStored(d), false});
        ++report.reclassed;
    }
    if (!restoreWeapons.empty() && dbs >= 0) {
        const Ent& db = ents[static_cast<size_t>(dbs)];
        std::vector<std::string> databases;
        std::vector<u8> data;
        if (unzlib(&in[db.off], db.size, data) && readDatabases(data, databases)) {
            const auto resources = std::find_if(databases.begin(), databases.end(), [](const std::string& name) {
                return name.ends_with("/resources/resources");
            });
            // NPC weapon refs use the engine's database number. The save table omits its first two slots.
            const auto weaponDb = static_cast<u32>(resources - databases.begin()) + 2;
            if (resources != databases.end() && weaponDb <= 0xffffu) {
                for (const SaveRevisionRule* r : restoreWeapons) {
                    const auto e = r->ids.empty() ? ents.end() : recordFor(r->ids[0]);
                    if (e == ents.end() || !unzlib(&in[e->off], e->size, data) || data.size() < kNpcWeaponRef + 4 ||
                        rd32(&data[kNpcWeaponRef]) != kEmptyWeapon)
                        continue;
                    const u32 owner = rd32(data.data());
                    const u32 ownerDb = owner >> 16;
                    if ((owner & 0xffffu) != r->fromClass || ownerDb >= databases.size() ||
                        !databases[ownerDb].ends_with("/npc/npcs"))
                        continue;
                    wr32(data, kNpcWeaponRef, (weaponDb << 16) | r->toClass);
                    patches.push_back({e->type, e->id, e->sub, zlibStored(data), false});
                    ++report.weaponsRestored;
                }
            }
        }
    }
    for (const SaveRevisionRule* r : relink) {
        const auto dragon = slotOf.find(r->ids[0]);
        if (dragon == slotOf.end() || dragon->second >= records)
            continue; // not a saved record: the level file's dragon still has its links
        const auto e = std::find_if(ents.begin(), ents.end(),
                                    [&](const Ent& x) { return x.type == 0x102 && x.id == dragon->second + 1; });
        std::vector<u8> d;
        if (e == ents.end() || !unzlib(&in[e->off], e->size, d) || d.size() < kDragonPowerUpMark + 8 ||
            rd32(&d[kDragonPowerUpMark]) != 1 || rd32(&d[kDragonPowerUpMark + 4]) != 0)
            continue;
        std::vector<u32> slots;
        for (size_t k = 1; k < r->ids.size(); ++k)
            if (const auto s = slotOf.find(r->ids[k]); s != slotOf.end())
                slots.push_back(s->second);
        if (slots.empty())
            continue;
        std::vector<u8> mid(8 + 4 * slots.size());
        wr32(mid, 0, 0);
        wr32(mid, 4, static_cast<u32>(slots.size()));
        for (size_t k = 0; k < slots.size(); ++k)
            wr32(mid, 8 + 4 * k, slots[k]);
        d.erase(d.begin() + kDragonPowerUpMark, d.begin() + kDragonPowerUpMark + 8);
        d.insert(d.begin() + kDragonPowerUpMark, mid.begin(), mid.end());
        patches.push_back({e->type, e->id, e->sub, zlibStored(d), false});
        ++report.relinked;
    }
    // Togglers: their saved state word back to 0.
    for (u32 id : togglers) {
        const auto t = slotOf.find(id);
        if (t == slotOf.end() || t->second >= records)
            continue;
        const auto e = std::find_if(ents.begin(), ents.end(),
                                    [&](const Ent& x) { return x.type == 0x102 && x.id == t->second + 1; });
        std::vector<u8> d;
        if (e == ents.end() || !unzlib(&in[e->off], e->size, d))
            continue;
        size_t at = 0, hits = 0;
        for (size_t o = 0x48; o + 4 <= d.size(); o += 4) {
            const u32 w = rd32(&d[o]);
            if ((w & 0xFFFF) == kTogglerEngine && (w >> 16) >= 1 && (w >> 16) <= 0xFF) {
                at = o;
                ++hits;
            }
        }
        if (hits != 1)
            continue;
        wr32(d, at, kTogglerEngine);
        patches.push_back({e->type, e->id, e->sub, zlibStored(d), false});
        ++report.togglers;
    }
    if (!chargeRules.empty() && dbs >= 0) {
        const Ent& db = ents[static_cast<size_t>(dbs)];
        std::vector<std::string> databases;
        std::vector<u8> data;
        if (unzlib(&in[db.off], db.size, data) && readDatabases(data, databases)) {
            for (const Ent& e : ents) {
                if (e.type != 0x102 || !unzlib(&in[e.off], e.size, data) || data.size() < kMeleeSaveMinSize ||
                    rd32(&data[kSavedItemType]) != 10)
                    continue;
                const u32 resource = rd32(data.data()), database = resource >> 16;
                const auto rule = chargeRules.find(static_cast<u16>(resource));
                if (rule == chargeRules.end() || database >= databases.size() ||
                    !databases[database].ends_with("/resources/resources"))
                    continue;
                const size_t minSize =
                    rule->second->minWeaponRecordSize ? rule->second->minWeaponRecordSize : kLegacyMeleeSaveMinSize;
                auto pending = std::find_if(patches.rbegin(), patches.rend(), [&](const SrscPatch& patch) {
                    return patch.type == e.type && patch.id == e.id && patch.sub == e.sub;
                });
                if ((pending != patches.rend() && !unzlib(pending->data.data(), pending->data.size(), data)) ||
                    data.size() < minSize)
                    continue;
                const size_t charge = data.size() - kMeleeChargesFromEnd;
                if (rd32(&data[charge]) != kSaveStatsKey || rd32(&data[charge + 4]) != kSaveStatsKey)
                    continue;
                const u32 count = savedWeaponCharges(data, *rule->second, charge);
                if (count == 0 || count > 0x7fffffffu)
                    continue;
                const u32 encoded = std::rotl(count, 8) ^ kSaveStatsKey;
                wr32(data, charge, encoded);
                wr32(data, charge + 4, encoded);
                if (pending == patches.rend())
                    patches.push_back({e.type, e.id, e.sub, zlibStored(data), false});
                else
                    pending->data = zlibStored(data);
                ++report.weaponChargesRestored;
            }
        }
    }
    if (!report.changed()) {
        out = in;
        return true;
    }
    if (!report.added.empty()) {
        std::vector<u8> newSt(st);
        wr32(newSt, 0, nStatic + static_cast<u32>(report.added.size()));
        for (size_t i = 0; i < report.added.size(); ++i) {
            newSt.resize(newSt.size() + 4);
            wr32(newSt, newSt.size() - 4, report.added[i]);
            list.emplace_back(report.added[i], total + static_cast<u32>(i));
        }
        std::stable_sort(list.begin(), list.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        std::vector<u8> newPd(16 + 8 * list.size());
        std::memcpy(newPd.data(), pd.data(), 16);
        wr32(newPd, 0, total + static_cast<u32>(report.added.size()));
        wr32(newPd, 12, static_cast<u32>(list.size()));
        for (size_t i = 0; i < list.size(); ++i) {
            wr32(newPd, 16 + 8 * i, list[i].first);
            wr32(newPd, 20 + 8 * i, list[i].second);
        }
        newPd.insert(newPd.end(), pd.begin() + 16 + 8 * static_cast<std::ptrdiff_t>(nPairs), pd.end());
        patches.push_back({se.type, se.id, se.sub, zlibStored(newSt), false});
        patches.push_back({pe.type, pe.id, pe.sub, zlibStored(newPd), false});
    }
    const std::vector<u8> trimmed(in.begin(), in.begin() + idx + static_cast<std::ptrdiff_t>(cnt) * 14);
    if (!patchSrsc(trimmed, patches, out, err)) {
        out.clear();
        report = {};
        return false;
    }
    return true;
}

} // namespace hle::mods
