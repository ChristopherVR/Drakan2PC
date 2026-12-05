#pragma once

#include "hle/GlyphMap.h"
#include "hle/ModPack.h"
#include "settings/Skin.h"
#include "settings/TxdImage.h"

#include <array>
#include <span>

namespace drakan_settings_host {

inline bool decodeInterfaceFont(std::span<const uint8_t> original, uint16_t sub, const hle::mods::ModManager* mods,
                                dsettings::GameImage& image) {
    std::shared_ptr<const hle::GlyphMap> map;
    bool decoded = false;
    if (mods) {
        std::vector<uint8_t> bytes(original.begin(), original.end());
        map = mods->applyInterfaceFont(dsettings::GameSkin::kFont, sub, bytes);
        decoded = dsettings::decodeTxdBlob(bytes.data(), bytes.size(), image) && image.w == 256 && image.h == 256;
    }
    if (!decoded) {
        map.reset();
        if (!dsettings::decodeTxdBlob(original.data(), original.size(), image))
            return false;
    }
    image.fontGlyphs.clear();
    std::array<bool, hle::kGlyphCount> remapped{};
    if (map) {
        for (const auto& [code, glyph] : map->entries()) {
            remapped[glyph] = true;
            image.fontGlyphs.emplace_back(code, glyph);
        }
    }
    for (int glyph = 0; glyph < hle::kGlyphCount; ++glyph) {
        const char32_t code = hle::unicodeForGlyph(glyph);
        if (code && !remapped[glyph] && (!map || map->glyphFor(code) < 0))
            image.fontGlyphs.emplace_back(code, glyph);
    }
    return true;
}

} // namespace drakan_settings_host
