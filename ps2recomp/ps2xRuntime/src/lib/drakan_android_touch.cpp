#include "drakan_android_touch.h"

#include "drakan_lifecycle.h"
#include "input/FrameInput.h"
#include "gameui/Addresses.h"
#include "settings/Bindings.h"

#include <android_native_app_glue.h>
#include <imgui.h>
#include <raylib.h>
#include <string_view>

#include <algorithm>
#include <array>
#include <cmath>
#include <cfloat>
#include <deque>
#include <mutex>
#include <utility>

extern "C" android_app* GetAndroidApp();

namespace {
using namespace drakan_input;

enum class Mode { Loading, Movie, Prompt, Game, Dragon, Death, Menu, HostMenu };
constexpr bool playing(Mode mode) {
    return mode == Mode::Game || mode == Mode::Dragon;
}
enum Action { Attack, Magic, Jump, Crouch, Use, Next, Quick, Lock, View, Inventory, Pause, Special, ActionCount };
struct Button {
    const char* foot;
    const char* dragon;
    unsigned footCommand;
    unsigned dragonCommand;
    uint16_t fixedMask = 0;
};
constexpr std::array<Button, ActionCount> kButtons{{
    {"Attack", "Breath", 0x4006, 0x4006},
    {"Parry / Magic", "Alt breath", 0x4007, 0x4007},
    {"Jump", "Climb", 0x4011, 0x4011},
    {"Crouch", "Dive", 0x4012, 0x4012},
    {"Use", "Prev breath", 0x4009, 0x4034},
    {"Cycle", "Cycle", 0x400c, 0x400c},
    {"Quick items", "Use", 0x403a, 0x4009},
    {"Lock", "Lock", 0x400b, 0x400b},
    {"View", "View", 0, 0, Pad::R3},
    {"Inventory", "Inventory", 0, 0, Pad::SELECT},
    {"Pause", "Pause", 0, 0, Pad::START},
    {"Special", "", 0, 0},
}};

uint16_t padButton(Action action, bool dragon, uint16_t modifier) {
    const auto& button = kButtons[action];
    if (button.fixedMask)
        return button.fixedMask;
    if (action == Special)
        return modifier;
    const auto mode = dragon ? dsettings::PadMode::OnArokh : dsettings::PadMode::OnFoot;
    const unsigned command = dragon ? button.dragonCommand : button.footCommand;
    const char* id = dsettings::padButtonFor(command, dsettings::controllerScheme(), mode);
    if (!id)
        return 0;
    constexpr std::pair<std::string_view, uint16_t> masks[] = {{"TRIANGLE", Pad::TRIANGLE},
                                                               {"CROSS", Pad::CROSS},
                                                               {"SQUARE", Pad::SQUARE},
                                                               {"CIRCLE", Pad::CIRCLE},
                                                               {"L1", Pad::L1},
                                                               {"L2", Pad::L2},
                                                               {"R1", Pad::R1},
                                                               {"R2", Pad::R2}};
    for (const auto& [name, mask] : masks)
        if (id == name)
            return mask;
    return 0;
}

struct Layout {
    float width, height, unit, radius;
    Vector2 movement;
    Rectangle back, retry, returnToTitle, trayButton, trayPanel;
    Rectangle attack, jump, interact, inventory, pause, crouch, lock, next;
    std::array<Rectangle, 4> traySlots;
};
constexpr bool thumbButton(Action action, bool dragon) {
    return action == Attack || action == Jump || action == (dragon ? Crouch : Use);
}
Rectangle actionRect(const Layout& layout, Action action, bool dragon, bool trayOpen) {
    switch (action) {
        case Attack:
            return layout.attack;
        case Jump:
            return layout.jump;
        case Inventory:
            return layout.inventory;
        case Pause:
            return layout.pause;
        case Lock:
            return layout.lock;
        case Next:
            return layout.next;
        case Use:
        case Crouch:
            if (thumbButton(action, dragon))
                return layout.interact;
            if (action == Crouch)
                return layout.crouch;
            break;
        default:
            break;
    }
    if (!trayOpen || (dragon && action == Quick && dsettings::controllerScheme() == 0))
        return {};
    const std::array<Action, 4> extras{Magic, Quick, View, dragon ? Use : Special};
    const auto at = std::find(extras.begin(), extras.end(), action);
    return at == extras.end() ? Rectangle{} : layout.traySlots[at - extras.begin()];
}
Vector2 center(Rectangle rect) {
    return {rect.x + rect.width * .5f, rect.y + rect.height * .5f};
}
Layout makeLayout(int width, int height) {
    const float w = float(std::max(1, width)), h = float(std::max(1, height));
    // Keep the two thumb clusters inside the short edges on wide, cutout displays.
    const float inset = std::clamp((w - h * 1.6f) * .16f, 0.f, h * .08f);
    const float u = std::min(h, (w - 2 * inset) / 1.55f) * .10f;
    Layout result{};
    result.width = w;
    result.height = h;
    result.unit = u;
    result.radius = .86f * u;
    result.movement = {2.30f * u, h - 2.76f * u};
    result.back = {w - 2.0f * u, .45f * u, 1.45f * u, .82f * u};
    result.retry = {w / 2 - 2.72f * u, h * .36f, 2.6f * u, .9f * u};
    result.returnToTitle = {w / 2 + .12f * u, h * .36f, 2.6f * u, .9f * u};
    result.crouch = {.55f * u, h - 4.65f * u, 1.58f * u, .82f * u};
    result.trayButton = {2.25f * u, result.crouch.y, 1.29f * u, .82f * u};
    result.trayPanel = {.55f * u, h - 6.58f * u, 4.47f * u, 1.79f * u};
    for (size_t i = 0; i < result.traySlots.size(); ++i)
        result.traySlots[i] = {(.68f + float(i % 2) * 2.12f) * u, result.trayPanel.y + (.10f + float(i / 2) * .81f) * u,
                               2.03f * u, .75f * u};
    result.attack = {w - 2.02f * u, h - 3.16f * u, 1.53f * u, 1.53f * u};
    result.jump = {w - 3.35f * u, h - 3.57f * u, 1.19f * u, 1.19f * u};
    result.interact = {w - 1.85f * u, h - 4.54f * u, 1.15f * u, 1.15f * u};
    result.lock = {w - 3.15f * u, h - 5.59f * u, 1.22f * u, .82f * u};
    result.next = {w - 1.78f * u, h - 5.59f * u, 1.22f * u, .82f * u};
    result.inventory = {w - 3.60f * u, .45f * u, 1.68f * u, .82f * u};
    result.pause = {w - 1.78f * u, .45f * u, 1.29f * u, .82f * u};
    result.movement.x += inset;
    for (auto* left : {&result.crouch, &result.trayButton, &result.trayPanel})
        left->x += inset;
    for (auto& slot : result.traySlots)
        slot.x += inset;
    for (auto* right : {&result.attack, &result.jump, &result.interact, &result.lock, &result.next, &result.inventory,
                        &result.pause, &result.back})
        right->x -= inset;
    return result;
}

struct Stick {
    int id = -1;
    Vector2 origin{}, point{};

    Vector2 deflection(float radius) const {
        const Vector2 delta{(point.x - origin.x) / radius, (origin.y - point.y) / radius};
        const float length = std::hypot(delta.x, delta.y);
        if (id < 0 || length <= .12f)
            return {};
        const float scale = std::min(1.f, (length - .12f) / .88f) / length;
        return {delta.x * scale, delta.y * scale};
    }
};

struct Pointer {
    struct Edge {
        Vector2 point;
        bool down;
    };
    int id = -1;
    Vector2 point{};
    std::deque<Edge> edges;
    bool delivered = false;
    bool back = false;

    void read(FrameInput& frame) {
        if (!frame.mouseDown && !frame.mousePressed && !frame.wheel) {
            frame.cursorX = -1;
            frame.cursorY = -1;
        }
        if (!edges.empty()) {
            const auto edge = edges.front();
            edges.pop_front();
            if (edge.down != delivered) {
                if (edge.down)
                    frame.mousePressed |= MBTN_LEFT;
                else
                    frame.mouseReleased |= MBTN_LEFT;
            }
            delivered = edge.down;
            frame.cursorX = int(edge.point.x);
            frame.cursorY = int(edge.point.y);
        } else if (delivered) {
            frame.cursorX = int(point.x);
            frame.cursorY = int(point.y);
        }
        if (delivered)
            frame.mouseDown |= MBTN_LEFT;
        if (std::exchange(back, false)) {
            frame.keyPressed.set(0x01); // Escape uses the existing Back action, including inventory's Select mapping.
            frame.keyDown.set(0x01);
        }
    }
};

struct TouchState {
    Layout layout{};
    Mode guestMode = Mode::Prompt;
    uint32_t guestScreen = 0;
    bool hostMenu = false, showControls = true, trayOpen = false;
    uint16_t promptButtons = 0;
    std::array<int, ActionCount> holders{};
    std::bitset<ActionCount> pending;
    Stick movement, camera;
    Vector2 swipe{};
    Pointer pointer;

    Mode mode() const { return hostMenu ? Mode::HostMenu : guestMode; }

    void cancel() {
        movement = {};
        camera = {};
        swipe = {};
        trayOpen = false;
        holders.fill(-1);
        pending.reset();
        promptButtons = 0;
        // Cancel pending presses, including a tap queued on a screen that has since closed.
        pointer = {};
    }

    void back() {
        if (playing(mode()))
            pending.set(Pause);
        else if (mode() == Mode::Death)
            promptButtons |= Pad::START | Pad::CIRCLE;
        else
            pointer.back = true;
    }

    void down(int id, Vector2 pos) {
        const Mode current = mode();
        if (current == Mode::Loading)
            return;
        if (current == Mode::Movie) {
            if (CheckCollisionPointRec(pos, layout.back))
                back();
            return;
        }
        if (!playing(current)) {
            showControls = true;
            if (current == Mode::Prompt)
                promptButtons |= Pad::CROSS;
            else if (current == Mode::Death) {
                if (CheckCollisionPointRec(pos, layout.retry))
                    promptButtons |= Pad::CROSS;
                else if (CheckCollisionPointRec(pos, layout.returnToTitle))
                    back();
            } else if (current == Mode::Menu && CheckCollisionPointRec(pos, layout.back))
                back();
            // Reserve space for both edges of a tap during slow frames, including the eventual release.
            else if (pointer.id < 0 && pointer.edges.size() <= 30) {
                pointer.id = id;
                pointer.point = pos;
                pointer.edges.push_back({pos, true});
            }
            return;
        }
        if (!std::exchange(showControls, true))
            return;
        if (CheckCollisionPointRec(pos, layout.trayButton)) {
            trayOpen = !trayOpen;
            return;
        }
        const bool dragon = current == Mode::Dragon;
        for (int i = 0; i < ActionCount; ++i) {
            const Rectangle rect = actionRect(layout, Action(i), dragon, trayOpen);
            const bool hit = thumbButton(Action(i), dragon)
                                 ? CheckCollisionPointCircle(pos, center(rect), rect.width * .5f)
                                 : rect.width > 0 && CheckCollisionPointRec(pos, rect);
            if (hit) {
                if (holders[i] < 0) {
                    holders[i] = id;
                    pending.set(i);
                }
                return;
            }
        }
        if (trayOpen && CheckCollisionPointRec(pos, layout.trayPanel))
            return;
        if (movement.id < 0 && pos.x < layout.width * .40f && pos.y > layout.height * .45f) {
            const bool onStick = CheckCollisionPointCircle(pos, layout.movement, layout.radius);
            movement = {id, onStick ? layout.movement : pos, pos};
        } else if (camera.id < 0 && pos.x >= layout.width * .40f)
            camera = {id, pos, pos};
    }

    void move(int id, Vector2 pos) {
        if (movement.id == id)
            movement.point = pos;
        if (camera.id == id) {
            swipe.x += pos.x - camera.point.x;
            swipe.y += camera.point.y - pos.y;
            camera.point = pos;
        }
        if (pointer.id == id)
            pointer.point = pos;
    }

    void up(int id, Vector2 pos) {
        if (movement.id == id)
            movement = {};
        if (camera.id == id) {
            move(id, pos);
            camera = {};
        }
        for (auto& holder : holders)
            if (holder == id)
                holder = -1;
        if (pointer.id == id) {
            pointer.id = -1;
            pointer.edges.push_back({pos, false});
        }
    }

    GamepadState pad(uint16_t modifier, float seconds) {
        GamepadState result;
        if (playing(mode())) {
            const auto left = movement.deflection(layout.radius);
            const float swipeScale = std::max(1.f, layout.height * 1.15f * std::max(seconds, 1.f / 120.f));
            const bool browsing = holders[Quick] >= 0 && mode() == Mode::Game;
            const Vector2 right = browsing ? camera.deflection(layout.radius)
                                           : Vector2{std::clamp(swipe.x / swipeScale, -1.f, 1.f),
                                                     std::clamp(swipe.y / swipeScale, -1.f, 1.f)};
            result.lx = left.x;
            result.ly = left.y;
            result.rx = right.x;
            result.ry = right.y;
            for (int i = 0; i < ActionCount; ++i)
                if (holders[i] >= 0 || pending.test(i))
                    result.buttons |= padButton(Action(i), mode() == Mode::Dragon, modifier);
        } else {
            result.buttons = promptButtons;
        }
        pending.reset();
        promptButtons = 0;
        swipe = {};
        result.connected = result.touchscreen = result.buttons || result.lx || result.ly || result.rx || result.ry;
        return result;
    }
};

std::mutex g_touchMutex;
TouchState g_touch;
bool g_ootfOpening = false; // Set and read at guest call boundaries on the EE thread.
decltype(android_app::onInputEvent) g_previousInput = nullptr;
decltype(android_app::onAppCmd) g_previousCommand = nullptr;

void appCommand(android_app* app, int32_t command) {
    if (command == APP_CMD_LOST_FOCUS || command == APP_CMD_PAUSE || command == APP_CMD_TERM_WINDOW) {
        std::lock_guard lock(g_touchMutex);
        g_touch.cancel();
    }
    if (g_previousCommand)
        g_previousCommand(app, command);
}

int32_t inputEvent(android_app* app, AInputEvent* event) {
    const int type = AInputEvent_getType(event);
    if (type == AINPUT_EVENT_TYPE_KEY && AKeyEvent_getKeyCode(event) == AKEYCODE_BACK) {
        if (AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_DOWN && AKeyEvent_getRepeatCount(event) == 0) {
            std::lock_guard lock(g_touchMutex);
            g_touch.back();
        }
        return 1;
    }
    if (type != AINPUT_EVENT_TYPE_MOTION ||
        (AInputEvent_getSource(event) & AINPUT_SOURCE_TOUCHSCREEN) != AINPUT_SOURCE_TOUCHSCREEN)
        return g_previousInput ? g_previousInput(app, event) : 0;

    std::lock_guard lock(g_touchMutex);
    const int action = AMotionEvent_getAction(event);
    const int code = action & AMOTION_EVENT_ACTION_MASK;
    const size_t index = (action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
    const auto point = [&](size_t i) { return Vector2{AMotionEvent_getX(event, i), AMotionEvent_getY(event, i)}; };
    switch (code) {
        case AMOTION_EVENT_ACTION_DOWN:
        case AMOTION_EVENT_ACTION_POINTER_DOWN:
            g_touch.down(AMotionEvent_getPointerId(event, index), point(index));
            break;
        case AMOTION_EVENT_ACTION_MOVE:
            for (size_t i = 0; i < AMotionEvent_getPointerCount(event); ++i)
                g_touch.move(AMotionEvent_getPointerId(event, i), point(i));
            break;
        case AMOTION_EVENT_ACTION_POINTER_UP:
        case AMOTION_EVENT_ACTION_UP:
            g_touch.up(AMotionEvent_getPointerId(event, index), point(index));
            break;
        case AMOTION_EVENT_ACTION_CANCEL:
            g_touch.cancel();
            break;
    }
    return 1;
}

constexpr ImU32 kObsidian = IM_COL32(22, 24, 29, 170);
constexpr ImU32 kBrass = IM_COL32(224, 190, 135, 198);
constexpr ImU32 kIvory = IM_COL32(252, 243, 223, 255);
constexpr ImU32 kEmber = IM_COL32(129, 66, 37, 200);
constexpr ImU32 kPressed = IM_COL32(162, 95, 51, 235);
struct TouchDraw {
    ImDrawList& draw;
    ImFont* font;
    float size;

    void capsule(Rectangle rect, ImU32 fill) const {
        draw.AddRectFilled({rect.x, rect.y}, {rect.x + rect.width, rect.y + rect.height}, fill, rect.height * .24f);
    }

    void button(Rectangle rect, const char* text, bool held = false, bool round = false, bool attack = false) const {
        const ImU32 fill = held ? kPressed : attack ? kEmber : kObsidian;
        const auto mid = center(rect);
        if (round) {
            draw.AddCircleFilled({mid.x, mid.y}, rect.width * .5f, fill);
            draw.AddCircle({mid.x, mid.y}, rect.width * .5f, attack || held ? kBrass : IM_COL32(245, 239, 227, 100), 0,
                           std::max(1.f, size * .055f));
        } else {
            capsule(rect, fill);
        }
        const auto measured = font->CalcTextSizeA(size, FLT_MAX, 0, text);
        const float fitted = size * std::min({1.f, rect.width * .87f / std::max(measured.x, 1.f),
                                              rect.height * .78f / std::max(measured.y, 1.f)});
        const auto extent = font->CalcTextSizeA(fitted, FLT_MAX, 0, text);
        draw.AddText(font, fitted, {mid.x - extent.x * .5f, mid.y - extent.y * .5f}, kIvory, text);
    }
};
} // namespace

void drakanAndroidInstallTouch(int width, int height) {
    auto* app = GetAndroidApp();
    static const auto levelListener =
        drakan_lifecycle::subscribe(drakan_lifecycle::Kind::AfterLevelLoad, [](const drakan_lifecycle::Event& event) {
            g_ootfOpening = event.ok && event.level == "OotF 00 - Intro";
        });
    (void)levelListener;
    g_touch.layout = makeLayout(width, height);
    g_touch.cancel();
    g_previousInput = std::exchange(app->onInputEvent, &inputEvent);
    g_previousCommand = std::exchange(app->onAppCmd, &appCommand);
}

void drakanAndroidReadTouch(FrameInput& frame, uint32_t screen, int screenId, bool gameplay, bool dragon, bool dead,
                            bool physicalPadEnabled, uint16_t specialModifier) {
    std::lock_guard lock(g_touchMutex);
    const Mode next = screenId == int(gameui::addr::saveui::kScreenLoading) || (!screen && g_ootfOpening)
                          ? Mode::Loading
                      : screenId == int(gameui::addr::title::kScreenIntroMovie) ||
                              screenId == int(gameui::addr::title::kScreenLogoMovie)
                          ? Mode::Movie
                      : screen   ? Mode::Menu
                      : gameplay ? (dead     ? Mode::Death
                                    : dragon ? Mode::Dragon
                                             : Mode::Game)
                                 : Mode::Prompt;
    if (g_touch.guestMode != next || g_touch.guestScreen != screen)
        g_touch.cancel();
    g_touch.guestMode = next;
    g_touch.guestScreen = screen;
    if (!frame.focused || g_touch.hostMenu)
        return;
    g_touch.pointer.read(frame);
    const auto touch = g_touch.pad(specialModifier, frame.frameSeconds);
    auto& pad = frame.gamepad;
    const bool physicalInput =
        physicalPadEnabled && pad.connected && (pad.buttons || pad.lx || pad.ly || pad.rx || pad.ry);
    if (touch.connected)
        pad = touch;
    else if (physicalInput && g_touch.movement.id < 0 && g_touch.camera.id < 0)
        g_touch.showControls = false;
}

void drakanAndroidReadUiTouch(FrameInput& frame) {
    std::lock_guard lock(g_touchMutex);
    if (frame.focused && g_touch.hostMenu)
        g_touch.pointer.read(frame);
}

void drakanAndroidDrawTouch(ImDrawList& draw, ImFont* font, int width, int height, bool hostMenu) {
    std::lock_guard lock(g_touchMutex);
    if (g_touch.hostMenu != hostMenu || g_touch.layout.width != width || g_touch.layout.height != height) {
        g_touch.cancel();
        g_touch.layout = makeLayout(width, height);
    }
    g_touch.hostMenu = hostMenu;
    const Mode mode = g_touch.mode();
    const Layout& layout = g_touch.layout;
    const TouchDraw canvas{draw, font ? font : ImGui::GetFont(), std::max(11.f, layout.unit * .25f)};
    if ((mode == Mode::Menu || mode == Mode::Movie) && g_touch.showControls)
        canvas.button(layout.back, mode == Mode::Movie ? "Skip" : "Back");
    if (mode == Mode::Death && g_touch.showControls) {
        canvas.button(layout.retry, "Load last save");
        canvas.button(layout.returnToTitle, "Main menu");
    }
    if (!playing(mode) || !g_touch.showControls)
        return;
    const auto knob = g_touch.movement.deflection(layout.radius);
    const Vector2 movement = g_touch.movement.id < 0 ? layout.movement : g_touch.movement.origin;
    draw.AddCircleFilled({movement.x, movement.y}, layout.radius, IM_COL32(22, 24, 29, 102));
    draw.AddCircle({movement.x, movement.y}, layout.radius, IM_COL32(245, 239, 227, 115), 0, layout.unit * .014f);
    draw.AddCircleFilled({movement.x + knob.x * layout.radius * .58f, movement.y - knob.y * layout.radius * .58f},
                         layout.radius * .30f, kBrass);
    if (g_touch.trayOpen)
        canvas.capsule(layout.trayPanel, IM_COL32(20, 23, 27, 225));
    canvas.button(layout.trayButton, g_touch.trayOpen ? "Close" : "More", g_touch.trayOpen);
    const bool dragon = mode == Mode::Dragon;
    for (int i = 0; i < ActionCount; ++i) {
        const auto rect = actionRect(layout, Action(i), dragon, g_touch.trayOpen);
        if (rect.width <= 0)
            continue;
        const auto* label = dragon ? kButtons[i].dragon : kButtons[i].foot;
        if (i == Magic && !dragon && !dsettings::gameHasSpells())
            label = "Parry";
        canvas.button(rect, label, g_touch.holders[i] >= 0, thumbButton(Action(i), dragon), i == Attack);
    }
}
