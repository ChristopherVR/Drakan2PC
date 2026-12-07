#include "hle/ResourceOverride.h"
#include "hle/GlyphMap.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <system_error>
#include "common/Text.h"

namespace hle {

using drakan::common::asciiUpper;
using drakan::common::trim;
namespace fs = std::filesystem;

// path::string() throws std::system_error on MSVC for a name the ANSI code page cannot hold; such an entry of a
// user folder is skipped instead of aborting the scan.
static bool narrowPath(const fs::path& p, std::string& out) {
    try {
        out = p.string();
        return true;
    } catch (const std::system_error&) {
        return false;
    }
}

// ---- DirectoryOverride
// --------------------------------------------------------------------------------------------------------
bool DirectoryOverride::Key::operator<(const Key& o) const {
    if (file != o.file)
        return file < o.file;
    if (type != o.type)
        return type < o.type;
    if (id != o.id)
        return id < o.id;
    return sub < o.sub;
}

bool parseEntryName(const std::string& n, u16& type, u16& id, u16& sub) {
    size_t a = n.find('_'), b = a == std::string::npos ? a : n.find('_', a + 1);
    if (b == std::string::npos || a == 0 || b == a + 1 || b + 1 >= n.size())
        return false;
    try {
        size_t used = 0;
        std::string t = n.substr(0, a), i = n.substr(a + 1, b - a - 1), s = n.substr(b + 1);
        unsigned long tv = std::stoul(t, &used, 16);
        if (used != t.size() || tv > 0xFFFF)
            return false;
        unsigned long iv = std::stoul(i, &used, 10);
        if (used != i.size() || iv > 0xFFFF)
            return false;
        unsigned long sv = 0xFFFF;
        if (s != "x" && s != "X") {
            sv = std::stoul(s, &used, 10);
            if (used != s.size() || sv > 0xFFFF)
                return false;
        }
        type = (u16)tv;
        id = (u16)iv;
        sub = (u16)sv;
        return true;
    } catch (...) {
        return false;
    }
}

size_t DirectoryOverride::load(const std::string& root) {
    files_.clear();
    std::error_code ec;
    if (root.empty() || !fs::is_directory(root, ec))
        return 0;
    // Explicit increment(ec): a range-for increments with the throwing operator++.
    for (fs::directory_iterator d(root, ec), dEnd; !ec && d != dEnd; d.increment(ec)) {
        std::string file;
        std::error_code sec; // a failed stat skips the entry, not the rest of the scan
        if (!d->is_directory(sec) || !narrowPath(d->path().filename(), file))
            continue;
        file = asciiUpper(file);
        std::error_code fec;
        for (fs::directory_iterator f(d->path(), fec), fEnd; !fec && f != fEnd; f.increment(fec)) {
            std::string n, ext, full;
            if (!f->is_regular_file(sec) || !narrowPath(f->path().filename(), n) ||
                !narrowPath(f->path().extension(), ext) || !narrowPath(f->path(), full))
                continue;
            if (asciiUpper(ext) != ".BIN")
                continue;
            n = n.substr(0, n.size() - 4);
            Key k;
            k.file = file;
            if (!parseEntryName(n, k.type, k.id, k.sub)) {
                logf("override: ignoring file name %s", full.c_str());
                continue;
            }
            files_[k] = full;
        }
    }
    return files_.size();
}

const std::string* DirectoryOverride::find(const ResourceId& id) const {
    if (files_.empty())
        return nullptr;
    auto it = files_.find(Key{id.file, id.type, id.id, id.sub});
    if (it == files_.end())
        it = files_.find(Key{id.file, id.type, id.id, 0xFFFF});
    return it == files_.end() ? nullptr : &it->second;
}

bool DirectoryOverride::wants(const ResourceId& id) {
    return find(id) != nullptr;
}

bool DirectoryOverride::apply(const ResourceId& id, std::vector<u8>& data) {
    const std::string* p = find(id);
    if (!p)
        return false;
    std::ifstream in(*p, std::ios::binary);
    if (!in) {
        logf("override: cannot read %s", p->c_str());
        return false;
    }
    std::vector<u8> b((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (verbose())
        logf("override: %s %04x/%u/%u replaced by %s (%zu -> %zu bytes)", id.file.c_str(), id.type, id.id, id.sub,
             p->c_str(), data.size(), b.size());
    data = std::move(b);
    return true;
}

// ---- XDB codec
// ---------------------------------------------------------------------------------------------------------------
namespace xdb {
bool decode(const std::vector<u8>& d, std::vector<std::string>& slots) {
    slots.clear();
    size_t p = 0;
    for (int i = 0; i < NUM_SLOTS; ++i) {
        if (p + 2 > d.size())
            return false;
        u16 n = (u16)(d[p] | (d[p + 1] << 8));
        if (p + 2 + n > d.size() || ((n + 2) & 3) != 0)
            return false;
        const u8* s = &d[p + 2];
        size_t len = 0;
        while (len < n && s[len])
            ++len;
        slots.emplace_back((const char*)s, len);
        p += 2 + n;
    }
    return p == d.size();
}
std::vector<u8> encode(const std::vector<std::string>& slots) {
    std::vector<u8> out;
    for (int i = 0; i < NUM_SLOTS; ++i) {
        std::string s = i < (int)slots.size() ? slots[i] : std::string();
        size_t n = ((s.size() + 2 + 3) & ~(size_t)3) - 2;
        out.push_back((u8)(n & 0xff));
        out.push_back((u8)(n >> 8));
        out.insert(out.end(), s.begin(), s.end());
        out.insert(out.end(), n - s.size(), 0);
    }
    return out;
}
int langFromName(const std::string& s) {
    std::string u = asciiUpper(s);
    if (u.empty() || u == "*")
        return -1;
    static const char* n[] = {"EN", "DE", "FR", "IT", "ES"};
    for (int i = 0; i < NUM_LANGS; ++i)
        if (u == n[i])
            return i;
    return -2;
}
} // namespace xdb

// ---- XdbTextOverride
// ----------------------------------------------------------------------------------------------------------
static bool isXdbText(const ResourceId& id) {
    return id.type == 0x400 && id.file.size() > 4 && id.file.compare(id.file.size() - 4, 4, ".XDB") == 0;
}

void XdbTextOverride::setText(const std::string& file, u16 id, int lang, std::string text) {
    patches_.push_back({asciiUpper(file), id, lang, std::move(text)});
}

static std::string unescape(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char c = s[++i];
            o += c == 'n' ? '\n' : c == 'r' ? '\r' : c == 't' ? '\t' : c;
        } else
            o += s[i];
    }
    return o;
}

bool isTextIniDirective(const std::string& key) {
    std::string k = trim(key);
    for (auto& c : k)
        c = (char)tolower((unsigned char)c);
    return k == "encoding";
}

bool textIniEncoding(const std::string& content, bool& utf8, std::string* bad) {
    size_t pos = content.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
    while (pos < content.size()) {
        size_t e = content.find('\n', pos);
        std::string t = trim(content.substr(pos, e == std::string::npos ? std::string::npos : e - pos));
        pos = e == std::string::npos ? content.size() : e + 1;
        size_t eq = t.find('=');
        if (t.empty() || t[0] == ';' || t[0] == '#' || eq == std::string::npos || !isTextIniDirective(t.substr(0, eq)))
            continue;
        std::string v = trim(t.substr(eq + 1));
        for (auto& c : v)
            c = (char)tolower((unsigned char)c);
        utf8 = v == "utf-8" || v == "utf8";
        if (!utf8 && v != "raw" && v != "cp1252" && v != "windows-1252" && v != "latin-1" && v != "latin1" && bad)
            *bad = v;
        return true;
    }
    return false;
}

size_t XdbTextOverride::loadIni(const std::string& file, const std::string& content, const GlyphMap* glyphs) {
    size_t n = 0;
    size_t pos = content.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
    bool utf8 = false;
    std::string badEncoding;
    if (textIniEncoding(content, utf8, &badEncoding) && !badEncoding.empty())
        logf("override: %s/text.ini: unknown encoding '%s', reading the bytes as written", file.c_str(),
             badEncoding.c_str());
    size_t unmapped = 0, invalid = 0, clamped = 0;
    while (pos <= content.size()) {
        size_t e = content.find('\n', pos);
        std::string line = content.substr(pos, e == std::string::npos ? std::string::npos : e - pos);
        pos = e == std::string::npos ? content.size() + 1 : e + 1;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        std::string t = trim(line);
        if (t.empty() || t[0] == ';' || t[0] == '#')
            continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        std::string key = trim(line.substr(0, eq));
        if (isTextIniDirective(key))
            continue;
        std::string val = line.substr(eq + 1);
        if (!val.empty() && val[0] == ' ')
            val.erase(0, 1); // one separating blank
        size_t dot = key.find('.');
        try {
            u16 id = (u16)std::stoul(dot == std::string::npos ? key : key.substr(0, dot));
            int lang = dot == std::string::npos ? -1 : xdb::langFromName(key.substr(dot + 1));
            if (lang == -2)
                continue;
            std::string text = unescape(val);
            if (utf8) {
                TranscodeStats st;
                text = transcodeUtf8(text, glyphs, &st);
                unmapped += st.unmapped;
                invalid += st.invalid;
                if (st.clampedTo) {
                    ++clamped;
                    logf("override: %s/text.ini: %s cut to %zu bytes (line buffer)", file.c_str(), key.c_str(),
                         st.clampedTo);
                }
            }
            setText(file, id, lang, std::move(text));
            ++n;
        } catch (...) {
        }
    }
    if (utf8)
        logf("override: %s/text.ini: utf-8, %zu line(s), glyph map %zu entries, %zu unmapped, %zu invalid, %zu cut",
             file.c_str(), n, glyphs ? glyphs->size() : (size_t)0, unmapped, invalid, clamped);
    return n;
}

std::shared_ptr<GlyphMap> loadGlyphMapFile(const std::string& path, const std::string& label) {
    std::ifstream in(path, std::ios::binary);
    if (!in)
        return nullptr;
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    return parseGlyphMap(content, label);
}

std::shared_ptr<GlyphMap> parseGlyphMap(const std::string& content, const std::string& label) {
    auto map = std::make_shared<GlyphMap>();
    std::vector<std::string> errors;
    size_t n = map->parse(content, &errors);
    for (auto& e : errors)
        logf("override: %s: %s", label.c_str(), e.c_str());
    logf("override: %s: glyph map with %zu entries", label.c_str(), n);
    return map;
}

size_t XdbTextOverride::loadDirectory(const std::string& root) {
    size_t n = 0;
    std::error_code ec;
    if (root.empty() || !fs::is_directory(root, ec))
        return 0;
    std::shared_ptr<GlyphMap> glyphs;
    std::string name, mapPath;
    for (fs::directory_iterator d(root, ec), end; !ec && d != end; d.increment(ec))
        if (std::error_code sec; d->is_directory(sec) && narrowPath(d->path().filename(), name) &&
                                 asciiUpper(name) == kGlyphMapDir && narrowPath(d->path() / kGlyphMapName, mapPath))
            glyphs = loadGlyphMapFile(mapPath, name + "/" + kGlyphMapName);
    ec.clear();
    for (fs::directory_iterator d(root, ec), end; !ec && d != end; d.increment(ec)) {
        std::error_code sec;
        if (!d->is_directory(sec) || !narrowPath(d->path().filename(), name))
            continue;
        std::ifstream in(d->path() / "text.ini", std::ios::binary);
        if (!in)
            continue;
        std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        n += loadIni(asciiUpper(name), content, glyphs.get());
    }
    return n;
}

bool XdbTextOverride::wants(const ResourceId& id) {
    if (!isXdbText(id))
        return false;
    if (!rules_.empty())
        return true;
    for (auto& p : patches_)
        if (p.id == id.id && p.file == id.file)
            return true;
    return false;
}

bool XdbTextOverride::apply(const ResourceId& id, std::vector<u8>& data) {
    std::vector<std::string> slots;
    if (!xdb::decode(data, slots))
        return false; // not a text entry (different layout): leave untouched
    bool changed = false;
    for (int l = 0; l < xdb::NUM_LANGS; ++l) {
        std::string t = slots[l];
        for (auto& r : rules_)
            r(id, l, t);
        for (auto& p : patches_)
            if (p.id == id.id && p.file == id.file && (p.lang == -1 || p.lang == l))
                t = p.text;
        if (t != slots[l]) {
            slots[l] = t;
            changed = true;
        }
    }
    if (changed)
        data = xdb::encode(slots);
    return changed;
}

// ---- SDB sound-descriptor subtitles
// ----------------------------------------------------------------------------------------------------------
bool SdbSubtitleOverride::Key::operator<(const Key& o) const {
    if (file != o.file)
        return file < o.file;
    if (id != o.id)
        return id < o.id;
    return sub < o.sub;
}

const std::string* SdbSubtitleOverride::find(const ResourceId& id) const {
    const auto it = patches_.find(Key{id.file, id.id, id.sub});
    return it == patches_.end() ? nullptr : &it->second;
}

size_t SdbSubtitleOverride::loadIni(const std::string& file, const std::string& content, const GlyphMap* glyphs) {
    size_t n = 0, lineNo = 0;
    size_t pos = content.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
    bool utf8 = false;
    std::string badEncoding;
    if (textIniEncoding(content, utf8, &badEncoding) && !badEncoding.empty())
        logf("override: %s/subtitles.ini: unknown encoding '%s', reading the bytes as written", file.c_str(),
             badEncoding.c_str());
    if (utf8 && !glyphs) {
        logf("override: %s/subtitles.ini: utf-8 needs overrides/INTERFCE.TXD/glyphs.ini; file skipped", file.c_str());
        return 0;
    }
    size_t unmapped = 0, invalid = 0, skipped = 0;
    while (pos <= content.size()) {
        size_t e = content.find('\n', pos);
        std::string line = content.substr(pos, e == std::string::npos ? std::string::npos : e - pos);
        pos = e == std::string::npos ? content.size() + 1 : e + 1;
        ++lineNo;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        const std::string t = trim(line);
        if (t.empty() || t[0] == ';' || t[0] == '#')
            continue;
        const size_t eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        const std::string key = trim(line.substr(0, eq));
        if (isTextIniDirective(key))
            continue;
        const size_t slash = key.find('/');
        try {
            if (slash == std::string::npos || slash == 0 || slash + 1 == key.size() ||
                key.find('/', slash + 1) != std::string::npos)
                throw std::invalid_argument("key");
            size_t usedA = 0, usedB = 0;
            const std::string a = key.substr(0, slash), b = key.substr(slash + 1);
            const unsigned long iv = std::stoul(a, &usedA, 10), sv = std::stoul(b, &usedB, 10);
            if (usedA != a.size() || usedB != b.size() || iv > 0xFFFF || sv > 0xFFFF)
                throw std::invalid_argument("key");
            std::string val = line.substr(eq + 1);
            if (!val.empty() && val[0] == ' ')
                val.erase(0, 1); // one separating blank
            std::string text = unescape(val);
            if (text.find('\0') != std::string::npos) {
                ++skipped;
                logf("override: %s/subtitles.ini: %s skipped (embedded NUL)", file.c_str(), key.c_str());
                continue;
            }
            if (utf8) {
                TranscodeStats st;
                text = transcodeUtf8(text, glyphs, &st, 0xFFFF);
                unmapped += st.unmapped;
                invalid += st.invalid;
                if (st.unmapped || st.invalid) {
                    ++skipped;
                    logf("override: %s/subtitles.ini: %s skipped (%zu unmapped, %zu invalid UTF-8 byte(s))",
                         file.c_str(), key.c_str(), st.unmapped, st.invalid);
                    continue;
                }
            }
            patches_[Key{asciiUpper(file), (u16)iv, (u16)sv}] = std::move(text);
            ++n;
        } catch (...) {
            ++skipped;
            logf("override: %s/subtitles.ini: ignoring line %zu (want <id>/<sub> = text)", file.c_str(), lineNo);
        }
    }
    if (utf8)
        logf("override: %s/subtitles.ini: utf-8, %zu line(s), glyph map %zu entries, %zu unmapped, %zu invalid, %zu "
             "skipped",
             file.c_str(), n, glyphs->size(), unmapped, invalid, skipped);
    return n;
}

bool SdbSubtitleOverride::wants(const ResourceId& id) {
    return id.type == 0x302 && find(id) != nullptr;
}

namespace {
// The speech controller treats both "\ooo" glyph escapes and "\<seconds>" page delays as backslash tokens. A byte cut
// through either would change what the guest displays or when it advances, so move the cut back to the token's start.
bool clampSubtitleText(std::string& text, size_t maxBytes) {
    if (text.size() <= maxBytes)
        return false;
    size_t cut = maxBytes;
    for (size_t p = cut; p-- > 0;) {
        if (text[p] != '\\')
            continue;
        size_t end = p + 1;
        if (end < text.size() && text[end] == '.')
            ++end; // the disc also uses "\.9" for a sub-second page delay
        if (end < text.size() && text[end] >= '0' && text[end] <= '9') {
            while (end < text.size() && text[end] >= '0' && text[end] <= '9')
                ++end;
            if (end < text.size() && text[end] == '.') {
                ++end;
                while (end < text.size() && text[end] >= '0' && text[end] <= '9')
                    ++end;
            }
            if (end > cut)
                cut = p;
        }
        break; // only the nearest backslash can cross the cut
    }
    text.resize(cut);
    return true;
}
} // namespace

bool SdbSubtitleOverride::apply(const ResourceId& id, std::vector<u8>& data) {
    const std::string* patch = find(id);
    if (!patch)
        return false;
    if (data.size() < 2) {
        logf("subtitles: %s %04x/%u/%u skipped (truncated descriptor)", id.file.c_str(), id.type, id.id, id.sub);
        return false;
    }
    const size_t nameLen = data[0] | ((size_t)data[1] << 8);
    if (nameLen > data.size() - 2) {
        logf("subtitles: %s %04x/%u/%u skipped (name outside descriptor)", id.file.c_str(), id.type, id.id, id.sub);
        return false;
    }
    const size_t base = 2 + nameLen;
    if (base > data.size() || data.size() - base < 34) {
        logf("subtitles: %s %04x/%u/%u skipped (truncated sound fields)", id.file.c_str(), id.type, id.id, id.sub);
        return false;
    }
    const u32 flags =
        (u32)data[base] | ((u32)data[base + 1] << 8) | ((u32)data[base + 2] << 16) | ((u32)data[base + 3] << 24);
    if (!(flags & 0x2000)) {
        logf("subtitles: %s %04x/%u/%u skipped (descriptor has no subtitle field)", id.file.c_str(), id.type, id.id,
             id.sub);
        return false;
    }
    const size_t textAt = base + 34;
    const size_t capacity = data[base + 32] | ((size_t)data[base + 33] << 8);
    if (capacity < 2 || capacity > data.size() - textAt) {
        logf("subtitles: %s %04x/%u/%u skipped (invalid text capacity %zu)", id.file.c_str(), id.type, id.id, id.sub,
             capacity);
        return false;
    }
    // Capacity ends at the declared NUL-padded text field. The following 12 bytes
    // in a sound record are NOT padding: they hold per-sound offsets/lengths and
    // must remain byte-for-byte intact or the sound manager repeats/breaks audio.
    std::string text = *patch;
    if (clampSubtitleText(text, capacity - 1))
        logf("subtitles: %s %04x/%u/%u cut to %zu bytes (capacity %zu, NUL reserved)", id.file.c_str(), id.type, id.id,
             id.sub, text.size(), capacity);
    std::fill(data.begin() + (std::ptrdiff_t)textAt, data.begin() + (std::ptrdiff_t)(textAt + capacity), u8{0});
    if (!text.empty())
        memcpy(data.data() + textAt, text.data(), text.size());
    return true;
}

// ---- campaign title music
u16 CampaignMusicRedirect::wanted() const {
    if (!active_ || tracks_.empty())
        return kDiscTitleMusic;
    const auto it = tracks_.find(active_());
    return it == tracks_.end() ? kDiscTitleMusic : it->second;
}

u16 CampaignMusicRedirect::map(const std::string& fileKey, u16 type, u16 id) {
    if (id != kDiscTitleMusic || type < 0x302 || type > 0x304 || tracks_.empty())
        return id;
    const size_t k = fileKey.size();
    if (k < 12 || fileKey.compare(k - 12, 12, "PS2MUSIC.SDB") != 0)
        return id;
    std::lock_guard<std::mutex> lock(mu_);
    if (type == 0x302 || latched_ == 0) {
        const u16 w = wanted();
        if (type == 0x302 && w != latched_)
            logf("music: title track %u -> %u (%s)", id, w, w == id ? "disc game" : "campaign");
        if (type == 0x302)
            latched_ = w;
        return w;
    }
    // The title menu starts its music before the game choice (`game = ask`): a play latched to the disc track switches
    // to the campaign's at its next chunk. The guest keeps the disc descriptor's length for that play (it loops at the
    // disc track's end), so this is only done towards a campaign track; ResourceService serves the original when the
    // target entry is too short for a request. The other way round the play keeps its track until the next descriptor
    // read.
    if (latched_ == kDiscTitleMusic) {
        const u16 w = wanted();
        if (w != kDiscTitleMusic) {
            logf("music: title track %u -> %u (campaign chosen during the play)", id, w);
            latched_ = w;
        }
    }
    return latched_;
}

// ---- music descriptors in the music category
bool MusicCategoryOverride::wants(const ResourceId& id) {
    return id.type == kType && id.file == "PS2MUSIC.SDB";
}

bool MusicCategoryOverride::apply(const ResourceId& id, std::vector<u8>& data) {
    if (!wants(id) || !patch(data))
        return false;
    logf("music: %04x/%u served in the music category (the pack wrote category 0)", id.type, id.id);
    return true;
}

bool MusicCategoryOverride::patch(std::vector<u8>& data) {
    // u16 name length, the name, then u32 flags, u16 channels, u16 bits, u32 rate, s32 volume, u32 category
    if (data.size() < 2)
        return false;
    const size_t at = 2 + (data[0] | (data[1] << 8)) + 16;
    if (data.size() < at + 4 || data[at] || data[at + 1] || data[at + 2] || data[at + 3])
        return false;
    data[at] = static_cast<u8>(kMusicCategory);
    return true;
}

// ---- campaign music level
float CampaignMusicLevel::baseGain(float engineGain, float categoryGain) {
    if (!(categoryGain > 0.0f && categoryGain < 1.0f) || !(engineGain > 0.0f) || !std::isfinite(engineGain))
        return engineGain;
    // The engine already applied g. The curve 3g / (1 + 2g) gives half level at the default (25)
    // and full level at 100, leaving the engine's track gain and scene fades in the product.
    return engineGain * (3.0f / (1.0f + 2.0f * categoryGain));
}

float CampaignSceneMusic::mixedLevel() const {
    float level = underlying_;
    for (const auto& entry : scenes_)
        level = std::max(level, entry.second);
    return level;
}

float CampaignSceneMusic::begin(u32 scene, float savedLevel, float sceneLevel) {
    if (scenes_.empty())
        underlying_ = savedLevel;
    scenes_[scene] = sceneLevel;
    return mixedLevel();
}

float CampaignSceneMusic::end(u32 scene, float savedLevel) {
    if (scenes_.empty())
        return savedLevel;
    scenes_.erase(scene);
    return mixedLevel();
}

float CampaignSceneMusic::setLevel(float level) {
    underlying_ = level;
    return mixedLevel();
}

void CampaignSceneMusic::reset() {
    scenes_.clear();
}

// ---- campaign credits
const CampaignCreditsText* CampaignCreditsOverride::current() const {
    if (!active_)
        return nullptr;
    const auto it = texts_.find(active_());
    return it == texts_.end() ? nullptr : &it->second;
}

// ---- CharacterLodFixOverride
// --------------------------------------------------------------------------------------------------------
namespace {
// One LOD table entry of a 0x0208 record: u16 1, f32 distance, u32 usage, u32 node, u32 firstVertex, u32 vertexCount,
// u32 firstPoly, u32 polyCount (30 bytes, unaligned).
constexpr size_t kLodEntry = 30;
struct BrokenLodModel {
    u32 lods;
    u32 vertices[3];
    u32 polygons[3];
    float distances[3];
    u32 firstBad; // this LOD and the ones after it are never selected
};
// BigBrownGuy and BigBlueGuy share one mesh, so one row covers both.
constexpr BrokenLodModel kBrokenLods[] = {
    {3, {996, 452, 220}, {1928, 882, 440}, {0.0f, 6000.0f, 12000.0f}, 2},
};
u32 lodU32(const std::vector<u8>& d, size_t o) {
    u32 v;
    memcpy(&v, &d[o], 4);
    return v;
}
float lodF32(const std::vector<u8>& d, size_t o) {
    float v;
    memcpy(&v, &d[o], 4);
    return v;
}
bool lodTableAt(const std::vector<u8>& d, size_t o, const BrokenLodModel& m) {
    u32 firstVertex = 0, firstPoly = 0;
    for (u32 l = 0; l < m.lods; ++l) {
        const size_t q = o + l * kLodEntry;
        if (d[q] != 1 || d[q + 1] != 0 || lodF32(d, q + 2) != m.distances[l] || lodU32(d, q + 14) != firstVertex ||
            lodU32(d, q + 18) != m.vertices[l] || lodU32(d, q + 22) != firstPoly || lodU32(d, q + 26) != m.polygons[l])
            return false;
        firstVertex += m.vertices[l];
        firstPoly += m.polygons[l];
    }
    return true;
}
} // namespace

bool CharacterLodFixOverride::wants(const ResourceId& id) {
    return id.type == kType && id.file == "NPCS.MOD";
}

bool CharacterLodFixOverride::apply(const ResourceId& id, std::vector<u8>& data) {
    return id.type == kType && patch(data);
}

bool CharacterLodFixOverride::patch(std::vector<u8>& data) {
    // 64 bytes of bounds, then the u16 LOD count; the table itself sits after the variable-size skeleton.
    if (data.size() < 66)
        return false;
    const u32 count = data[64] | (data[65] << 8);
    for (const BrokenLodModel& m : kBrokenLods) {
        if (count != m.lods || data.size() < 66 + m.lods * kLodEntry)
            continue;
        size_t found = 0, hits = 0;
        for (size_t o = 66; o + m.lods * kLodEntry <= data.size(); ++o) {
            if (lodTableAt(data, o, m)) {
                found = o;
                ++hits;
            }
        }
        if (hits != 1)
            continue;
        for (u32 l = m.firstBad; l < m.lods; ++l)
            memcpy(&data[found + l * kLodEntry + 2], &kNever, 4);
        return true;
    }
    return false;
}

bool CampaignCreditsOverride::wants(const ResourceId& id) {
    return id.type == kType && (id.id == kFirstId || id.id == kSecondId) && id.file == "DRAKAN2.RRC" && current();
}

bool CampaignCreditsOverride::apply(const ResourceId& id, std::vector<u8>& data) {
    if (id.type != kType || (id.id != kFirstId && id.id != kSecondId) || id.file != "DRAKAN2.RRC")
        return false;
    const CampaignCreditsText* text = current();
    if (!text)
        return false;
    const std::string& body = id.id == kFirstId ? text->first : text->second;
    data.assign(body.begin(), body.end());
    return true;
}

const std::vector<CampaignCreditsOverride::Range>& CampaignCreditsOverride::rangesOf(const IsoFs& fs,
                                                                                     const IsoFs::Node& node) {
    auto it = ranges_.find(node.key);
    if (it != ranges_.end())
        return it->second;
    std::vector<Range>& out = ranges_[node.key];
    u8 h[16];
    if (node.size < 16 || fs.read(node, 0, h, 16) != 16 || memcmp(h, "SRSC", 4) != 0)
        return out;
    const u32 idx = h[6] | (h[7] << 8) | (h[8] << 16) | ((u32)h[9] << 24);
    const u32 cnt = h[10] | (h[11] << 8) | (h[12] << 16) | ((u32)h[13] << 24);
    if (idx < 16 || idx > node.size || (u64)cnt * 14 > node.size - idx)
        return out;
    std::vector<u8> ix((size_t)cnt * 14);
    if (fs.read(node, idx, ix.data(), ix.size()) != ix.size())
        return out;
    for (u32 i = 0; i < cnt; ++i) {
        const u8* q = &ix[(size_t)i * 14];
        const u16 type = q[0] | (q[1] << 8), id = q[2] | (q[3] << 8);
        const u32 off = q[6] | (q[7] << 8) | (q[8] << 16) | ((u32)q[9] << 24);
        const u32 size = q[10] | (q[11] << 8) | (q[12] << 16) | ((u32)q[13] << 24);
        if (type == kType && (id == kFirstId || id == kSecondId) && off <= idx && size <= idx - off)
            out.push_back({id, off, size});
    }
    return out;
}

std::string CampaignCreditsOverride::bodyFor(const std::string& text, size_t size) {
    const std::string crlf = "\r\n";
    std::string body = text == crlf ? std::string() : text;
    if (body.size() + crlf.size() > size) { // cut at a line end that fits
        body.resize(size > crlf.size() ? size - crlf.size() : 0);
        const size_t cut = body.rfind('\n');
        body.resize(cut == std::string::npos ? 0 : cut + 1);
    }
    body.resize(size > crlf.size() ? size - crlf.size() : 0, ' ');
    return (body + crlf).substr(0, size);
}

bool CampaignCreditsOverride::copyBlock(u16 id, u8* dest, size_t size) const {
    if (id != kFirstId && id != kSecondId)
        return false;
    const CampaignCreditsText* text = current();
    if (!text)
        return false;
    const std::string body = bodyFor(id == kFirstId ? text->first : text->second, size);
    memcpy(dest, body.data(), body.size());
    return true;
}

void CampaignCreditsOverride::patchRead(const IsoFs& fs, const IsoFs::Node& node, u64 offset, u8* data, size_t n) {
    const size_t k = node.key.size();
    if (k < 11 || node.key.compare(k - 11, 11, "DRAKAN2.RRC") != 0)
        return;
    const CampaignCreditsText* text = current();
    if (!text)
        return;
    for (const Range& r : rangesOf(fs, node)) {
        const u64 a = std::max<u64>(offset, r.off), b = std::min<u64>(offset + n, r.off + r.size);
        if (a >= b)
            continue;
        const std::string body = bodyFor(r.id == kFirstId ? text->first : text->second, r.size);
        memcpy(data + (a - offset), body.data() + (a - r.off), (size_t)(b - a));
        // The credits are read in many small chunks: log the first few only.
        static unsigned logged = 0;
        if (logged < 8) {
            ++logged;
            logf("credits: read at %llu patched entry %u (%llu bytes)%s", (unsigned long long)a, (unsigned)r.id,
                 (unsigned long long)(b - a), logged == 8 ? " (further patched reads not logged)" : "");
        }
    }
}

} // namespace hle
