#include "drakan_portable_camera.h"
#include "drakan_guest_layout.h"
#include "drakan_config.h"
#include "drakan_controlled_actor.h"
#include "drakan_game.h"
#include "drakan_guest_call.h"
#include "drakan_input_flow.h"
#include "drakan_quick_inventory.h"
#include "drakan_settings_host.h"
#if defined(__ANDROID__)
#include "drakan_android_touch.h"
#include "drakan_pause.h"
#include <thread>
#endif
#include "input/DrakanInput.h"
#include "input/QuickSlots.h"
#include "ps2_runtime.h"
#include "runtime/guest_access.h"
#include "ps2_runtime_macros.h"
#include "runtime/ee_scheduler.h"

#include <algorithm>
#include <mutex>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif

void drakanInstallPortableMenuHooks(PS2Runtime&);
void drakanTickPortableMenuHooks(uint8_t*, R5900Context*, PS2Runtime*);
void drakanPortableMenuBoundary(uint8_t*, R5900Context*, PS2Runtime*);
void drakanPortableDebugShop(drakan_input::IGuest&, R5900Context*, bool gameplay);

namespace {
using drakan_region::Feature;
using drakan_region::guestAddress;
using drakan_region::supports;
drakan_input::InputModule g_camera;
drakan_input::InputModule& g_controls = drakan_input::module();
drakan_input::InputAccumulator g_accumulator;
drakan_input::InputAccumulator g_uiAccumulator;
std::mutex g_inputMutex;
drakan_input::FrameInput g_hostInput;
drakan_input::MenuView g_menuView;
std::atomic<bool> g_controlsReady{false};
std::atomic<unsigned> g_postsPending{0};
drakan_input::QuickInventoryBridge g_quickInventory;
drakan_input::QuickSlotDriver g_quickSlots{drakan_region::quickSlotProfile()};
drakan_input::QuickSlotDriver::Overlay g_quickOverlay{};
uint16_t g_quickButtons = 0;
PS2Runtime::RecompiledFunction g_pad = nullptr, g_look = nullptr, g_follow = nullptr;
std::array<std::atomic<float>, 8> g_cameraValues{};
std::array<std::atomic<float>, 10> g_actorValues{};
std::atomic<uint32_t> g_cameraSamples{0}, g_cameraRevision{0}, g_scanoutMode{0};

class CameraGuest final : public drakan_input::IGuest {
    uint8_t* memory_;
    R5900Context* context_;
    PS2Runtime* runtime_;

public:
    CameraGuest(uint8_t* memory, R5900Context* context, PS2Runtime* runtime)
        : memory_(memory), context_(context), runtime_(runtime) {}
    uint8_t read8(uint32_t address) override { return guest::read8(memory_, address); }
    uint32_t read32(uint32_t address) override { return guest::read32(memory_, address); }
    void write8(uint32_t address, uint8_t value) override { guest::write8(memory_, address, value); }
    void write32(uint32_t address, uint32_t value) override { guest::write32(memory_, address, value); }
    std::optional<uint32_t> callImmediate(const drakan_input::GuestCall& call) override {
        if (supports(Feature::DirectCommands) &&
            g_quickInventory.intercept(*this, call, guestAddress(0x131fa8u),
                                       !g_controls.menuActive() && g_controls.frame().focused &&
                                           !g_controls.suspended(),
                                       [](const char* text) { std::fputs(text, stderr); }))
            return 1;
        return drakan_guest::callImmediate(memory_, *context_, *runtime_, call);
    }
    bool enqueueCall(const drakan_input::GuestCall& call) override {
        return drakan_guest::enqueueCall(*runtime_, call, g_postsPending);
    }
    bool postBusy() const override { return g_postsPending.load() != 0; }
};

void snapshot(CameraGuest& guest, uint32_t camera, uint64_t scanoutMode) {
    if (!drakan_controlled_actor::ram(camera, 0x224))
        return;
    const uint32_t owner = guest.read32(g_camera.config().addrCtxPtr);
    if (!drakan_controlled_actor::ram(owner, 0x4b8))
        return;
    const auto objectAtHandle = [&](uint32_t handle) -> uint32_t {
        if (!drakan_controlled_actor::ram(handle, 0x100))
            return 0;
        const uint32_t inner = guest.read32(handle + 0xfc);
        return drakan_controlled_actor::ram(inner, 0x14) ? guest.read32(inner + 0x10) : 0;
    };
    if (objectAtHandle(guest.read32(owner + 0x4b4)) != camera)
        return; // Do not mix another camera's follow tick into this diagnostic.
    g_cameraRevision.fetch_add(1, std::memory_order_acq_rel);
    constexpr uint32_t offsets[] = {0x84, 0x90, 0x9c, 0xa0, 0xa4};
    for (unsigned i = 0; i < std::size(offsets); ++i)
        g_cameraValues[i].store(guest.readF(camera + offsets[i]), std::memory_order_relaxed);
    const uint32_t object = guest.read32(camera + 0x148);
    if (drakan_controlled_actor::ram(object, 0x20))
        for (unsigned i = 0; i < 3; ++i)
            g_cameraValues[5 + i].store(guest.readF(object + 0x14 + 4 * i), std::memory_order_relaxed);
    const uint32_t candidate = objectAtHandle(guest.read32(owner + 0x4b0));
    const uint32_t player = drakan_controlled_actor::ram(candidate, 0x524) ? candidate : 0;
    const uint32_t pose = player ? guest.read32(player + 0x80) : 0;
    if (drakan_controlled_actor::ram(pose, 0x30)) {
        for (unsigned i = 0; i < 3; ++i)
            g_actorValues[i].store(guest.readF(pose + 0x14 + 4 * i), std::memory_order_relaxed);
        g_actorValues[3].store(std::atan2(guest.readF(pose + 0x28), guest.readF(pose + 0x20)),
                               std::memory_order_relaxed);
    }
    if (player) {
        g_actorValues[4].store(guest.readF(player + 0x520), std::memory_order_relaxed);
        g_actorValues[7].store(float(guest.read32(player + 0x94)), std::memory_order_relaxed);
    }
    g_actorValues[5].store(float(guest.read32(camera + 0x48)), std::memory_order_relaxed);
    g_actorValues[6].store(guest.readF(camera + 0x210), std::memory_order_relaxed);
    const auto mouse = ps2HostMouseFrame();
    g_actorValues[8].store(mouse.x, std::memory_order_relaxed);
    g_actorValues[9].store(mouse.y, std::memory_order_relaxed);
    g_scanoutMode.store(uint32_t(scanoutMode), std::memory_order_relaxed);
    g_cameraSamples.fetch_add(1, std::memory_order_relaxed);
    g_cameraRevision.fetch_add(1, std::memory_order_release);
}

void pad(uint8_t* memory, R5900Context* context, PS2Runtime* runtime) {
#if defined(__ANDROID__)
    while (drakan_pause::holdRequested() && !runtime->isStopRequested())
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
#endif
    drakanPortableMenuBoundary(memory, context, runtime);
    ps2BeginHostPadFrame(memory, g_camera.config().lookMode == drakan_input::LookMode::Direct,
                         g_camera.config().captureMouse);
    CameraGuest guest(memory, context, runtime);
    const auto actor = drakan_controlled_actor::read(guest);
    const auto mouse = ps2HostMouseFrame();
    const drakan_input_flow::Reader flow({memory, PS2_RAM_SIZE});
    const int screenId = flow.screen();
    const bool menu = screenId >= 0;
    const auto screen = menu ? guest.read32(guestAddress(drakan_layout::kActiveScreenPtr)) : 0;
    const bool scripted = flow.scripted();
    // Physical input is already cleared by the host on blur. Keep ownership
    // of the idle direct view until a controller takes over; otherwise native
    // stick centering would recenter the camera merely because focus was lost.
    g_camera.setSuspended(!mouse.ownsView);
    g_camera.setActiveScreen(screenId);
    g_camera.setMenuActive(menu || scripted);
    drakan_input::FrameInput frame;
    frame.captured = mouse.ownsView && !menu && !scripted;
    frame.dx = int(std::lround(mouse.x));
    frame.dy = int(std::lround(mouse.y));
    frame.frameSeconds = mouse.seconds;
    g_camera.beginFrame(frame);
    g_camera.beforePadMgrUpdate(guest, actor.dragon);
    drakan_input::FrameInput controls;
    drakan_input::MenuView menuView;
    {
        std::lock_guard lock(g_inputMutex);
        static uint32_t previousScreen = UINT32_MAX;
        const uint32_t currentScreen = menu ? screen : (scripted ? UINT32_MAX - 1 : 0);
        if (previousScreen != currentScreen) {
            g_accumulator.releaseAll();
            previousScreen = currentScreen;
        }
        controls = g_hostInput;
        menuView = g_menuView;
        g_accumulator.consume(controls);
    }
#if defined(__ANDROID__)
    controls.frameSeconds = mouse.seconds;
    const auto hp = drakan_input_flow::playerHealth(guest);
    const uint32_t hpKey = guest.read32(guestAddress(drakan_layout::kHpKey));
    const auto maxHp = std::bit_cast<int32_t>(
        std::rotr(guest.read32(guestAddress(drakan_layout::kPlayerStats) + world::stats::kHpMax) ^ hpKey, 8));
    drakanAndroidReadTouch(controls, screen, screenId, flow.gameplay() && drakan_input_flow::worldActive(guest),
                           actor.dragon, hp <= 0 && maxHp > 0, g_controls.config().gamepadEnabled,
                           g_controls.config().padDirectionalModifier);
#endif
    controls.captured = mouse.active && !menu && !scripted;
    controls.dx = int(std::lround(mouse.x));
    controls.dy = int(std::lround(mouse.y));
    controls.frameSeconds = mouse.seconds;
    g_controls.setMenuActive(menu || scripted);
    g_controls.setMenuContext(menu);
    g_controls.setActiveScreen(screenId);
    g_controls.setExternalCapture(controls.captured);
    if (!menuView.valid) {
        const float imageHeight = std::min(float(controls.clientH), float(controls.clientW) * 0.75f);
        const float imageWidth = imageHeight * (4.f / 3.f);
        menuView = {(controls.clientW - imageWidth) * 0.5f,
                    (controls.clientH - imageHeight) * 0.5f,
                    imageWidth,
                    imageHeight,
                    0.5f,
                    1.0f,
                    true};
    }
    g_controls.setMenuView(menuView);
    g_controls.beginExternalFrame(controls);
    drakanTickPortableMenuHooks(memory, context, runtime);
    g_controls.beforePadMgrUpdate(guest, actor.dragon, drakan_game::current() == drakan_game::Game::Ootf);
    const bool gameplay = !menu && !scripted && controls.focused && !actor.dragon;
    if constexpr (supports(Feature::BowAim))
        g_controls.updateBowAim(guest);
    if constexpr (supports(Feature::QuickSlots)) {
        const int slot = drakan_input::quickSlotPressed(g_controls.config(), controls);
        g_quickSlots.tick(guest, slot, gameplay && !g_controls.suspended(), g_controls.config().addrPadMgr, nullptr);
        g_quickOverlay = g_quickSlots.overlay();
    }
    if constexpr (supports(Feature::DirectCommands))
        g_quickButtons = g_quickInventory.buttons(guest, gameplay && !g_controls.suspended());
    g_pad(memory, context, runtime);
    if constexpr (supports(Feature::InventoryContentMouse))
        drakanPortableDebugShop(guest, context, gameplay);
    if constexpr (!supports(Feature::AdvancedInput)) {
        if constexpr (supports(Feature::MovementInput))
            g_controls.afterMovementInput(guest);
        if constexpr (supports(Feature::NativeMenuMouse))
            g_controls.afterMenuInput(guest);
        if constexpr (supports(Feature::DirectCommands))
            drakan_guest::runCurrentSequence(memory, *context, *runtime, g_controls.afterCommandInput(guest));
        return;
    }
    drakan_guest::runCurrentSequence(memory, *context, *runtime, g_controls.afterPadMgrUpdate(guest));
}

void look(uint8_t* memory, R5900Context* context, PS2Runtime* runtime) {
    CameraGuest guest(memory, context, runtime);
    const uint32_t player = getRegU32(context, 4), limits = getRegU32(context, 5);
    const bool dragon = getRegU32(context, 6) != 0;
    const auto& flow = drakan_region::build().inputFlow;
    const uint32_t owner = guest.read32(g_camera.config().addrCtxPtr);
    const uint32_t handle = owner ? guest.read32(owner + flow.contextCamera) : 0;
    const uint32_t inner = handle ? guest.read32(handle + flow.handleInner) : 0;
    const uint32_t camera = inner ? guest.read32(inner + flow.innerData) : 0;
    if (!dragon && g_camera.freeCombatAllowed(guest, player, camera))
        guest.writeF(camera + 0x90, 0); // Match the Windows direct-follow camera hook.
    g_camera.beforeCameraUpdateLook(guest, dragon, player);
    g_look(memory, context, runtime);
    g_camera.afterCameraUpdateLook(guest, player, limits, dragon);
}

void follow(uint8_t* memory, R5900Context* context, PS2Runtime* runtime) {
    CameraGuest guest(memory, context, runtime);
    const uint32_t camera = getRegU32(context, 4);
    if constexpr (supports(Feature::BowAim))
        g_controls.undoBowCameraShift(guest, camera);
    g_camera.beforeCameraFollow(guest, camera);
    g_follow(memory, context, runtime);
    if constexpr (supports(Feature::BowAim))
        g_controls.afterCameraFollow(guest, camera);
    static const bool metrics = [] {
        const char* value = std::getenv("DRAKAN_FRAME_METRICS");
        return value && std::strcmp(value, "1") == 0;
    }();
    if (metrics)
        snapshot(guest, camera, runtime->memory().gs().smode2);
}
} // namespace

void drakanInstallPortableCamera(PS2Runtime& runtime) {
    const uint32_t padEntry = guestAddress(drakan_layout::fn::kPadMgrUpdate);
    const uint32_t lookEntry = guestAddress(0x44e4a8u);
    const uint32_t followEntry = guestAddress(0x41f848u);
    g_pad = runtime.lookupFunction(padEntry);
    g_look = runtime.lookupFunction(lookEntry);
    g_follow = runtime.lookupFunction(followEntry);
    if (!g_pad || !g_look || !g_follow)
        return;
    const char* configured = std::getenv("DRAKAN_INPUT_INI");
    const auto path = configured ? std::string(configured) : drakan_cfg::exeDir() + "drakan_input.ini";
    std::string warnings;
    auto config = drakan_input::Config::loadOrCreate(path, &warnings);
    const auto profile = drakan_region::inputCameraProfile();
    g_controls.setCameraProfile(profile);
    g_camera.setCameraProfile(profile);
    g_controls.initHeadless(config);
    g_controlsReady.store(true, std::memory_order_release);
    // Keep direct-view ownership across focus loss independently of physical
    // controls. Only the controls module changes the guest's movement mapping.
    config.game.clear();
    config.menu.clear();
    config.strafeKeys = false;
    g_camera.initHeadless(config);
    const char* dragonTrace = drakan_cfg::diagnosticValue("DRAKAN_DRAGON_TRACE");
    g_camera.enableDragonTrace(dragonTrace && dragonTrace[0] && dragonTrace[0] != '0');
    drakanInstallPortableMenuHooks(runtime);
    runtime.replaceFunction(padEntry, &pad);
    runtime.replaceFunction(lookEntry, &look);
    runtime.replaceFunction(followEntry, &follow);
    std::fprintf(stderr, "[input] portable direct mouse camera active\n");
}

void drakanPortablePublishInput(const drakan_input::FrameInput& frame) {
    std::lock_guard lock(g_inputMutex);
    for (unsigned key = 0; key < 256; ++key) {
        g_accumulator.onKey(int(key), frame.keyDown[key]);
        g_uiAccumulator.onKey(int(key), frame.keyDown[key]);
    }
    for (unsigned button = 0; button < 5; ++button) {
        g_accumulator.onMouseButton(uint8_t(1u << button), (frame.mouseDown & (1u << button)) != 0);
        g_uiAccumulator.onMouseButton(uint8_t(1u << button), (frame.mouseDown & (1u << button)) != 0);
    }
    if (frame.wheel) {
        g_accumulator.onWheel(frame.wheel);
        g_uiAccumulator.onWheel(frame.wheel);
    }
    if (!frame.focused && g_hostInput.focused) {
        g_accumulator.releaseAll();
        g_uiAccumulator.releaseAll();
    }
    g_hostInput = frame;
}

void drakanPortableSetMenuView(const drakan_input::MenuView& view) {
    std::lock_guard lock(g_inputMutex);
    g_menuView = view;
}

drakan_input::FrameInput drakanPortableTakeUiInput() {
    std::lock_guard lock(g_inputMutex);
    auto result = g_hostInput;
    g_uiAccumulator.consume(result);
#if defined(__ANDROID__)
    drakanAndroidReadUiTouch(result);
#endif
    return result;
}

void drakanPortableReloadControls(const std::string& path) {
    auto config = drakan_input::Config::loadOrCreate(path, nullptr);
    g_controls.reloadConfig(config);
    config.game.clear();
    config.menu.clear();
    config.strafeKeys = false;
    g_camera.reloadConfig(config);
}

bool drakanPortablePadSample(int port, int slot, uint8_t out[32]) {
    if (!g_controlsReady.load(std::memory_order_acquire) || !g_controls.fillPadSample(port, slot, out))
        return false;
    out[2] |= uint8_t(g_quickOverlay.up >> 8);
    out[3] |= uint8_t(g_quickOverlay.up);
    const uint16_t down = uint16_t(g_quickButtons | g_quickOverlay.down);
    out[2] &= uint8_t(~(down >> 8));
    out[3] &= uint8_t(~down);
    return true;
}

#if defined(__EMSCRIPTEN__)
extern "C" EMSCRIPTEN_KEEPALIVE double drakan_web_camera_metric(unsigned index) {
    if (index == 8)
        return g_cameraSamples.load(std::memory_order_relaxed);
    if (index == 19)
        return g_cameraRevision.load(std::memory_order_acquire);
    if (index == 20)
        return g_scanoutMode.load(std::memory_order_relaxed);
    if (index >= 9 && index - 9 < g_actorValues.size())
        return g_actorValues[index - 9].load(std::memory_order_relaxed);
    return index < g_cameraValues.size() ? g_cameraValues[index].load(std::memory_order_relaxed) : 0;
}
#endif
