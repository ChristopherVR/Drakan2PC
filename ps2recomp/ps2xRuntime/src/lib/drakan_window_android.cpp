#include "drakan_window.h"
#include "drakan_android_touch.h"
#include "drakan_portable_camera.h"
#include "input/FrameInput.h"

#include <android_native_app_glue.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>

extern "C" android_app* GetAndroidApp();

namespace drakan_win {
namespace {
using namespace drakan_input;
std::atomic<bool> g_close{false};
android_app* g_app = nullptr;
ANativeWindow* g_window = nullptr;
bool g_focused = false;
bool g_paused = true;
bool (*g_surfaceChanged)(void*, void*, int, int) = nullptr;
void* g_surfaceContext = nullptr;
GamepadState g_pad;
uint16_t g_keys = 0;
uint16_t g_hat = 0;
int32_t g_controller = -1;

void command(android_app* app, int32_t cmd) {
    switch (cmd) {
        case APP_CMD_WINDOW_RESIZED:
            if (!g_window || app->window != g_window)
                break;
            [[fallthrough]];
        case APP_CMD_INIT_WINDOW:
            g_window = app->window;
            if (g_surfaceChanged && g_window &&
                !g_surfaceChanged(g_surfaceContext, g_window, ANativeWindow_getWidth(g_window),
                                  ANativeWindow_getHeight(g_window)))
                requestClose();
            break;
        case APP_CMD_TERM_WINDOW:
            if (g_surfaceChanged)
                g_surfaceChanged(g_surfaceContext, nullptr, 0, 0);
            g_window = nullptr;
            break;
        case APP_CMD_GAINED_FOCUS:
            g_focused = true;
            break;
        case APP_CMD_LOST_FOCUS:
            g_focused = false;
            g_controller = -1;
            g_pad = {};
            g_keys = g_hat = 0;
            break;
        case APP_CMD_RESUME:
            g_paused = false;
            break;
        case APP_CMD_PAUSE:
            g_paused = true;
            break;
        case APP_CMD_DESTROY:
            g_close.store(true);
            break;
        default:
            break;
    }
}

uint16_t padButton(int key) {
    switch (key) {
        case AKEYCODE_BUTTON_A:
            return Pad::CROSS;
        case AKEYCODE_BUTTON_B:
            return Pad::CIRCLE;
        case AKEYCODE_BUTTON_X:
            return Pad::SQUARE;
        case AKEYCODE_BUTTON_Y:
            return Pad::TRIANGLE;
        case AKEYCODE_BUTTON_L1:
            return Pad::L1;
        case AKEYCODE_BUTTON_R1:
            return Pad::R1;
        case AKEYCODE_BUTTON_L2:
            return Pad::L2;
        case AKEYCODE_BUTTON_R2:
            return Pad::R2;
        case AKEYCODE_BUTTON_THUMBL:
            return Pad::L3;
        case AKEYCODE_BUTTON_THUMBR:
            return Pad::R3;
        case AKEYCODE_BUTTON_START:
            return Pad::START;
        case AKEYCODE_BUTTON_SELECT:
            return Pad::SELECT;
        case AKEYCODE_DPAD_UP:
            return Pad::UP;
        case AKEYCODE_DPAD_DOWN:
            return Pad::DOWN;
        case AKEYCODE_DPAD_LEFT:
            return Pad::LEFT;
        case AKEYCODE_DPAD_RIGHT:
            return Pad::RIGHT;
        default:
            return 0;
    }
}

int32_t input(android_app*, AInputEvent* event) {
    const int source = AInputEvent_getSource(event);
    if ((source & AINPUT_SOURCE_GAMEPAD) != AINPUT_SOURCE_GAMEPAD &&
        (source & AINPUT_SOURCE_JOYSTICK) != AINPUT_SOURCE_JOYSTICK &&
        (source & AINPUT_SOURCE_DPAD) != AINPUT_SOURCE_DPAD)
        return 0;
    const int device = AInputEvent_getDeviceId(event);
    if (device != g_controller) {
        g_controller = device;
        g_pad = {};
        g_keys = g_hat = 0;
    }
    g_pad.connected = true;
    if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_KEY) {
        const uint16_t button = padButton(AKeyEvent_getKeyCode(event));
        if (!button)
            return 0;
        if (AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_DOWN)
            g_keys |= button;
        else
            g_keys &= ~button;
    } else if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_MOTION) {
        const auto axis = [event](int id) { return AMotionEvent_getAxisValue(event, id, 0); };
        const auto stick = [](float value) {
            constexpr float deadZone = 0.15f;
            return std::copysign(std::clamp((std::abs(value) - deadZone) / (1.0f - deadZone), 0.0f, 1.0f), value);
        };
        g_pad.lx = stick(axis(AMOTION_EVENT_AXIS_X));
        g_pad.ly = -stick(axis(AMOTION_EVENT_AXIS_Y));
        g_pad.rx = stick(axis(AMOTION_EVENT_AXIS_Z));
        g_pad.ry = -stick(axis(AMOTION_EVENT_AXIS_RZ));
        const float x = axis(AMOTION_EVENT_AXIS_HAT_X), y = axis(AMOTION_EVENT_AXIS_HAT_Y);
        g_hat = (x < -0.5f  ? Pad::LEFT
                 : x > 0.5f ? Pad::RIGHT
                            : 0) |
                (y < -0.5f  ? Pad::UP
                 : y > 0.5f ? Pad::DOWN
                            : 0) |
                (std::max(axis(AMOTION_EVENT_AXIS_LTRIGGER), axis(AMOTION_EVENT_AXIS_BRAKE)) > 0.5f ? Pad::L2 : 0) |
                (std::max(axis(AMOTION_EVENT_AXIS_RTRIGGER), axis(AMOTION_EVENT_AXIS_GAS)) > 0.5f ? Pad::R2 : 0);
    }
    g_pad.buttons = g_keys | g_hat;
    return 1;
}

bool pollEvent(int timeoutMs) {
    android_poll_source* source = nullptr;
    if (ALooper_pollOnce(timeoutMs, nullptr, nullptr, reinterpret_cast<void**>(&source)) < 0)
        return false;
    if (source)
        source->process(g_app, source);
    return true;
}
} // namespace

bool create(const char*, int, int) {
    g_app = GetAndroidApp();
    g_app->onAppCmd = command;
    g_app->onInputEvent = input;
    while (!g_window && !closeRequested())
        pollEvent(-1);
    if (g_window)
        drakanAndroidInstallTouch(ANativeWindow_getWidth(g_window), ANativeWindow_getHeight(g_window));
    return g_window != nullptr && !closeRequested();
}

void pump() {
    pollEvent(minimized() ? 30 : 0);
    for (int remaining = 63; remaining > 0 && !closeRequested() && pollEvent(0); --remaining) {
    }
    FrameInput frame;
    frame.focused = focused();
    clientSize(frame.clientW, frame.clientH);
    if (frame.focused)
        frame.gamepad = g_pad;
    drakanPortablePublishInput(frame);
}

void show() {}
void destroy() {
    setSurfaceCallback(nullptr, nullptr);
    g_window = nullptr;
    g_app->onAppCmd = nullptr;
    g_app->onInputEvent = nullptr;
}
void* handle() {
    return g_window;
}
bool closeRequested() {
    return g_close.load();
}
void requestClose() {
    g_close.store(true);
}
void notice(const char* title, const char* message) {
    std::fprintf(stderr, "[android] %s: %s\n", title, message);
}
void setModalTick(void (*)(void*), void*) {}
void setHideCursor(bool) {}
void setPosition(int, int) {}
Surface surface() {
    return {Surface::Kind::Android, nullptr, g_window};
}
bool clientSize(int& w, int& h) {
    if (!g_window)
        return false;
    w = ANativeWindow_getWidth(g_window);
    h = ANativeWindow_getHeight(g_window);
    return w > 0 && h > 0;
}
bool minimized() {
    return !g_window || g_paused;
}
bool focused() {
    return g_focused && !minimized();
}
void setFullscreen(bool) {}
bool fullscreen() {
    return true;
}
bool monitorSize(int& w, int& h) {
    return clientSize(w, h);
}
void setClientSize(int, int) {}
double refreshSeconds() {
    return 0;
}
bool keyDown(int) {
    return false;
}
void setSurfaceCallback(bool (*fn)(void*, void*, int, int), void* ctx) {
    g_surfaceChanged = fn;
    g_surfaceContext = ctx;
}
} // namespace drakan_win
