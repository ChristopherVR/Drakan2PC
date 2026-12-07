// Drakan: glue between the in-game settings overlay (decomp/runtime/settings, namespace dsettings) and the runtime.
//   * the overlay is drawn by gsr at the end of every present (Renderer::setOverlayCallback),
//   * DrakanSettingsHost (drakan_settings_host.cpp) implements dsettings::ISettingsHost on top of the live setters of
//     gsr (video), spu2::AudioOutput (volume / mute / device) and drakan_input (reloadConfig / setMenuActive),
//   * isOpen() is the pause gate read by the EE thread (PadMgr_Update hook in drakan_input_glue.cpp),
//   * requestOpen() is called by the Options > "PC Settings" hook (drakan_overrides.cpp, EE thread).
// Without PS2X_HAVE_DRAKAN_SETTINGS every function is an inline no-op.
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace gsr {
class Renderer;
}
namespace hle {
class IsoFs;
}
namespace hle::mods {
class ModManager;
}
namespace spu2 {
class AudioOutput;
}
class PS2Runtime;

namespace drakan_settings_host {
// Window operations the host cannot do from inside the overlay callback (they run later, on the window thread, outside
// of the present): implemented by GsrBridge.
struct WindowOps {
    void* ctx = nullptr;
    void (*requestFullscreen)(void* ctx, bool on) = nullptr;
    void (*requestWindowSize)(void* ctx, int clientW, int clientH) = nullptr;
    bool (*isFullscreen)(void* ctx) = nullptr;
    // 0 selects persistent output-driven Auto; 1..8 selects a fixed scale.
    void (*requestInternalScale)(void* ctx, uint32_t scale) = nullptr;
    // Queue mode safety alongside renderer setters, before the next GS boundary.
    void (*presentationFieldMode)(void* ctx, uint32_t deinterlace, bool flicker, uint32_t changedMask) = nullptr;
};

#if defined(PS2X_HAVE_DRAKAN_SETTINGS) || defined(PS2X_HAVE_PORTABLE_UI)
// Installs the overlay callback on the renderer (call after the bridge subclassed the window).
void attachRenderer(gsr::Renderer* gs, void* parentHwnd, const WindowOps& ops);
// Destroys the overlay (before the renderer / the window are destroyed).
void detachRenderer();
void setAudio(spu2::AudioOutput* audio);
bool isOpen();      // thread safe; true while the overlay is shown (game thread waits in PadMgr_Update)
void requestOpen(); // thread safe; opens the overlay at the next present
// Thread safe; opens the overlay at the next present on its Controls page (the modern pause menu's Key Bindings).
void requestOpenControls();
int frameLimit(); // fps cap for the host loop, 0 = off, -1 = auto (the display refresh while vsync is off)
// Publish the title backdrop when the game thread configures or selects a campaign.
void syncTitleBackdropNow();
// The disc the game runs from: the overlay decodes the game's own UI textures (INTERFCE.TXD 0x40: frame, stone, font
// ...) from it at run time to draw in the game's style (nothing is stored). Called once after the file system is open
// (drakan_overrides.cpp).
void setArtSource(hle::IsoFs* fs, const hle::mods::ModManager* mods = nullptr);
// The mod manager that loaded the packs at start-up (null when the mods folder does not exist) and the mods folder:
// the Mods page of the PC settings lists them and edits mods/mods.ini (drakan_overrides.cpp, once).
void setModManager(const hle::mods::ModManager* mods, const std::string& modsDir);
// What the title's game card made of the campaign packs (after drakan_game::configure): the [general] game setting and
// whether DRAKAN_GAME gave it, whether the card is offered, the campaign ids on it and, per pack id, why a campaign was
// refused. The title screen and the Mods page explain from it why an enabled campaign is not offered.
void setGameChoice(const std::string& setting, bool fromEnv, bool offered, const std::vector<std::string>& campaigns,
                   const std::vector<std::pair<std::string, std::string>>& refused);
// Thread safe: the title shows the "New mod packs" card in this run (settings/ModDiscovery.h). Sticky for the run, so
// the modern title menu (which draws the card) stays the one in use.
bool modsNoticeWanted();
// Test aid (input script `setting <key> <value>`): change a setting at once, without the menu and without saving.
// Thread safe; the present thread applies it on its next frame through the same path as the PC Settings pages.
void harnessSetting(const std::string& key, const std::string& value);
#else
inline void attachRenderer(gsr::Renderer*, void*, const WindowOps&) {}
inline void detachRenderer() {}
inline void setAudio(spu2::AudioOutput*) {}
inline bool isOpen() {
    return false;
}
inline void requestOpen() {}
inline void requestOpenControls() {}
inline int frameLimit() {
    return 0;
}
inline void setArtSource(hle::IsoFs*, const hle::mods::ModManager* = nullptr) {}
inline void setModManager(const hle::mods::ModManager*, const std::string&) {}
inline void setGameChoice(const std::string&, bool, bool, const std::vector<std::string>&,
                          const std::vector<std::pair<std::string, std::string>>&) {}
inline bool modsNoticeWanted() {
    return false;
}
inline void harnessSetting(const std::string&, const std::string&) {}
#endif
// Portable presentation-thread backend; no platform graphics types cross this
// boundary. The source game frame remains available for the modern UI's crops.
#if defined(PS2X_HAVE_PORTABLE_UI)
void drawPortableUi(PS2Runtime& runtime, int width, int height, unsigned frameTexture);
void drawPortableFrame(unsigned texture, unsigned width, unsigned height, float x, float y, float w, float h);
void shutdownPortableUi();
#if defined(__ANDROID__) && defined(PS2X_HAVE_GSR)
void setPortableRuntime(PS2Runtime& runtime);
#endif
#endif
} // namespace drakan_settings_host
