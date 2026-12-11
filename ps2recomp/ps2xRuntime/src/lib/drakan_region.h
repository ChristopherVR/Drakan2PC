// Build-time disc profile generated from regions.json and configs/regions/*.json.
// Addresses use PAL as their canonical key; object offsets belong to typed layouts.
// Only audited features are enabled. Missing translations return zero, never PAL.
#pragma once

#include "input/CameraProfile.h"
#include "input/QuickSlots.h"
#include <array>
#include <cstdint>
#include <initializer_list>

namespace drakan_region {

enum class Feature : uint8_t {
    ControlsMenu,
    FrameRate,
    DualWield,
    SoundDebug,
    AdvancedInput,
    Widescreen,
    InventoryTypography,
    SceneHooks,
    UiPrompts,
    OptionsSettings,
    Menus,
    SubtitleTest,
    StereoSync,
    BasicInput,
    MoviePacing,
    MovieGuard,
    InputFlow,
    DirectMouseLook,
    MovementInput,
    DebugMenu,
    PolyClip,
    TerrainDistance,
    MovieSkip,
    TitleQuit,
    SavePages,
    NativeMenuMouse,
    NativeOptions,
    NarrationSubtitles,
    DialoguePresentation,
    AudioMix,
    PonytailCloth,
    ExtendedHeap,
    EngineLimits,
    ModernTitle,
    ModernSave,
    ModernPause,
    SceneCamera,
    ModelDetail,
    DragonLookAhead,
    DragonPitchHold,
    Lifecycle,
    TextureBudget,
    ClipSubtitles,
    ViewDistance,
    ItemOverlay,
    MenuTypography,
    ViewLayer,
    VertexLighting,
    ModelLights,
    WideTerrainChunks,
    LevelChange,
    MapMouse,
    QuickSlots,
    DirectCommands,
    BowEmptyQuiver,
    InventoryGridMouse,
    InventoryContentMouse,
    BowAim,
    MountedRiderRecovery,
    ParryAudit,
    DragonTargetLock,
    InventoryViews,
    GhostActors,
    PeerSessions,
    CampaignCoop,
    Arena,
    FoliageWind,
    OotfEncounters,
    Count
};

using Features = std::array<bool, static_cast<unsigned>(Feature::Count)>;

constexpr Features enabledFeatures(std::initializer_list<Feature> enabled) {
    Features features{};
    for (Feature feature : enabled)
        features[static_cast<unsigned>(feature)] = true;
    return features;
}

struct MovieLayout {
    uint32_t fpsIndex;
    uint32_t frameCount;
    uint32_t screenEntries;
    uint32_t screenCount;
    uint32_t fpsNumerator;
    uint32_t fpsDenominator;
};

struct AudioLayout {
    uint32_t optionStereo;
    uint32_t managerStereo;
};

struct InputFlowLayout {
    uint32_t screenId;
    uint32_t titleScreen;
    uint32_t pauseScreen;
    uint32_t menuScreens;
    uint32_t cursorScreens;
    uint32_t contextCamera;
    uint32_t handleInner;
    uint32_t innerData;
    uint32_t cameraMode;
    uint32_t gameplayModes;
};

struct SettingsLayout {
    uint32_t widgetId;
    uint32_t adjustScreenWidget;
    uint32_t adjustScreenText;
};

struct FrameLayout {
    uint32_t playerMotionFlags;
};

struct InventoryContentLayout {
    uint32_t spellList;
    uint32_t spellCount;
    uint32_t spellSelection;
    uint32_t spellOwnerLink;
};

struct SaveMenuLayout {
    uint32_t levelChangeMode;
    uint32_t loadFailureProperty;
};

struct LoadingMenuLayout {
    uint32_t measureReturn;
    uint32_t drawReturn;
    uint32_t alternateDrawReturn;
    uint32_t engineModeFlags;
};

struct BowLayout {
    uint32_t standMotion;
    uint32_t shotChannel;
};

struct CombatLayout {
    uint32_t equipmentSlots;
    uint32_t parryFlags;
    uint32_t comboStep;
};

struct Profile {
    const char* id;
    const char* bootElf;
    const char* serial;
    const char* saveId;
    const char* label;
    bool ntsc;
    bool identityAddresses;
    Features features;
    MovieLayout movie;
    AudioLayout audio;
    InputFlowLayout inputFlow;
    SettingsLayout settings;
    uint32_t languageCount;
    drakan_input::CameraLayout camera;
    FrameLayout frame;
    SaveMenuLayout saveMenu;
    LoadingMenuLayout loadingMenu;
    uint32_t quickSlotMoveFlags;
    InventoryContentLayout inventoryContent;
    BowLayout bow;
    CombatLayout combat;
    uint32_t activeItemRef;
};

struct AddressPair {
    uint32_t pal;
    uint32_t region;
};

} // namespace drakan_region

// Generated per target by drakan_configure_disc_profile; no implicit PAL fallback.
#include "drakan_disc_profile.generated.h"

namespace drakan_region {

constexpr const Profile& build() {
    return kProfile;
}
constexpr bool supports(Feature feature) {
    return build().features[static_cast<unsigned>(feature)];
}

uint32_t translateGuestAddress(uint32_t palAddress);

// Reports multiplayer menu availability for the selected disc profile.
void reportMultiplayerAvailability();
inline uint32_t guestAddress(uint32_t palAddress) {
    if constexpr (build().identityAddresses)
        return palAddress;
    else
        return translateGuestAddress(palAddress);
}

inline drakan_input::QuickSlotProfile quickSlotProfile() {
    return {guestAddress(drakan_input::quickslot::kContextPtr), guestAddress(drakan_input::quickslot::kScriptedFlag),
            build().camera.playerSummonState, build().quickSlotMoveFlags};
}

inline drakan_input::CameraProfile inputCameraProfile() {
    return {build().camera,
            guestAddress(0x5565d4),
            guestAddress(0x4fbafc),
            guestAddress(0x13ee90),
            guestAddress(0x4e8c48),
            guestAddress(0x4e9594),
            guestAddress(0x4e9558),
            guestAddress(0x32cda8),
            guestAddress(0x276e40),
            supports(Feature::InventoryViews),
            supports(Feature::MovementInput),
            guestAddress(0x4e90c0),
            guestAddress(0x131fa8),
            guestAddress(0x4af7f8),
            guestAddress(0x4dba68),
            supports(Feature::QuickSlots),
            {supports(Feature::BowAim),
             guestAddress(0x4fb730),
             build().bow.standMotion,
             build().bow.shotChannel,
             guestAddress(0x325650),
             guestAddress(0x32cf30),
             guestAddress(0x31de5c),
             guestAddress(0x301b7c),
             guestAddress(0x311314),
             guestAddress(0x2f9610),
             guestAddress(0x44e680),
             guestAddress(0x218794),
             guestAddress(0x192e48),
             guestAddress(0x49ec60),
             guestAddress(0x3253a0),
             guestAddress(0x11a5a8),
             {guestAddress(0x11a488), guestAddress(0x11a4e8), guestAddress(0x11a548)}}};
}

} // namespace drakan_region
