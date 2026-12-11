// Mod packs: a folder or .zip with a manifest (mod.toml or mod.json) and overrides/<FILE>/<type>_<id>_<sub>.bin
// entries (plus optional overrides/<FILE>/text.ini and subtitles.ini). The ModManager scans a mods folder, applies the
// enabled list and load order from mods.ini, validates every pack against the running disc profile and merges the packs
// into resource overrides (later mods win per entry; conflicts are logged). Format: docs/reference/modding.md.
//
// Beyond entry overrides a pack may also ship whole files (`files/<disc path>`, served by the HLE file service as if on
// the disc), new SRSC entries (`new/<FILE>/<type>_<id>_<sub>.bin`) and register new levels (manifest `levels`, merged
// into LEVELLST.TXT, see ModManager::extraLevels()).
//
// Std-only public header: no platform APIs.
#pragma once
#include "Interfaces.h"
#include "ResourceOverride.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace hle {
class IsoFs;
}
namespace hle::mods {

// The disc profile a pack is pinned to. `id` is the build's profile id ("pal", "usa"); `hash` identifies the release
// (profileHash() of serial and save id).
struct DiscProfile {
    std::string id;
    u64 hash = 0;
};
// FNV-1a 64 of "<serial>|<saveId>" (never 0). Same value the netplay handshake uses.
u64 profileHash(const std::string& serial, const std::string& saveId);
std::string hex64(u64 v); // 16 lower-case hex digits

constexpr int kManifestFormat = 1;

struct Manifest {
    int format = 1;
    std::string id, name, version, author, description;
    // top-level `menu_language = "russian"`: language of the modern host-drawn menus.
    // Empty = keep the disc language. Later loaded packs override earlier ones.
    std::string menuLanguage;
    // top-level `build = "<id>"`: the pack's save compatibility id (1-64 of letters, digits, '.', '_', '-'; the editor
    // writes the content hash, see packContentHash in SaveRecord.h). Empty = not declared.
    std::string build;
    // top-level `save_scope = "levels"`: the pack's saved classes and objects only concern its own `levels` (it adds
    // classes and levels and changes none of the disc), so a save of another level does not depend on its build
    // (SaveRecord.h). Empty = every save made while the pack is active depends on it.
    std::string saveScope;
    // top-level `save_revision = N` with `save_added_objects` / `save_replaced_effects` /
    // `save_relinked_powerups`, `save_reset_togglers`, `save_reclassed_objects` and `save_restored_npc_weapons` lines
    // (SaveUpgrade.h): what each
    // revision of the same `build` changed, so a save of an older revision is upgraded when it loads. 0 = none.
    int saveRevision = 0;
    std::vector<std::string> saveAddedObjects, saveReplacedEffects, saveRelinkedPowerUps, saveResetTogglers,
        saveReclassedObjects, saveRestoredNpcWeapons, saveRestoredWeaponCharges;
    std::vector<std::string> profiles;                            // target.profile ("pal", "usa", "*")
    std::vector<std::string> profileHashes;                       // target.hash (hex), optional
    std::vector<std::string> loadAfter, loadBefore, dependencies; // dependencies: "id" or "id>=1.2.0"
    std::vector<std::string> levels; // top-level `levels = ["Level 9X - Name"]`: new levels for LEVELLST.TXT
    std::vector<std::string>
        levelCopies; // top-level `level_copies = ["Copy = Source level"]`: which disc level a copy is
    // top-level `campaign = "<id>"`: the pack's `levels` are a whole campaign ("ootf" = Drakan: Order of the Flame, any
    // other id a custom campaign); the title's game card then offers it. `campaign_name` = its title (default by id),
    // `campaign_start` = the level New Game opens (default the first of `levels`), `campaign_description` = the card's
    // one-line description, `campaign_saves` = the memory card folder suffix (`<card>_<saves>`, default the id),
    // `campaign_title_music` = the PS2MUSIC.SDB sound id (decimal) the title menu plays while the campaign is chosen
    // (hle::CampaignMusicRedirect; the pack adds that track with `new/PS2MUSIC.SDB/` entries).
    // `campaign_credits_music` is the equivalent track for the credits roll.
    std::string campaign, campaignName, campaignStart, campaignDescription, campaignSaves, campaignTitleMusic,
        campaignCreditsMusic;
    std::vector<std::string> campaignCreditsBackdrop, campaignCreditsLogos;
    // top-level `campaign_spells = false`: the campaign has no spells (Drakan: Order of the Flame). While it is the
    // current game the Spells pages, the mana orb and bar and the casting are gone (drakan_game::spellsEnabled).
    // Missing, or any value but false / 0 / no / off: spells as on the disc.
    bool campaignSpells = true;
    // top-level `campaign_treasure = false`: nothing in the campaign leaves gold or trinkets (Drakan: Order of the
    // Flame has no shops). While it is the current game, defeated creatures, broken barrels and crates and opened
    // chests drop only the items the level gives them (drakan_game::treasureEnabled). Missing, or any value but false /
    // 0 / no / off: the level's gold is dealt out as on the disc.
    bool campaignTreasure = true;
    // top-level `campaign_gold_counter = false`: the campaign has no use for gold (Drakan: Order of the Flame), so the
    // inventory, the Character page and the PC pause menu show no gold amount while it is the current game (shops keep
    // theirs). Separate from `campaign_treasure`: a campaign without drops may still pay gold for quests and run shops.
    // Missing, or any value but false / 0 / no / off: the gold is shown as on the disc.
    bool campaignGoldCounter = true;
    // top-level `level_aspect = ["Level title = 4:3"]`: levels whose cut scenes are framed for one picture shape (flat
    // pictures that fill a 4:3 screen, such as the Order of the Flame "Ruined Village Book"). While such a level is
    // loaded its world is rendered and shown at that aspect instead of the window's (drakan_widescreen).
    std::vector<std::string> levelAspect;
    // top-level `one_way_exits = ["Level title @ x, y, z"]`: exits that close in the save written when they are taken
    // and are never held by the arrival guard (the Order of the Flame church stair to the Book; drakan_exit_guard.h).
    std::vector<std::string> oneWayExits;
};
// Parses mod.toml (json=false) or mod.json (json=true). Returns false with `err` on a syntax or schema error.
bool parseManifest(const std::string& text, bool json, Manifest& out, std::string& err);
// Dotted-number comparison ("1.10" > "1.9"). Returns -1/0/1.
int compareVersions(const std::string& a, const std::string& b);

// Read-only view of a pack (folder or zip). Paths are relative, '/' separated, relative to the pack root.
class ModArchive {
public:
    virtual ~ModArchive() = default;
    struct Item {
        std::string path;
        u64 size = 0;
        u32 crc = 0;         // CRC-32 of the content when the archive knows it without reading (zip directory)
        bool hasCrc = false; // false: read the file to get it
    };
    virtual std::vector<Item> list() const = 0;
    // May be called from several threads at once (the manager reads a pack's members in parallel at start-up).
    virtual bool read(const std::string& path, std::vector<u8>& out) const = 0;
    virtual std::string describe() const = 0; // "folder X" / "zip X"
    // true: the archive may keep its file open between reads (a batch of many reads); false: close it again, so the
    // pack file is not held open while the game runs. Reads work either way.
    virtual void holdOpen(bool) const {}
};
// Opens a folder or a .zip. Zip support: stored and deflate, no encryption, no zip64.
std::shared_ptr<ModArchive> openArchive(const std::string& path, std::string& err);
// Raw deflate (RFC 1951). Exposed for tests.
bool inflateRaw(const u8* in, size_t inSize, std::vector<u8>& out, size_t expectedSize);
// A zlib stream (2-byte header, deflate, Adler-32) inflated into `out` (at most 64 MiB). False when it is not one.
bool unzlib(const u8* in, size_t inSize, std::vector<u8>& out);
// `data` as a zlib stream of stored blocks (no compression): what any inflater, the game's too, reads.
std::vector<u8> zlibStored(const std::vector<u8>& data);

// One edit of an SRSC container (header 'SRSC', index of {type,id,sub,off,size}).
struct SrscPatch {
    u16 type = 0, id = 0, sub = 0; // sub 0xFFFF on a replacement = every entry with (type,id)
    std::vector<u8> data;
    bool add = false; // true: add the entry (an existing exact (type,id,sub) is replaced); false: replace only
};
// Rebuilds `in` with the patches applied. A replacement that fits and whose bytes no other index entry shares is
// written in place (index size updated); everything else is appended to the data region and the index is rewritten at
// the end. Replacements that match no entry are skipped with a log line. False with `err` when `in` is not a valid
// container.
bool patchSrsc(const std::vector<u8>& in, const std::vector<SrscPatch>& patches, std::vector<u8>& out,
               std::string& err);
// ODB field lists (0x0103, zlib): `packStored` (a pack's override, built against another language tree's container)
// becomes the container's own lists (`baseStored`, one per each of its `baseClasses` records) followed by the pack's
// last `newClasses` lists, re-stored as zlib. False (and `packStored` unchanged) when either does not parse, the base
// lists do not pair with its records, or the pack's lists already fit (base + new).
bool rebaseFieldLists(const std::vector<u8>& baseStored, size_t baseClasses, size_t newClasses,
                      std::vector<u8>& packStored);

// A level a pack registered. `name` is the LEVELLST.TXT title ("Level 9X - Name"), `path` the game path line
// ("\Levels\Level 9X - Name\Level 9X - Name.lvl"), `listIndex` its 0-based position in the merged list.
struct ExtraLevel {
    std::string name, modId, path;
    int listIndex = -1;
    std::string copyOf; // disc level this one was copied from (manifest `level_copies`), empty otherwise
};

enum class ModState { Loaded, Disabled, Skipped };
struct ModStatus {
    std::string key;    // folder or zip stem, the name used in mods.ini
    std::string source; // host path
    Manifest manifest;  // valid when hasManifest
    bool hasManifest = false;
    bool enabled = false;
    // Found but not acknowledged by the player yet: mods.ini says `new` (load() appends packs it has not seen before
    // that way) or the pack was appended this start. Such a pack is disabled; the title screen offers to enable it.
    bool isNew = false;
    ModState state = ModState::Disabled;
    std::string message; // why disabled / skipped, or a summary when loaded
    // The pack is in the mods folder but its zip or manifest cannot be read (set whether it is enabled or not; the
    // title screen names such a pack, docs/reference/modding.md "New packs"). Empty for a readable or missing pack.
    std::string readError;
    // The pack's own picture for the Mods page: `previews/pack.png` (else `previews/campaign-<id>.png`), <= 8 MiB, PNG
    // bytes. Read for every readable pack, enabled or not, so a pack can be looked at before it is turned on.
    std::vector<u8> cover;
    size_t entries = 0, texts = 0, subtitles = 0, rejected = 0;
    size_t files = 0, added = 0, levels = 0; // whole files, new SRSC entries, registered levels (files/new/levels)
    // Loaded packs: the save compatibility id the game stores with every save (SaveRecord.h). The manifest's `build`
    // when it declares one, else the content hash of the pack's files/, new/ and overrides/ (packContentHash).
    // `content` = the pack ships any of those (packs with only maps, pictures or menu skins are not stored).
    std::string build;
    bool buildDeclared = false;
    bool content = false;
};
struct Conflict {
    std::string what;          // "INTERFCE.TXD 0040/97/0" or "INTERFCE.XDB text 156.en"
    std::string winner, loser; // mod ids
};

struct ModLimits {
    // Whole-entry requests longer than this fail with -9 in ResourceService (RSRCIOP limit). A replacement that grows
    // an entry across the limit is rejected; entries that were already larger are streamed in chunks and stay allowed.
    u32 maxWholeEntry = 0x40800;
    u64 maxFileBytes = 64u << 20; // sanity cap per replacement file
    // Whole-file replacements and new files (`files/`) are held in memory; the 0x1201 file service sizes files with
    // u32, and 64 file slots limit simultaneously open files, not the number of files.
    u64 maxWholeFile = 256u << 20;
};

// A file or entry provided by a pack.
struct PackSource {
    std::shared_ptr<ModArchive> archive;
    std::string path; // path inside the pack
    size_t modIndex = 0;
    std::string modId;
    u64 size = 0;
};
struct NewEntryKey {
    std::string file; // upper-case file name only
    u16 type, id, sub;
    bool operator<(const NewEntryKey& o) const;
};

class ModOverride; // merged entry replacements

struct PackCandidate; // one mods.ini pack while ModManager::load() checks it (ModPack.cpp)

class ModManager {
public:
    explicit ModManager(DiscProfile profile, ModLimits limits = {});
    ~ModManager();
    // Scans `modsDir`, reads/extends `<modsDir>/mods.ini` (packs not listed yet are appended as "new": disabled and
    // flagged ModStatus::isNew until the player decides), loads the enabled packs in list order. Returns the number of
    // packs loaded. Safe to call once, before the first resource request.
    size_t load(const std::string& modsDir);
    // Same, with an explicit order/enabled list instead of mods.ini (key, enabled). Used by tests and the editor.
    size_t load(const std::string& modsDir, const std::vector<std::pair<std::string, bool>>& order);

    const std::vector<ModStatus>& status() const { return status_; }
    const std::vector<Conflict>& conflicts() const { return conflicts_; }
    size_t entryCount() const;
    size_t textCount() const { return textCount_; }
    size_t subtitleCount() const { return subtitleCount_; }
    // One line per pack and conflict, ready for a log or a UI list.
    std::vector<std::string> report() const;
    // Serves what the packs put on the disc: `files/<path>` whole files (replacement or new, later pack wins), entry
    // overrides of containers the guest reads with plain file reads (.LVL, the Known gap of earlier versions), `new/`
    // entries, and the merged LEVELLST.TXT. Call once after the IsoFs is open and its language root is set, before
    // the game reads files. Returns the number of files served from memory. Problems are logged as `mods: ...`
    // (e.g. a replacement past a guest limit is rejected with the reason).
    size_t installFiles(IsoFs& fs);
    // Optional, after load(): reads everything installFiles will need for this language root ("\\ENGLISH", any
    // case) from the packs. Touches no disc and no other state, so a start-up can run load() and this on another
    // thread while it does something else; installFiles then uses the result (or reads itself when the language
    // differs). Not to be called concurrently with anything else on this object.
    void prefetchFiles(const std::string& languageRoot);
    // Levels registered by packs (valid after installFiles; only those whose LVL exists on the merged disc).
    // For the Multiplayer map list: `name` is what the game's level list holds, `path` the file the game opens.
    const std::vector<ExtraLevel>& extraLevels() const { return extraLevels_; }
    size_t fileCount() const { return files_.size(); }
    // Multiplayer map definitions (docs/reference/netcode.md "Multiplayer maps"): the text of every `maps/*.ini` of
    // every loaded pack, in load order. `first` is "mod <id>", `second` the file content (the game parses it).
    const std::vector<std::pair<std::string, std::string>>& mapFiles() const { return mapFiles_; }
    // Map pictures: every `previews/<name>.png` (<= 8 MiB) of every loaded pack, `first` = <name> without extension
    // (the safe form of the map's display name), `second` = the PNG bytes.
    const std::vector<std::pair<std::string, std::vector<u8>>>& previewFiles() const { return previewFiles_; }
    // UI skins (docs/reference/modding.md "Menus and HUD"): the text of every `ui/*.ini` of every loaded pack, in load
    // order. `first` is "mod <id>: <path>", `second` the file content (gameui::parseUiSkin reads it).
    const std::vector<std::pair<std::string, std::string>>& uiFiles() const { return uiFiles_; }
    // Campaign credits by pack id: `credits/credits.txt` and optional `credits/credits-2.txt` (<= 64 KiB each).
    const std::map<std::string, CampaignCreditsText>& creditsFiles() const { return creditsFiles_; }
    // Campaign sound swaps: the text of every loaded pack's `sounds/swaps.ini` (<= 64 KiB), `first` = the pack id. The
    // game plays the listed ids in place of Drakan 2 ones only while that pack's campaign is the current game
    // (CampaignSoundSwaps, docs/reference/modding.md "Campaign sound swaps").
    const std::vector<std::pair<std::string, std::string>>& soundSwapFiles() const { return soundSwapFiles_; }
    // Imported bow automatic-aiming sidecars, in enabled pack load order.
    const std::vector<std::pair<std::string, std::string>>& bowAimFiles() const { return bowAimFiles_; }
    // Magic Crystal effect tables (`gameplay/crystals.ini`, <= 64 KiB: crystal class -> the effect its use spawns at
    // Rynn), in enabled pack load order; `first` names the pack and file.
    const std::vector<std::pair<std::string, std::string>>& crystalFiles() const { return crystalFiles_; }
    // Converted object IDs depend on the base disc and pack version. Available after installFiles.
    u32 ootfResource(const std::string& name) const {
        const auto it = ootfResources_.find(name);
        return it == ootfResources_.end() ? 0 : it->second;
    }
    const std::string& iceBreath() const { return iceBreath_; }
    // Level objectives (`story/objectives.ini`, <= 64 KiB: per level title the objectives the map and pause screens
    // show, gameui/Objectives.h), in enabled pack load order; `first` = the pack id.
    const std::vector<std::pair<std::string, std::string>>& objectiveFiles() const { return objectiveFiles_; }

    // Register in this order (entries first, then texts, then subtitles) before the first resource request. Null when
    // empty.
    std::shared_ptr<IResourceOverride> entries() const;
    // Applies the winning menu atlas replacement and returns the glyph mapping from that same pack.
    std::shared_ptr<const GlyphMap> applyInterfaceFont(u16 id, u16 sub, std::vector<u8>& bytes) const;
    std::shared_ptr<XdbTextOverride> texts() const { return textCount_ ? texts_ : nullptr; }
    std::shared_ptr<SdbSubtitleOverride> subtitles() const { return subtitleCount_ ? subtitles_ : nullptr; }
    // Last loaded pack glyph map, for host screens that read guest text back as Unicode.
    std::shared_ptr<GlyphMap> glyphMap() const { return glyphMap_; }
    // Convenience: registers the entry, text and subtitle overrides on a service. Returns false when nothing was
    // loaded.
    template <class Service>
    bool install(Service& res) const {
        if (auto e = entries())
            res.addOverride(e);
        if (auto t = texts())
            res.addOverride(t);
        if (auto s = subtitles())
            res.addOverride(s);
        return e_nonEmpty();
    }

private:
    struct Prefetch;
    std::shared_ptr<Prefetch> readFiles(const std::string& language) const;
    // load() in steps (ModPack.cpp): clear the merged state, then merge one checked pack at a time.
    void resetMerged();
    void mergePack(PackCandidate& c, size_t modIndex, std::map<std::string, std::string>& textOwner);
    void registerLevels(PackCandidate& c);
    bool takeSideFile(PackCandidate& c, const ModArchive::Item& item, const std::string& lowPath);
    void mergeFileOrNewEntry(PackCandidate& c, const ModArchive::Item& item, const std::string& lowPath,
                             size_t modIndex);
    void mergeTextIni(PackCandidate& c, const ModArchive::Item& item, const std::string& file, const GlyphMap* glyphs,
                      std::map<std::string, std::string>& textOwner);
    void mergeSubtitleIni(PackCandidate& c, const ModArchive::Item& item, const std::string& file,
                          const GlyphMap* glyphs, std::map<std::string, std::string>& textOwner);
    void mergeOverrideEntry(PackCandidate& c, const ModArchive::Item& item, const std::string& file,
                            const std::string& name, size_t modIndex, const std::shared_ptr<GlyphMap>& glyphs);
    std::shared_ptr<Prefetch> prefetch_;
    bool e_nonEmpty() const { return entryCount() != 0 || textCount_ != 0 || subtitleCount_ != 0; }
    DiscProfile profile_;
    ModLimits limits_;
    std::vector<ModStatus> status_;
    std::vector<Conflict> conflicts_;
    std::shared_ptr<ModOverride> merged_;
    std::map<std::string, PackSource> files_; // manglePath(files/<path>) -> source
    std::map<NewEntryKey, PackSource> newEntries_;
    std::vector<ExtraLevel> levelDefs_, extraLevels_;
    std::vector<std::pair<std::string, std::string>> mapFiles_;
    std::vector<std::pair<std::string, std::vector<u8>>> previewFiles_;
    std::vector<std::pair<std::string, std::string>> uiFiles_;
    std::map<std::string, CampaignCreditsText> creditsFiles_;
    std::vector<std::pair<std::string, std::string>> soundSwapFiles_;
    std::vector<std::pair<std::string, std::string>> bowAimFiles_;
    std::vector<std::pair<std::string, std::string>> crystalFiles_;
    std::map<std::string, u32> ootfResources_;
    std::string iceBreath_;
    std::vector<std::pair<std::string, std::string>> objectiveFiles_;
    std::shared_ptr<XdbTextOverride> texts_;
    std::shared_ptr<SdbSubtitleOverride> subtitles_;
    std::shared_ptr<GlyphMap> glyphMap_;
    size_t textCount_ = 0, subtitleCount_ = 0;
};

} // namespace hle::mods
