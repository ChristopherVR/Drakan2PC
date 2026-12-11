// Unit tests for the strip ("I"), map ("M") and pause (Esc) screens of drakan::gameui, plus the reader / model
// additions they use. Synthetic guest only (ScreenFixture.h), no window.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "ScreenFixture.h"
#include "gameui/MapScreen.h"
#include "gameui/PauseScreen.h"
#include "gameui/StripScreen.h"

using namespace gameui;
using gameui::test::ScreenWorld;

static int g_fail = 0, g_checks = 0;
#define CHECK(c)                                                                                                       \
    do {                                                                                                               \
        ++g_checks;                                                                                                    \
        if (!(c)) {                                                                                                    \
            ++g_fail;                                                                                                  \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c);                                                   \
        }                                                                                                              \
    } while (0)

namespace {

const Viewport kAspects[] = {{0, 0, 1440, 1080}, {0, 0, 1920, 1080}, {0, 0, 2560, 1080},
                             {0, 0, 3840, 2160}, {0, 0, 1024, 768},  {100, 50, 1600, 900}};

UiInput keys(std::initializer_list<UiKey> k) {
    UiInput in;
    in.keys = k;
    return in;
}

UiInput pointerAt(const Rect& r, bool click = false, bool dbl = false) {
    UiInput in;
    in.pointerValid = true;
    in.pointerMoved = true;
    in.pointerX = r.cx();
    in.pointerY = r.cy();
    in.leftClick = click;
    in.doubleClick = dbl;
    return in;
}

bool near(float a, float b, float eps = 0.75f) {
    return std::fabs(a - b) <= eps;
}

bool inside(const Rect& inner, const Viewport& vp) {
    return inner.x >= vp.x - 0.5f && inner.y >= vp.y - 0.5f && inner.right() <= vp.x + vp.w + 0.5f &&
           inner.bottom() <= vp.y + vp.h + 0.5f;
}

bool inside(const Rect& inner, const Rect& outer) {
    return inside(inner, Viewport{outer.x, outer.y, outer.w, outer.h});
}

bool overlaps(const Rect& a, const Rect& b) {
    return a.x < b.right() && b.x < a.right() && a.y < b.bottom() && b.y < a.bottom();
}

bool hasText(const DrawList& d, const std::string& s) {
    for (const DrawCmd& c : d.commands())
        if (c.kind == DrawKind::Text && c.text == s)
            return true;
    return false;
}

int count(const DrawList& d, DrawKind k) {
    int n = 0;
    for (const DrawCmd& c : d.commands())
        n += c.kind == k;
    return n;
}

const UiAction* findAction(const FrameOutput& o, ActionKind k) {
    for (const UiAction& a : o.actions)
        if (a.kind == k)
            return &a;
    return nullptr;
}

const HitTarget* target(const std::vector<HitTarget>& ts, TargetKind k, int index) {
    for (const HitTarget& t : ts)
        if (t.id.kind == k && t.id.index == index)
            return &t;
    return nullptr;
}

const Hint* hint(const std::vector<Hint>& hs, Prompt p) {
    for (const Hint& h : hs)
        if (h.prompt == p)
            return &h;
    return nullptr;
}

// ---- reader / model additions ----

void testReaderQuests() {
    ScreenWorld w;
    Snapshot s = w.read();
    CHECK(s.quests.size() == 7);
    CHECK(s.quests[0].listed() && !s.quests[0].done() && s.quests[0].textResident && s.quests[0].captionResident &&
          s.quests[0].caption == "The Palace");
    CHECK(s.quests[1].done() && s.quests[1].listed() && !s.quests[1].captionResident);
    CHECK(!s.quests[2].textResident && s.quests[2].text.empty() && s.quests[2].optional);
    CHECK(s.mapRegion == -1); // no map section in the fixture
    CHECK(currentRegion(s) == 0 && locationName(s) == "Surdana" && locationName(s, "Level 1A") == "Level 1A");

    // Display order: main open, main done, optional open...
    const std::vector<const QuestEntry*> o = orderedObjectives(s, true);
    CHECK(o.size() == 4 && o[0]->index == 0 && o[1]->index == 1 && o[2]->index == 2 && o[3]->index == 3);
    const std::vector<const QuestEntry*> open = orderedObjectives(s, false);
    CHECK(open.size() == 3 && open[1]->index == 2);
    // Fallbacks: text, caption, region name, then the location given.
    CHECK(objectiveLabel(s, s.quests[0], "x") == "Find Lady Myschala at the palace in Surdana.");
    CHECK(objectiveLabel(s, s.quests[2], "x") == "The Old Mill");
    CHECK(objectiveLabel(s, s.quests[3], "x") == "Surdana");
    QuestEntry orphan = s.quests[3];
    orphan.region = 9;
    CHECK(objectiveLabel(s, orphan, "Level 1A") == "Level 1A");

    // The native map section's region, when the inventory screen has its five sections.
    const uint32_t sections = w.g.alloc(0x20), map = w.g.alloc(0x100);
    w.g.w32(w.g.screen + addr::screen::kSections, sections);
    w.g.w32(w.g.screen + addr::screen::kSectionCount, 5);
    w.g.w32(sections + addr::section::kMapSectionIndex * 4, map);
    w.g.w32(map + addr::section::kMapRegion, 4);
    w.g.setRegion(4, "Wartok Canyon");
    s = w.read();
    CHECK(s.mapRegion == 4 && currentRegion(s) == 4 && locationName(s) == "Wartok Canyon");
    w.g.w32(map + addr::section::kMapRegion, 77); // out of range: ignored
    s = w.read();
    CHECK(s.mapRegion == -1);

    // On the dragon the quests are still read (the pause / map screens show them).
    const uint32_t dragon = w.g.alloc(0x100);
    w.g.w16(dragon + addr::actor::kResIndex, static_cast<uint16_t>(w.g.resource(addr::cls::kDragon, w.g.props())));
    w.g.w32(gameui::test::FakeGame::kCtx + addr::ctx::kPlayerActor, dragon);
    w.g.w32(addr::kTopScreenPtr, 0);
    w.g.w32(addr::kStatsBlock + addr::stats::kInventoryOpen, 0);
    s = w.read();
    CHECK(s.native.onDragon && !s.native.valid && s.items.empty() && s.quests.size() == 7 && !s.regions.empty());
}

// ---- strip ----

void testStripLayout() {
    for (const Viewport& vp : kAspects) {
        const StripScreen::Layout l = StripScreen::layoutFor(vp);
        const Rect c0 = l.cell(0), c23 = l.cell(23);
        // Sized by the screen height: 0.05 .. 0.06 H per cell (4:3 and narrower shrink only slightly).
        CHECK(c0.h / vp.h >= 0.05f && c0.h / vp.h <= 0.06f);
        CHECK(near(c0.w, c0.h));
        // The plate (grid + card) centred horizontally, flush with the bottom (a small margin), entirely on screen,
        // card beside the bar.
        CHECK(near(l.plate.cx(), vp.x + vp.w * 0.5f));
        const float margin = vp.y + vp.h - l.bar.bottom();
        CHECK(margin > 0 && margin / vp.h < 0.02f);
        CHECK(inside(l.bounds(), vp));
        CHECK(l.card.x >= l.bar.right() && near(l.card.bottom(), l.bar.bottom()));
        CHECK(l.hints.bottom() <= l.bar.y && !overlaps(l.hints, l.card));
        CHECK(c0.x > l.bar.x && c23.right() < l.bar.right() && c23.bottom() < l.bar.bottom());
        // One plate holds it all; the native grid (icon crops) lies under it, well above the host cells' size.
        CHECK(inside(l.bar, l.plate) && inside(l.card, l.plate) && inside(l.hints, l.plate));
        CHECK(inside(l.nativeGrid, l.plate) && l.nativeGrid.w > (c23.right() - c0.x) * 1.4f);
        // Leaves the world above visible: the strip uses the bottom third at most.
        CHECK(l.bounds().y - vp.y > vp.h * 0.66f);
    }
    // Same proportions on 16:9 at two resolutions.
    const StripScreen::Layout a = StripScreen::layoutFor({0, 0, 1920, 1080}),
                              b = StripScreen::layoutFor({0, 0, 3840, 2160});
    CHECK(near(a.cell(5).x * 2, b.cell(5).x, 1.5f) && near(a.card.w * 2, b.card.w, 1.5f));
}

void testStripNavigationAndActions() {
    ScreenWorld w;
    ReaderState st;
    Snapshot s = w.read(st);
    StripScreen scr;
    const Viewport vp{0, 0, 1920, 1080};
    scr.open(s);
    FrameOutput o = scr.frame(s, {}, vp);
    CHECK(scr.isOpen() && scr.focus() == (TargetId{TargetKind::GridCell, 0}));
    // No full-screen backdrop: the world stays visible; a gradient sits behind the bar.
    bool backdrop = false;
    for (const DrawCmd& c : o.draw.commands())
        backdrop |= c.kind == DrawKind::Panel && c.panel == PanelStyle::Backdrop;
    CHECK(!backdrop && count(o.draw, DrawKind::Gradient) >= 1 && count(o.draw, DrawKind::WorldView) == 0);
    // Item icons through the same ImageRef crops as the Tab screen (by slot), with the category fallback.
    int icons = 0;
    for (const DrawCmd& c : o.draw.commands())
        if (c.kind == DrawKind::Image && c.image.kind == ImageKind::ItemIcon &&
            c.fallback.kind == ImageKind::CategoryIcon)
            ++icons;
    CHECK(icons >= static_cast<int>(s.items.size()));
    // Equipped mark and quick-slot numbers (elixir 1, arrows 2).
    CHECK(hasText(o.draw, "E") && hasText(o.draw, "1") && hasText(o.draw, "2"));
    // The dagger is equipped and cannot be dropped: Equip and Drop disabled, focus steers the native selection.
    CHECK(hint(scr.hints(), Prompt::Confirm) && !hint(scr.hints(), Prompt::Confirm)->enabled);
    CHECK(hint(scr.hints(), Prompt::Secondary) && !hint(scr.hints(), Prompt::Secondary)->enabled);
    CHECK(hint(scr.hints(), Prompt::Back) && hint(scr.hints(), Prompt::Back)->label == "Close");
    o = scr.frame(s, keys({UiKey::Confirm, UiKey::Secondary}), vp);
    CHECK(!findAction(o, ActionKind::UseOrEquip) && !findAction(o, ActionKind::Drop));

    // Right: the bow (1x2 in cell 1); Down from the bow skips its own footprint to row 2.
    o = scr.frame(s, keys({UiKey::Right}), vp);
    CHECK(scr.focus() == (TargetId{TargetKind::GridCell, 1}) && o.sound == UiSound::Move);
    // The bow's details are current: no SelectItem needed; its card shows its lines and the quantity bar.
    CHECK(!findAction(o, ActionKind::SelectItem));
    CHECK(hasText(o.draw, "Short Wood Bow") && hasText(o.draw, "Damage"));
    CHECK(hasText(o.draw, "Durability") && hasText(o.draw, "181 / 200") && !hasText(o.draw, "Arrows"));
    o = scr.frame(s, keys({UiKey::Down}), vp);
    CHECK(scr.focus() == (TargetId{TargetKind::GridCell, 17}));
    // One selection steer in flight at a time: the dagger's (sent on open) finishes first.
    scr.onResult({1, ActionKind::SelectItem, 0, Outcome::Confirmed});
    o = scr.frame(s, keys({UiKey::Up, UiKey::Right}), vp);
    CHECK(scr.focus() == (TargetId{TargetKind::GridCell, 2}));
    // The club has no details yet: focus steers the native selection to it.
    const UiAction* sel = findAction(o, ActionKind::SelectItem);
    CHECK(sel && sel->target == 2 && sel->handle == w.club);
    // Actions carry the item handle.
    o = scr.frame(s, keys({UiKey::Confirm}), vp);
    const UiAction* eq = findAction(o, ActionKind::UseOrEquip);
    CHECK(eq && eq->target == 2 && eq->handle == w.club);
    o = scr.frame(s, keys({UiKey::Secondary}), vp);
    CHECK(findAction(o, ActionKind::Drop) && findAction(o, ActionKind::Drop)->handle == w.club);
    o = scr.frame(s, keys({UiKey::Tertiary}), vp);
    CHECK(findAction(o, ActionKind::ToggleHotSlot) && findAction(o, ActionKind::ToggleHotSlot)->target == 2);
    // No pages or filters on the strip.
    o = scr.frame(s, keys({UiKey::PageNext, UiKey::FilterNext}), vp);
    CHECK(o.actions.empty() || (o.actions.size() == 1 && o.actions[0].kind == ActionKind::SelectItem));
    CHECK(scr.focus() == (TargetId{TargetKind::GridCell, 2}));
    // The wheel walks the grid.
    UiInput wheel;
    wheel.wheel = -1;
    scr.frame(s, wheel, vp);
    CHECK(scr.focus() != (TargetId{TargetKind::GridCell, 2}));
    wheel.wheel = 1;
    scr.frame(s, wheel, vp);
    CHECK(scr.focus() == (TargetId{TargetKind::GridCell, 2}));

    // A refusal shows a toast.
    scr.onResult({7, ActionKind::Drop, 2, Outcome::Refused});
    o = scr.frame(s, {}, vp);
    CHECK(!scr.toast().empty() && hasText(o.draw, scr.toast()));

    // Back closes; a refused Close reopens the strip where it was.
    o = scr.frame(s, keys({UiKey::Back}), vp);
    CHECK(o.wantsClose && findAction(o, ActionKind::Close) && !scr.isOpen() && scr.closePending());
    scr.onResult({8, ActionKind::Close, -1, Outcome::Refused});
    CHECK(scr.isOpen() && !scr.closePending());
    o = scr.frame(s, {}, vp);
    CHECK(scr.focus() == (TargetId{TargetKind::GridCell, 2}));
    // Close (I / Tab / Select) closes immediately too.
    o = scr.frame(s, keys({UiKey::Close}), vp);
    CHECK(o.wantsClose && !scr.isOpen());
}

// Issue #23 on the I strip: a stack of Health Elixirs shows its amount on the cell (not the charges) and on the card.
void testStripElixirStack() {
    ScreenWorld w;
    w.g.setStack(w.elixir, 4);
    ReaderState st;
    Snapshot s = w.read(st);
    StripScreen scr;
    const Viewport vp{0, 0, 1920, 1080};
    scr.open(s);
    FrameOutput o = scr.frame(s, {}, vp);
    Rect cell{};
    for (const HitTarget& t : scr.targets())
        if (t.id.kind == TargetKind::GridCell && t.id.index == 3)
            cell = t.rect;
    auto onCell = [&](const DrawList& d, const std::string& text) {
        int n = 0;
        for (const DrawCmd& c : d.commands())
            n += c.kind == DrawKind::Text && c.text == text && c.rect.cx() >= cell.x && c.rect.cx() <= cell.right() &&
                 c.rect.cy() >= cell.y && c.rect.cy() <= cell.bottom();
        return n;
    };
    CHECK(cell.w > 0 && onCell(o.draw, "4") == 1 && onCell(o.draw, "3") == 0); // 3 / 5 are its charges
    o = scr.frame(s, keys({UiKey::Right, UiKey::Right, UiKey::Right}), vp);
    CHECK(scr.focus() == (TargetId{TargetKind::GridCell, 3}) && hasText(o.draw, "Amount") && hasText(o.draw, "4"));
    w.g.setStack(w.elixir, 1);
    s = w.read(st);
    o = scr.frame(s, {}, vp);
    CHECK(onCell(o.draw, "4") == 0 && onCell(o.draw, "3") == 0 && hasText(o.draw, "Amount"));
}

void testStripMouse() {
    ScreenWorld w;
    Snapshot s = w.read();
    for (const Viewport& vp : {Viewport{0, 0, 1920, 1080}, Viewport{0, 0, 2560, 1080}, Viewport{0, 0, 1440, 1080}}) {
        StripScreen scr;
        scr.open(s);
        scr.frame(s, {}, vp);
        const StripScreen::Layout l = StripScreen::layoutFor(vp);
        // Hover a continuation cell of the armour (2x2 at 5): focus goes to the item's origin.
        FrameOutput o = scr.frame(s, pointerAt(l.cell(14)), vp);
        CHECK(scr.focus() == (TargetId{TargetKind::GridCell, 5}));
        CHECK(scr.hover() == (TargetId{TargetKind::GridCell, 5}));
        // A single click selects, a double click equips.
        o = scr.frame(s, pointerAt(l.cell(5), true), vp);
        CHECK(!findAction(o, ActionKind::UseOrEquip));
        o = scr.frame(s, pointerAt(l.cell(5), true, true), vp);
        CHECK(findAction(o, ActionKind::UseOrEquip) && findAction(o, ActionKind::UseOrEquip)->handle == w.armour);
        // Empty cells are targets too.
        o = scr.frame(s, pointerAt(l.cell(23)), vp);
        CHECK(scr.focus() == (TargetId{TargetKind::GridCell, 23}));
        CHECK(hint(scr.hints(), Prompt::Confirm) && !hint(scr.hints(), Prompt::Confirm)->enabled);
        o = scr.frame(s, keys({UiKey::Confirm}), vp);
        CHECK(o.actions.empty());
        // The Close prompt is clickable; disabled prompts are not.
        const HitTarget* drop = target(scr.targets(), TargetKind::Hint, static_cast<int>(Prompt::Secondary));
        CHECK(drop && !drop->enabled);
        o = scr.frame(s, pointerAt(drop->rect, true), vp);
        CHECK(!findAction(o, ActionKind::Drop));
        const HitTarget* close = target(scr.targets(), TargetKind::Hint, static_cast<int>(Prompt::Back));
        CHECK(close && inside(close->rect, vp));
        o = scr.frame(s, pointerAt(close->rect, true), vp);
        CHECK(o.wantsClose && findAction(o, ActionKind::Close));
    }
    // Right click closes (native parity).
    StripScreen scr;
    scr.open(s);
    UiInput rc;
    rc.rightClick = true;
    FrameOutput o = scr.frame(s, rc, {0, 0, 1920, 1080});
    CHECK(o.wantsClose);
}

void testStripGuards() {
    ScreenWorld w;
    Snapshot s = w.read();
    StripScreen scr;
    const Viewport vp{0, 0, 1920, 1080};
    // In a shop the quick slot is unavailable.
    s.shop.active = true;
    scr.open(s);
    scr.frame(s, keys({UiKey::Right, UiKey::Right}), vp);
    CHECK(hint(scr.hints(), Prompt::Tertiary) && !hint(scr.hints(), Prompt::Tertiary)->enabled);
    FrameOutput o = scr.frame(s, keys({UiKey::Tertiary}), vp);
    CHECK(!findAction(o, ActionKind::ToggleHotSlot));
    // Not available (dragon): a message, no grid targets, Back still closes.
    Snapshot bad;
    bad.native.onDragon = true;
    scr.open(bad);
    o = scr.frame(bad, {}, vp);
    std::string msg;
    for (const DrawCmd& c : o.draw.commands())
        if (c.kind == DrawKind::Text)
            msg += c.text + " ";
    CHECK(msg.find("riding Arokh.") != std::string::npos && msg.find("...") == std::string::npos);
    CHECK(!target(scr.targets(), TargetKind::GridCell, 0) && o.actions.empty());
    o = scr.frame(bad, keys({UiKey::Back}), vp);
    CHECK(o.wantsClose);
    // Names not resident: the card falls back to "..." (the scroll in cell 16).
    scr.open(s);
    s.shop.active = false;
    scr.frame(s, {}, vp);
    o = scr.frame(s, pointerAt(StripScreen::layoutFor(vp).cell(16)), vp);
    CHECK(scr.focus() == (TargetId{TargetKind::GridCell, 16}) && hasText(o.draw, "..."));
}

// ---- map ----

MapInput markersFor(const Snapshot& s, const Rect& image) {
    MapInput m;
    for (const QuestEntry& q : s.quests)
        if (q.marker() && q.enabled) {
            const Vec2 p = MapScreen::markerToScreen(q, image, 512, 512);
            m.markers.push_back({q.index, p.x, p.y});
        }
    return m;
}

void testMapRowsAndFallbacks() {
    ScreenWorld w;
    Snapshot s = w.read();
    MapScreen scr;
    const Viewport vp{0, 0, 1920, 1080};
    const Rect image{100, 40, 1000, 1000};
    scr.open(s);
    FrameOutput o = scr.frame(s, markersFor(s, image), {}, vp);
    // Location, the two sections, the struck-through completed objective, the fallbacks.
    CHECK(hasText(o.draw, "Surdana") && hasText(o.draw, "MAIN OBJECTIVES") && hasText(o.draw, "OPTIONAL OBJECTIVES"));
    CHECK(hasText(o.draw, "PLACES") && hasText(o.draw, "The Old Mill") && hasText(o.draw, "Surdana Gate"));
    CHECK(hasText(o.draw, "Location 2")); // caption not resident
    CHECK(hasText(o.draw, "Escape from the Wartok camp."));
    int strikes = 0;
    for (const DrawCmd& c : o.draw.commands())
        strikes += c.kind == DrawKind::Line && c.rect.h == 0 && c.rect.w > 0 && c.color != 0;
    CHECK(strikes >= 1);
    // First focus: the first open main objective; its marker is ringed.
    CHECK(scr.focus() == (TargetId{TargetKind::Quest, 0}) && scr.selectedQuest() == 0);
    // Disabled markers get no target; quests not in the snapshot are ignored.
    CHECK(!target(scr.targets(), TargetKind::Marker, 6) && target(scr.targets(), TargetKind::Marker, 4));
    MapInput extra = markersFor(s, image);
    extra.markers.push_back({42, 10, 10});
    o = scr.frame(s, extra, {}, vp);
    CHECK(!target(scr.targets(), TargetKind::Marker, 42));
    // Location override; nothing at all falls back to "Map".
    MapInput named = markersFor(s, image);
    named.location = "Level 1A - Surdana";
    o = scr.frame(s, named, {}, vp);
    CHECK(hasText(o.draw, "Level 1A - Surdana"));
    Snapshot empty;
    MapScreen e;
    e.open(empty);
    o = e.frame(empty, {}, {}, vp);
    CHECK(hasText(o.draw, "Map") && hasText(o.draw, "No objectives yet.") && e.selectedQuest() == -1);
    o = e.frame(empty, {}, keys({UiKey::Down, UiKey::Confirm}), vp);
    CHECK(!o.wantsClose && e.isOpen());
}

void testMapLinking() {
    ScreenWorld w;
    Snapshot s = w.read();
    MapScreen scr;
    const Viewport vp{0, 0, 1920, 1080};
    const Rect image{100, 40, 1000, 1000};
    const MapInput m = markersFor(s, image);
    scr.open(s);
    FrameOutput o = scr.frame(s, m, {}, vp);
    // The ring sits on quest 0's marker.
    const Vec2 p0 = MapScreen::markerToScreen(s.quests[0], image, 512, 512);
    bool ring = false;
    for (const DrawCmd& c : o.draw.commands())
        ring |= c.kind == DrawKind::Outline && near(c.rect.cx(), p0.x, 1) && near(c.rect.cy(), p0.y, 1) &&
                c.color == ScreenConfig{}.theme.select;
    CHECK(ring);
    // Confirm jumps to the marker and back.
    CHECK(hint(scr.hints(), Prompt::Confirm) && hint(scr.hints(), Prompt::Confirm)->enabled);
    o = scr.frame(s, m, keys({UiKey::Confirm}), vp);
    CHECK(scr.focus() == (TargetId{TargetKind::Marker, 0}) && scr.selectedQuest() == 0);
    CHECK(hint(scr.hints(), Prompt::Confirm)->label == "Show in List");
    o = scr.frame(s, m, keys({UiKey::Confirm}), vp);
    CHECK(scr.focus() == (TargetId{TargetKind::Quest, 0}));
    // Down walks the list (headings skipped); a row without a marker cannot jump.
    o = scr.frame(s, m, keys({UiKey::Down}), vp);
    CHECK(scr.focus() == (TargetId{TargetKind::Quest, 1}));
    CHECK(!hint(scr.hints(), Prompt::Confirm)->enabled);
    o = scr.frame(s, m, keys({UiKey::Down}), vp);
    CHECK(scr.focus() == (TargetId{TargetKind::Quest, 2}));
    // Left from the list reaches the map's markers.
    o = scr.frame(s, m, keys({UiKey::Left}), vp);
    CHECK(scr.focus().kind == TargetKind::Marker);
    // Pointer on a marker focuses it and highlights its row (selected quest shared).
    const Vec2 p4 = MapScreen::markerToScreen(s.quests[4], image, 512, 512);
    o = scr.frame(s, m, pointerAt({p4.x - 2, p4.y - 2, 4, 4}), vp);
    CHECK(scr.focus() == (TargetId{TargetKind::Marker, 4}) && scr.selectedQuest() == 4);
    CHECK(hasText(o.draw, "Surdana Gate"));
    // Pointer on a row focuses it.
    const HitTarget* row2 = target(scr.targets(), TargetKind::Quest, 2);
    CHECK(row2 != nullptr);
    o = scr.frame(s, m, pointerAt(row2->rect), vp);
    CHECK(scr.focus() == (TargetId{TargetKind::Quest, 2}) && scr.selectedQuest() == 2);
    // Back / right click close.
    o = scr.frame(s, m, keys({UiKey::Back}), vp);
    CHECK(o.wantsClose && !scr.isOpen() && o.actions.empty());
    scr.open(s, 4);
    o = scr.frame(s, m, {}, vp);
    CHECK(scr.focus() == (TargetId{TargetKind::Quest, 4}));
    UiInput rc;
    rc.rightClick = true;
    o = scr.frame(s, m, rc, vp);
    CHECK(o.wantsClose);
}

// The native map selection follows the focused record when it has a marker (rows and markers alike).
void testMapSteersNativeSelection() {
    ScreenWorld w;
    Snapshot s = w.read();
    s.native.section = 3;
    s.native.mapSelection = 4;
    MapScreen scr;
    const Viewport vp{0, 0, 1920, 1080};
    const Rect image{100, 40, 1000, 1000};
    const MapInput m = markersFor(s, image);
    const auto steered = [](const FrameOutput& o, int target) {
        return std::any_of(o.actions.begin(), o.actions.end(),
                           [&](const UiAction& a) { return a.kind == ActionKind::SelectMarker && a.target == target; });
    };
    scr.open(s);
    FrameOutput o = scr.frame(s, m, {}, vp); // quest 0's row: its marker is not the native selection
    CHECK(scr.focus() == (TargetId{TargetKind::Quest, 0}) && steered(o, 0));
    o = scr.frame(s, m, {}, vp);
    CHECK(o.actions.empty());                     // once per focus
    o = scr.frame(s, m, keys({UiKey::Down}), vp); // quest 1 has no marker
    CHECK(o.actions.empty());
    s.native.mapSelection = 0;
    const Vec2 p4 = MapScreen::markerToScreen(s.quests[4], image, 512, 512);
    o = scr.frame(s, m, pointerAt({p4.x - 2, p4.y - 2, 4, 4}), vp);
    CHECK(scr.focus() == (TargetId{TargetKind::Marker, 4}) && steered(o, 4));
    // Not on the map section (or no selection known): nothing is sent.
    s.native.section = 0;
    scr.open(s);
    o = scr.frame(s, m, {}, vp);
    CHECK(o.actions.empty());
}

void testMapAspectAndScroll() {
    ScreenWorld w;
    Snapshot s = w.read();
    for (const Viewport& vp : kAspects) {
        const Rect p = MapScreen::panelRectFor(vp);
        CHECK(inside(p, vp));
        CHECK(near(p.right(), vp.x + vp.w - 40 * std::min(vp.h / 1080, vp.w / 1440), 1));
        CHECK(p.h / vp.h > 0.8f && p.w / vp.w < 0.4f);
        MapScreen scr;
        scr.open(s);
        scr.frame(s, {}, {}, vp);
        CHECK(scr.panelRect() == p);
        for (const HitTarget& t : scr.targets())
            if (t.id.kind == TargetKind::Quest || t.id.kind == TargetKind::Hint)
                CHECK(t.rect.x >= p.x && t.rect.right() <= p.right() && t.rect.bottom() <= p.bottom());
    }
    // Many objectives: the list scrolls to keep the focus visible.
    Snapshot big = s;
    for (int i = 0; i < 30; ++i) {
        QuestEntry q;
        q.index = 100 + i;
        q.type = 1;
        q.enabled = true;
        q.optional = i % 2;
        q.text = "Objective number " + std::to_string(i) + " with a long description that wraps onto two lines";
        big.quests.push_back(q);
    }
    MapScreen scr;
    const Viewport vp{0, 0, 1920, 1080};
    scr.open(big);
    scr.frame(big, {}, {}, vp);
    const Rect p = scr.panelRect();
    for (int i = 0; i < 40; ++i)
        scr.frame(big, {}, keys({UiKey::Down}), vp);
    const HitTarget* f = target(scr.targets(), scr.focus().kind, scr.focus().index);
    CHECK(f && scr.focus().index != 0 && f->rect.y >= p.y && f->rect.bottom() <= p.bottom());
    UiInput wheel;
    wheel.wheel = 3;
    for (int i = 0; i < 60; ++i)
        scr.frame(big, {}, wheel, vp);
    CHECK(scr.focus() == (TargetId{TargetKind::Quest, 0}));
}

void testJournalScroll() {
    Snapshot s;
    s.native.valid = true;
    for (int i = 0; i < 18; ++i) {
        QuestEntry q;
        q.index = 100 + i;
        q.type = 1;
        q.enabled = true;
        q.optional = i >= 12;
        q.text = "Quest " + std::to_string(i);
        q.textResident = true;
        s.quests.push_back(q);
    }
    const Viewport vp{0, 0, 1920, 1080};
    InventoryScreen scr;
    scr.open(s, Page::Journal);
    scr.frame(s, {}, vp);
    CHECK(scr.focus() == (TargetId{TargetKind::Quest, 100}));
    for (int i = 0; i < 11; ++i)
        scr.frame(s, keys({UiKey::Down}), vp);
    CHECK(scr.focus() == (TargetId{TargetKind::Quest, 111}));

    UiInput wheel;
    wheel.wheel = -1;
    const FrameOutput next = scr.frame(s, wheel, vp);
    CHECK(scr.focus() == (TargetId{TargetKind::Quest, 112}));
    CHECK(hasText(next.draw, "Quest 12"));
    for (int i = 0; i < 6; ++i)
        scr.frame(s, keys({UiKey::Down}), vp);
    CHECK(scr.focus() == (TargetId{TargetKind::Quest, 117}));
    CHECK(target(scr.targets(), TargetKind::Quest, 117));
    CHECK(!target(scr.targets(), TargetKind::Quest, 100));

    wheel.wheel = 1;
    for (int i = 0; i < 18; ++i)
        scr.frame(s, wheel, vp);
    CHECK(scr.focus() == (TargetId{TargetKind::Quest, 100}));
    CHECK(target(scr.targets(), TargetKind::Quest, 100));
}

// ---- pause ----

void testPauseRoot() {
    ScreenWorld w;
    Snapshot s = w.read();
    PauseScreen scr;
    PauseState st;
    const Viewport vp{0, 0, 1920, 1080};
    scr.open();
    PauseFrameOutput o = scr.frame(s, st, {}, vp);
    CHECK(scr.isOpen() && scr.page() == PausePage::Root);
    CHECK(scr.focus() == (TargetId{TargetKind::MenuRow, static_cast<int>(PauseRow::Resume)}));
    CHECK(hasText(o.draw, "Resume") && hasText(o.draw, "Save Game") && hasText(o.draw, "Load Game") &&
          hasText(o.draw, "Options") && hasText(o.draw, "Quit") && hasText(o.draw, "Paused"));
    // Status strip: location, up to three open objectives (the done one is not listed), stats.
    CHECK(hasText(o.draw, "Surdana") && hasText(o.draw, "The Old Mill") &&
          !hasText(o.draw, "Escape from the Wartok camp."));
    CHECK(hasText(o.draw, "Health") && hasText(o.draw, "84 / 100") && hasText(o.draw, "Level 3") &&
          hasText(o.draw, "646"));
    bool backdrop = false;
    for (const DrawCmd& c : o.draw.commands())
        backdrop |= c.kind == DrawKind::Panel && c.panel == PanelStyle::Backdrop;
    CHECK(backdrop);

    // Down: Save; Load disabled is skipped; Options; Quit; Up returns.
    st.canLoad = false;
    o = scr.frame(s, st, keys({UiKey::Down}), vp);
    CHECK(scr.focus().index == static_cast<int>(PauseRow::Save) && o.sound == UiSound::Move);
    o = scr.frame(s, st, keys({UiKey::Down}), vp);
    CHECK(scr.focus().index == static_cast<int>(PauseRow::Options));
    CHECK(hasText(o.draw, "Unavailable"));
    o = scr.frame(s, st, keys({UiKey::Down, UiKey::Down}), vp);
    CHECK(scr.focus().index == static_cast<int>(PauseRow::Quit));
    o = scr.frame(s, st, keys({UiKey::Up}), vp);
    CHECK(scr.focus().index == static_cast<int>(PauseRow::Options));

    // Options (phase 1): native, emits OpenOptions and suspends input until reactivate().
    o = scr.frame(s, st, keys({UiKey::Confirm}), vp);
    CHECK(o.actions.size() == 1 && o.actions[0].kind == PauseActionKind::OpenOptions && scr.suspended());
    o = scr.frame(s, st, keys({UiKey::Confirm, UiKey::Back}), vp);
    CHECK(o.actions.empty() && scr.isOpen());
    scr.reactivate();
    CHECK(!scr.suspended());
    o = scr.frame(s, st, keys({UiKey::Up, UiKey::Confirm}), vp); // Up skips the disabled Load
    CHECK(o.actions.size() == 1 && o.actions[0].kind == PauseActionKind::OpenSave);
    scr.reactivate();
    // A row that becomes disabled under the focus: the focus moves on.
    st.canSave = false;
    o = scr.frame(s, st, {}, vp);
    CHECK(scr.focus().index == static_cast<int>(PauseRow::Options));
    o = scr.frame(s, st, keys({UiKey::Down, UiKey::Confirm}), vp);
    CHECK(o.actions.size() == 1 && o.actions[0].kind == PauseActionKind::Quit);
    // The suspension times out (the native child never came).
    PauseConfig quick;
    quick.suspendFrames = 3;
    PauseScreen q(quick);
    q.open();
    q.frame(s, st, keys({UiKey::Down, UiKey::Confirm}), vp);
    CHECK(q.suspended());
    for (int i = 0; i < 3; ++i)
        q.frame(s, st, {}, vp);
    CHECK(!q.suspended());

    // Back resumes and closes; so do Close and right click.
    scr.reactivate();
    o = scr.frame(s, st, keys({UiKey::Back}), vp);
    CHECK(o.wantsResume && o.actions.size() == 1 && o.actions[0].kind == PauseActionKind::Resume && !scr.isOpen());
    scr.open();
    o = scr.frame(s, st, keys({UiKey::Close}), vp);
    CHECK(o.wantsResume);
    scr.open();
    UiInput rc;
    rc.rightClick = true;
    o = scr.frame(s, st, rc, vp);
    CHECK(o.wantsResume);
    // Confirm on Resume.
    scr.open();
    o = scr.frame(s, st, keys({UiKey::Confirm}), vp);
    CHECK(o.wantsResume && o.actions[0].kind == PauseActionKind::Resume);
}

void testPauseMouseAndAspect() {
    ScreenWorld w;
    Snapshot s = w.read();
    PauseState st;
    st.canLoad = false;
    for (const Viewport& vp : kAspects) {
        PauseScreen scr;
        scr.open();
        scr.frame(s, st, {}, vp);
        const LayoutFrame lf = computeFrame(vp);
        for (const HitTarget& t : scr.targets())
            CHECK(inside(t.rect, vp) && t.rect.x >= lf.safe.x - 0.5f && t.rect.right() <= lf.safe.right() + 0.5f);
        const HitTarget* load = target(scr.targets(), TargetKind::MenuRow, static_cast<int>(PauseRow::Load));
        const HitTarget* quit = target(scr.targets(), TargetKind::MenuRow, static_cast<int>(PauseRow::Quit));
        CHECK(load && !load->enabled && !load->navigable && quit && quit->enabled);
        CHECK(near(quit->rect.h / vp.h, 88.0f / 1080 * lf.scale * 1080 / vp.h, 0.001f));
        // Hovering a disabled row does not focus it, clicking it does nothing.
        PauseFrameOutput o = scr.frame(s, st, pointerAt(load->rect, true), vp);
        CHECK(o.actions.empty() && scr.focus().index == static_cast<int>(PauseRow::Resume));
        // Hover focuses, a single click activates.
        o = scr.frame(s, st, pointerAt(quit->rect), vp);
        CHECK(scr.focus().index == static_cast<int>(PauseRow::Quit) && o.actions.empty());
        o = scr.frame(s, st, pointerAt(quit->rect, true), vp);
        CHECK(o.actions.size() == 1 && o.actions[0].kind == PauseActionKind::Quit);
        scr.reactivate();
        // The footer "Resume" prompt is clickable.
        const HitTarget* back = target(scr.targets(), TargetKind::Hint, static_cast<int>(Prompt::Back));
        CHECK(back != nullptr);
        o = scr.frame(s, st, pointerAt(back->rect, true), vp);
        CHECK(o.wantsResume);
    }
}

void testPauseHostOptionsAndMissing() {
    ScreenWorld w;
    Snapshot s = w.read();
    PauseConfig cfg;
    cfg.hostOptions = true;
    PauseScreen scr(cfg);
    PauseState st;
    const Viewport vp{0, 0, 2560, 1080};
    scr.open();
    scr.frame(s, st, keys({UiKey::Down, UiKey::Down, UiKey::Down}), vp);
    CHECK(scr.focus().index == static_cast<int>(PauseRow::Options));
    PauseFrameOutput o = scr.frame(s, st, keys({UiKey::Confirm}), vp);
    CHECK(scr.page() == PausePage::Options && o.actions.empty() && o.sound == UiSound::Confirm);
    CHECK(scr.focus().index == static_cast<int>(PauseRow::Controller) && hasText(o.draw, "PC Settings"));
    CHECK(hint(scr.hints(), Prompt::Back)->label == "Back");
    o = scr.frame(s, st, keys({UiKey::Down, UiKey::Confirm}), vp);
    CHECK(o.actions.size() == 1 && o.actions[0].kind == PauseActionKind::OpenAudio);
    scr.reactivate();
    CHECK(scr.page() == PausePage::Options); // back from the native Audio screen: page kept
    o = scr.frame(s, st, keys({UiKey::Back}), vp);
    CHECK(scr.page() == PausePage::Root && scr.isOpen() && !o.wantsResume);
    CHECK(scr.focus().index == static_cast<int>(PauseRow::Options));
    o = scr.frame(s, st, keys({UiKey::Confirm, UiKey::Down, UiKey::Down, UiKey::Down, UiKey::Down, UiKey::Confirm}),
                  vp);
    CHECK(scr.page() == PausePage::Root); // Options -> Back row
    // Missing strings: no quest text, no region names -> the location override, then "Unknown".
    Snapshot bare = s;
    bare.regions.clear();
    for (QuestEntry& q : bare.quests) {
        q.text.clear();
        q.caption.clear();
    }
    PauseScreen p2;
    p2.open();
    st.location = "";
    o = p2.frame(bare, st, {}, vp);
    CHECK(hasText(o.draw, "Unknown"));
    st.location = "Level 1A - Surdana";
    o = p2.frame(bare, st, {}, vp);
    CHECK(hasText(o.draw, "Level 1A - Surdana"));
    // Nothing read at all (no context): the menu still works.
    Snapshot none;
    o = p2.frame(none, PauseState{}, keys({UiKey::Down, UiKey::Confirm}), vp);
    CHECK(o.actions.size() == 1 && o.actions[0].kind == PauseActionKind::OpenSave &&
          hasText(o.draw, "No open objectives."));
}

// ---- objectives ----

void testObjectivesIni() {
    std::vector<std::string> problems;
    const std::vector<LevelObjectives> t = parseObjectivesIni("\xEF\xBB\xBF; comment\n"
                                                              "objective = outside\n"
                                                              "[Level A]\n"
                                                              "objective = First thing. | done = Find Hider\n"
                                                              "optional = Side thing. | after = Find Hider | done = X\n"
                                                              "colour = red\n"
                                                              "objective = | done = Y\n"
                                                              "# another comment\n"
                                                              "[level b]\r\n"
                                                              "objective = Only one.\r\n"
                                                              "[LEVEL A]\n"
                                                              "objective = Replaced. | when = z\n",
                                                              &problems);
    CHECK(t.size() == 2 && problems.size() == 4);
    const LevelObjectives* a = findLevelObjectives(t, " level a ");
    CHECK(a && a->objectives.size() == 1 && a->objectives[0].text == "Replaced.");
    const LevelObjectives* b = findLevelObjectives(t, "Level B");
    CHECK(b && b->objectives.size() == 1 && b->objectives[0].text == "Only one." && !b->objectives[0].optional);
    CHECK(!findLevelObjectives(t, "Level C"));
    const std::vector<LevelObjectives> one =
        parseObjectivesIni("[L]\nobjective = A. | done = Find Hider\noptional = B. | after = Find Hider | done = X\n");
    CHECK(one.size() == 1 && one[0].objectives.size() == 2);
    CHECK(one[0].objectives[0].done == "Find Hider" && one[0].objectives[0].after.empty());
    CHECK(one[0].objectives[1].optional && one[0].objectives[1].after == "Find Hider" &&
          one[0].objectives[1].done == "X");
    // The built-in Order of the Flame table parses cleanly and covers the campaign's play levels.
    problems.clear();
    const std::vector<LevelObjectives> ootf = parseObjectivesIni(builtinObjectivesIni("ootf"), &problems);
    CHECK(problems.empty() && ootf.size() >= 10);
    CHECK(findLevelObjectives(ootf, "OotF 04 - Grimstone Mines") && findLevelObjectives(ootf, "OotF 12 - Rift World"));
    CHECK(builtinObjectivesIni("d2").empty());
}

QuestEntry record(int index, bool completed, const char* text, bool optional = false) {
    QuestEntry q;
    q.index = index;
    q.type = 2;
    q.completed = completed;
    q.optional = optional;
    q.text = text;
    q.textResident = true;
    q.captionId = 1;
    q.caption = text;
    q.enabled = true;
    return q;
}

void testObjectivesCurrent() {
    // Journal only (Drakan 2): the newest open entry naming the location leads, else the newest open main entry.
    Snapshot s;
    s.quests = {record(0, false, "Find Lady Myschala at the palace in Surdana."), record(1, true, "Escape."),
                record(2, false, "Retrieve the Cypher Rune."), record(3, false, "Locate Semira.", true),
                record(4, false, "Investigate the evil in the Brotherhood's catacombs.", true)};
    ObjectiveList l = gatherObjectives(s, "Catacombs");
    CHECK(l.currentItem() && l.currentItem()->id == 4 && l.openCount() == 4);
    l = gatherObjectives(s, "Shadowmire");
    CHECK(l.currentItem() && l.currentItem()->id == 2);
    // Order: main open, main done, optional open.
    CHECK(l.items.size() == 5 && l.items[0].id == 0 && l.items[1].id == 2 && l.items[2].id == 1 && l.items[2].done &&
          l.items[3].optional);
    s.quests[2].completed = true;
    s.quests[0].completed = true;
    l = gatherObjectives(s, "Shadowmire");
    CHECK(l.currentItem() && l.currentItem()->id == 4); // no main left: the newest optional one
    for (QuestEntry& q : s.quests)
        q.completed = true;
    l = gatherObjectives(s, "Shadowmire");
    CHECK(!l.currentItem() && l.items.size() == 5 && l.openCount() == 0);

    // Authored (Order of the Flame): the first open authored main objective, linked to the records by name.
    Snapshot o;
    o.quests = {record(0, true, "Find Grimstone Mine"), record(1, true, "Find Troll Gate")};
    o.authored = {{"Find Hider in the mines.", false, "Find Hider", ""},
                  {"Destroy the crystal power generator.", false, "destroy crystal power gen.", "find hider"},
                  {"Free the slaves.", true, "", ""}};
    l = gatherObjectives(o, "Grimstone Mines");
    CHECK(l.currentItem() && l.currentItem()->text == "Find Hider in the mines." && l.currentItem()->authored);
    CHECK(l.items.size() == 4); // two authored open (the gated one hidden), the old journal entries done
    o.quests.push_back(record(2, true, "Find Hider"));
    l = gatherObjectives(o, "Grimstone Mines");
    CHECK(l.currentItem() && l.currentItem()->text == "Destroy the crystal power generator.");
    CHECK(std::find(l.linkedQuests.begin(), l.linkedQuests.end(), 2) != l.linkedQuests.end());
    bool hiderStruck = false, hiderListedTwice = false;
    int hider = 0;
    for (const ObjectiveItem& it : l.items) {
        hiderStruck |= it.text == "Find Hider in the mines." && it.done && it.quest == 2;
        hider += it.quest == 2;
    }
    hiderListedTwice = hider > 1;
    CHECK(hiderStruck && !hiderListedTwice);
    o.quests.push_back(record(3, true, "Destroy Crystal Power Gen"));
    l = gatherObjectives(o, "Grimstone Mines");
    CHECK(l.currentItem() && l.currentItem()->text == "Free the slaves." && l.currentItem()->optional);
}

void testObjectivesScreens() {
    ScreenWorld w;
    Snapshot s = w.read();
    const Viewport vp{0, 0, 1920, 1080};
    // Map: the current objective card above the list, and the focus starts on its row.
    MapScreen scr;
    scr.open(s);
    FrameOutput o = scr.frame(s, {}, {}, vp);
    CHECK(hasText(o.draw, "CURRENT OBJECTIVE"));
    CHECK(scr.focus() == (TargetId{TargetKind::Quest, 0}));
    // Authored objectives without a record get their own rows (ids from kAuthoredObjectiveId).
    Snapshot a = s;
    a.authored = {{"Reach the old watchtower.", false, "", ""}};
    scr.open(a);
    o = scr.frame(a, {}, {}, vp);
    CHECK(hasText(o.draw, "Reach the old watchtower.") &&
          scr.focus() == (TargetId{TargetKind::Quest, kAuthoredObjectiveId}) && scr.selectedQuest() == -1);
    CHECK(!hint(scr.hints(), Prompt::Confirm)->enabled);
    // Everything done: the card says so.
    Snapshot done = s;
    for (QuestEntry& q : done.quests)
        if (q.listed())
            q.completed = true;
    scr.open(done);
    o = scr.frame(done, {}, {}, vp);
    CHECK(hasText(o.draw, "All known objectives are complete."));
    // Pause: the current objective leads, the others follow.
    PauseScreen p;
    p.open();
    PauseFrameOutput po = p.frame(a, PauseState{}, {}, vp);
    CHECK(hasText(po.draw, "CURRENT OBJECTIVE") && hasText(po.draw, "Reach the old watchtower.") &&
          hasText(po.draw, "OTHER OBJECTIVES"));
    po = p.frame(done, PauseState{}, {}, vp);
    CHECK(hasText(po.draw, "All known objectives are complete."));
}

void testOotfLocalObjectives() {
    const auto tables = parseObjectivesIni(builtinObjectivesIni("ootf"));
    const auto* alwarren = findLevelObjectives(tables, "OotF 07 - Alwarren");
    if (!alwarren) {
        CHECK(alwarren);
        return;
    }
    Snapshot s;
    s.authored = alwarren->objectives;
    s.regions = {{1, "OotF 03 - Wartok Canyons"}, {2, "OotF 04 - Grimstone Mines"}, {4, "OotF 06 - Islands"}};
    s.quests = {record(0, false, ""), record(1, true, ""), record(2, false, "Elemental Amulet"),
                record(3, false, "Bell Hammer of Alwarren"), record(4, false, "")};
    s.quests[0].region = 1;
    s.quests[1].region = 2;
    s.quests[2].region = s.quests[3].region = s.quests[4].region = 4;
    s.quests[4].type = 0;
    s.quests[4].captionId = 1;
    s.quests[4].caption = "Flame Fort";
    s.mapRegion = 4;

    // Slot 1 can reach Alwarren with only earlier regions in the saved quest table.
    applyOotfObjectiveRules(s, alwarren->level);
    const auto list = gatherObjectives(s, "Alwarren");
    CHECK(list.items.size() == 1 && list.openCount() == 1);
    CHECK(list.currentItem() && list.currentItem()->text == "Recover the Bell Hammer of Alwarren." &&
          list.currentItem()->quest == 3);

    const Viewport vp{0, 0, 1920, 1080};
    PauseScreen pause;
    pause.open();
    PauseState state;
    state.location = "Alwarren";
    const auto paused = pause.frame(s, state, {}, vp);
    CHECK(hasText(paused.draw, "CURRENT OBJECTIVE") && !hasText(paused.draw, "OTHER OBJECTIVES"));
    MapScreen map;
    map.open(s);
    const auto mapped = map.frame(s, {}, {}, vp);
    CHECK(hasText(mapped.draw, "MAIN OBJECTIVES") && !hasText(mapped.draw, "OotF 03 - Wartok Canyons") &&
          !hasText(mapped.draw, "OotF 04 - Grimstone Mines") && !hasText(mapped.draw, "Flame Fort"));

    // A record from the Islands can still complete Alwarren's authored objective.
    s.quests[3].completed = true;
    CHECK(gatherObjectives(s, "Alwarren").openCount() == 0);

    // Returning to the Islands shows its native records again.
    s.authored.clear();
    applyOotfObjectiveRules(s, "ootf 06 - islands");
    const auto islands = gatherObjectives(s, "Islands");
    CHECK(islands.items.size() == 2 && islands.openCount() == 1);
    CHECK(islands.currentItem() && islands.currentItem()->text == "Elemental Amulet");
}

void testIslandsNightObjectives() {
    const auto tables = parseObjectivesIni(builtinObjectivesIni("ootf"));
    const auto* night = findLevelObjectives(tables, "OotF 09 - Islands Night");
    if (!night) {
        CHECK(night);
        return;
    }

    Snapshot s;
    s.authored = night->objectives;
    s.regions = {{0, night->level}};
    s.quests = {record(0, false, "Rescue Arokh"), record(1, false, "Find Way to the Succubus Lair"),
                record(2, false, "Succ Lair")};
    s.quests[2].type = 1;
    s.quests[2].captionId = 0;
    s.quests[2].caption.clear();
    applyOotfObjectiveRules(s, night->level);
    const auto arrived = gatherObjectives(s, night->level);
    CHECK(arrived.items.size() == 2 && arrived.openCount() == 2);
    CHECK(arrived.currentItem() && arrived.currentItem()->text == "Find the way to the Succubus Lair." &&
          arrived.currentItem()->quest == 1);

    const Viewport vp{0, 0, 1920, 1080};
    MapScreen map;
    map.open(s);
    const auto mapped = map.frame(s, {}, {}, vp);
    CHECK(hasText(mapped.draw, "PLACES") && hasText(mapped.draw, "Succubus Lair") &&
          !hasText(mapped.draw, "Succ Lair"));
    PauseScreen pause;
    pause.open();
    const auto paused = pause.frame(s, PauseState{}, {}, vp);
    CHECK(hasText(paused.draw, "Rescue Arokh.") && !hasText(paused.draw, "Succ Lair"));
}

void testOotfLairAndRescueMilestones() {
    const auto tables = parseObjectivesIni(builtinObjectivesIni("ootf"));
    const auto* night = findLevelObjectives(tables, "OotF 09 - Islands Night");
    const auto* lair = findLevelObjectives(tables, "OotF 10 - Succubus Lair");
    const auto* volcanic = findLevelObjectives(tables, "OotF 11 - Volcanic");
    if (!night || !lair || !volcanic) {
        CHECK(night && lair && volcanic);
        return;
    }
    const auto objectiveDone = [](const Snapshot& s, std::string_view text, bool done) {
        const auto list = gatherObjectives(s, "");
        return std::any_of(list.items.begin(), list.items.end(),
                           [&](const ObjectiveItem& item) { return item.text == text && item.done == done; });
    };
    constexpr std::string_view findLair = "Find the way to the Succubus Lair.";
    constexpr std::string_view rescue = "Rescue Arokh.";
    constexpr std::string_view cageKey = "Get the Rune Cage Key.";
    constexpr std::string_view findBlade = "Find the Rune Blade.";
    constexpr std::string_view enterRift = "Enter the Rift.";
    Snapshot s;
    s.regions = {{7, night->level}, {8, lair->level}, {9, volcanic->level}};
    s.quests = {record(0, true, "Find Way to the Succubus Lair"), record(1, true, "Get Arokh"),
                record(2, false, "Rescue Arokh")};
    s.quests[0].region = 7;
    s.quests[1].region = 8;
    s.quests[1].enabled = false;
    s.quests[2].region = 7;
    s.authored = night->objectives;
    applyOotfObjectiveRules(s, night->level);
    CHECK(objectiveDone(s, findLair, false) && objectiveDone(s, rescue, false));

    s.authored = lair->objectives;
    applyOotfObjectiveRules(s, lair->level);
    CHECK(objectiveDone(s, findLair, true) && gatherObjectives(s, "").items.size() == 1);
    s.quests[1].enabled = true;
    applyOotfObjectiveRules(s, lair->level);
    CHECK(objectiveDone(s, rescue, false));
    s.authored = night->objectives;
    applyOotfObjectiveRules(s, night->level);
    CHECK(objectiveDone(s, findLair, true) && objectiveDone(s, rescue, false));

    gameui::test::FakeGame g;
    s.authored = volcanic->objectives;
    g.addString(0x21000, "Get Arokh");
    g.addString(0x21001, "Get Rune Cage Key");
    g.addString(0x21002, "Find Rune Blade");
    g.addString(0x21003, "Enter the Rift");
    g.setQuests({{2, false, 0x21000}, {2, false, 0x21001}});
    const uint32_t dragon = g.alloc(0x100);
    const uint32_t registry = g.alloc(8);
    g.w16(dragon + addr::actor::kResIndex, static_cast<uint16_t>(g.resource(addr::cls::kDragon, g.props())));
    g.w16(g.player + addr::actor::kRiderDragonRef, 1);
    g.w32(registry, dragon);
    g.w32(gameui::test::FakeGame::kCtx + addr::ctx::kActorRegistry, registry);
    gameui::test::FakeGame::ItemSpec spec;
    spec.cls = addr::cls::kKey;
    const uint32_t key = g.addItem(0, spec);
    g.setProp(g.rd(key + addr::actor::kProps), addr::props::kKeyLockCode, 7);
    ReaderState reader;
    CHECK(readSnapshot(g.mem(), reader, s) == ReadStatus::Ok);
    applyOotfObjectiveRules(s, volcanic->level);
    CHECK(objectiveDone(s, rescue, false) && objectiveDone(s, cageKey, false));
    CHECK(!objectiveDone(s, findBlade, false));
    g.w32(dragon + addr::actor::kFlags, addr::actor::kRunning);
    CHECK(readSnapshot(g.mem(), reader, s) == ReadStatus::Ok);
    applyOotfObjectiveRules(s, volcanic->level);
    CHECK(objectiveDone(s, rescue, true) && objectiveDone(s, cageKey, true));
    const auto afterRelease = gatherObjectives(s, "");
    CHECK(afterRelease.currentItem() && afterRelease.currentItem()->text == findBlade);

    g.setQuests({{2, false, 0x21000}, {2, false, 0x21001}, {2, false, 0x21002}, {2, false, 0x21003}});
    CHECK(readSnapshot(g.mem(), reader, s) == ReadStatus::Ok);
    applyOotfObjectiveRules(s, volcanic->level);
    CHECK(objectiveDone(s, findBlade, true));
    const auto afterBlade = gatherObjectives(s, "");
    CHECK(afterBlade.currentItem() && afterBlade.currentItem()->text == enterRift);

    g.w32(gameui::test::FakeGame::kCtx + addr::ctx::kPlayerActor, dragon);
    g.w32(addr::kTopScreenPtr, 0);
    CHECK(readSnapshot(g.mem(), reader, s) == ReadStatus::Dragon);
    applyOotfObjectiveRules(s, volcanic->level);
    CHECK(objectiveDone(s, rescue, true));
}

void testOotfCheckpointReveal() {
    const auto tables = parseObjectivesIni(builtinObjectivesIni("ootf"));
    const auto* lair = findLevelObjectives(tables, "OotF 10 - Succubus Lair");
    const auto* volcanic = findLevelObjectives(tables, "OotF 11 - Volcanic");
    if (!lair || !volcanic) {
        CHECK(lair && volcanic);
        return;
    }
    Snapshot s;
    s.regions = {{0, lair->level}, {1, volcanic->level}};
    s.authored = lair->objectives;
    s.quests = {record(0, false, "Get Arokh"), record(1, false, "Magic Mirror"), record(2, false, "Throne Room")};
    s.quests[1].enabled = s.quests[2].enabled = false;
    applyOotfObjectiveRules(s, lair->level);
    const Viewport vp{0, 0, 1920, 1080};
    MapScreen map;
    map.open(s);
    const auto entry = map.frame(s, {}, {}, vp);
    CHECK(hasText(entry.draw, "Rescue Arokh.") && !hasText(entry.draw, "Find the Magic Mirror.") &&
          !hasText(entry.draw, "Reach the Throne Room."));
    s.quests[1].enabled = true;
    applyOotfObjectiveRules(s, lair->level);
    const auto disclosed = map.frame(s, {}, {}, vp);
    CHECK(hasText(disclosed.draw, "Find the Magic Mirror.") && !hasText(disclosed.draw, "Reach the Throne Room."));

    s.authored = volcanic->objectives;
    s.quests.push_back(record(3, false, "Get Rune Cage Key"));
    s.quests.back().region = 1;
    s.quests.back().enabled = false;
    applyOotfObjectiveRules(s, volcanic->level);
    PauseScreen pause;
    pause.open();
    const auto before = pause.frame(s, PauseState{}, {}, vp);
    CHECK(hasText(before.draw, "Rescue Arokh.") && !hasText(before.draw, "Get the Rune Cage Key.") &&
          !hasText(before.draw, "Find the Rune Blade."));
    s.quests.back().enabled = true;
    applyOotfObjectiveRules(s, volcanic->level);
    const auto after = pause.frame(s, PauseState{}, {}, vp);
    CHECK(hasText(after.draw, "Get the Rune Cage Key.") && !hasText(after.draw, "Find the Rune Blade."));

    // An enabled raw journal row cannot reveal an authored objective ahead of its own checkpoint.
    s.authored = parseObjectivesIni("[A]\nobjective = Find the Rune Blade. | done = Blade | after_seen = Briefing\n")
                     .front()
                     .objectives;
    s.quests = {record(4, false, "Blade")};
    s.objectiveRegion.reset();
    CHECK(gatherObjectives(s, "").items.empty());
}

void testIslandsAcquisitionObjectives() {
    const auto tables = parseObjectivesIni(builtinObjectivesIni("ootf"));
    const auto* islands = findLevelObjectives(tables, "OotF 06 - Islands");
    if (!islands) {
        CHECK(islands);
        return;
    }

    ScreenWorld w;
    Snapshot s;
    s.authored = islands->objectives;
    w.g.setRegion(0, islands->level);
    w.g.addString(0x21000, "Find Rimril");
    w.g.addString(0x21001, "Elemental Amulet");
    w.g.addString(0x21002, "Bell Hammer of Alwarren");
    w.g.addString(0x21003, "Recover Rift Crystal");
    w.g.addString(0x21004, "Find Hider");
    w.g.setQuests(
        {{2, false, 0x21000}, {2, false, 0x21001}, {2, false, 0x21002}, {2, false, 0x21003}, {2, false, 0x21004}});
    ReaderState state;
    CHECK(readSnapshot(w.g.mem(), state, s) == ReadStatus::Ok);
    applyOotfObjectiveRules(s, islands->level);
    CHECK(s.quests.back().done());
    CHECK(gatherObjectives(s, "Islands").openCount() == 3); // the three revealed acquisitions

    gameui::test::FakeGame::ItemSpec spec;
    spec.cls = addr::cls::kKey;
    const uint32_t amulet = w.g.addItem(4, spec);
    w.g.setProp(w.g.rd(amulet + addr::actor::kProps), addr::props::kKeyLockCode, 150);
    CHECK(readSnapshot(w.g.mem(), state, s) == ReadStatus::Ok);
    applyOotfObjectiveRules(s, islands->level);
    const auto checkAmulet = [](const Snapshot& snapshot) {
        const ObjectiveList list = gatherObjectives(snapshot, "Islands");
        CHECK(list.openCount() == 2);
        CHECK(std::any_of(list.items.begin(), list.items.end(), [](const ObjectiveItem& item) {
            return item.text == "Find the Elemental Amulet." && item.done;
        }));
    };
    checkAmulet(s);

    // The pause menu has no inventory screen pointer on Arokh. Read the local rider's keys from the mount link.
    const uint32_t dragon = w.g.alloc(0x100);
    const uint32_t holder = w.g.alloc(0x20);
    const uint32_t data = w.g.alloc(0x500);
    const uint32_t registry = w.g.alloc(8);
    w.g.w16(dragon + addr::actor::kResIndex, static_cast<uint16_t>(w.g.resource(addr::cls::kDragon, w.g.props())));
    w.g.w32(dragon + addr::actor::kInstance, holder);
    w.g.w32(holder + addr::actor::kInstanceData, data);
    w.g.w16(data + 0x4d8, 1);
    w.g.w32(registry, w.g.rd(gameui::test::FakeGame::kCtx + addr::ctx::kPlayerActor));
    w.g.w32(gameui::test::FakeGame::kCtx + addr::ctx::kActorRegistry, registry);
    w.g.w32(gameui::test::FakeGame::kCtx + addr::ctx::kPlayerActor, dragon);
    w.g.w32(addr::kTopScreenPtr, 0);
    CHECK(readSnapshot(w.g.mem(), state, s) == ReadStatus::Dragon);
    applyOotfObjectiveRules(s, islands->level);
    checkAmulet(s);
    w.g.clearCell(4);
    CHECK(readSnapshot(w.g.mem(), state, s) == ReadStatus::Dragon);
    applyOotfObjectiveRules(s, islands->level);
    CHECK(gatherObjectives(s, "Islands").openCount() == 3);
}

void testPauseQueue() {
    PauseActionQueue q;
    const uint32_t a = q.push({0, PauseActionKind::OpenSave});
    const uint32_t b = q.push({0, PauseActionKind::Resume});
    CHECK(b == a + 1 && q.size() == 2);
    auto x = q.pop();
    CHECK(x && x->kind == PauseActionKind::OpenSave && x->id == a);
    q.clear();
    CHECK(!q.pop() && q.size() == 0);
    CHECK(std::string(pauseActionName(PauseActionKind::OpenPcSettings)) == "OpenPcSettings");
}

} // namespace

int main() {
    testReaderQuests();
    testStripLayout();
    testStripNavigationAndActions();
    testStripElixirStack();
    testStripMouse();
    testStripGuards();
    testMapRowsAndFallbacks();
    testMapLinking();
    testMapSteersNativeSelection();
    testMapAspectAndScroll();
    testJournalScroll();
    testPauseRoot();
    testPauseMouseAndAspect();
    testPauseHostOptionsAndMissing();
    testPauseQueue();
    testObjectivesIni();
    testObjectivesCurrent();
    testObjectivesScreens();
    testOotfLocalObjectives();
    testIslandsNightObjectives();
    testOotfLairAndRescueMilestones();
    testOotfCheckpointReveal();
    testIslandsAcquisitionObjectives();
    std::printf("%d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
