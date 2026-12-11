// Unit tests for drakan::gameui: reader over a synthetic guest, model exchange, actions, layout and navigation.
// No game data, no window.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>

#include "FakeGame.h"
#include "gameui/Actions.h"
#include "gameui/Layout.h"
#include "gameui/Model.h"
#include "gameui/Reader.h"
#include "gameui/Screen.h"

using namespace gameui;
using gameui::test::FakeGame;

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

// The fixture of the data-model note: dagger (equipped) in 0, bow 1x2 in 1, club 1x2 in 2, elixir in 3, a scroll in
// 16, Fireball known, two quests, Surdana.
struct World {
    FakeGame g;
    uint32_t dagger = 0, bow = 0, club = 0, elixir = 0, scroll = 0;
    World() {
        g.setStats(84, 100, 70, 100, 376, 250, 1, 2);
        g.setSkills({{"Melee", 1}, {"Archery", 2}, {"Magic", 1}});
        g.addString(0x300ce, "Rynn's Dagger");
        g.addString(0x3000b, "Short Wood Bow");
        g.addString(0x300a0, "Health Elixir");
        g.addString(0x20016, "Find Lady Myschala at the palace in Surdana.");
        g.addString(0x2006d, "The Palace");
        g.addString(0x30032, "Wood Club", false); // in the cache but not loaded
        using S = FakeGame::ItemSpec;
        S d;
        d.nameId = 0x300ce;
        d.equipped = true;
        d.drop = false;
        d.damage = 4;
        dagger = g.addItem(0, d);
        S b;
        b.cls = addr::cls::kBow;
        b.nameId = 0x3000b;
        b.qty = 181;
        b.qtyMax = 200;
        b.h = 2;
        b.price = 325;
        bow = g.addItem(1, b);
        g.setProp(g.rd(bow + addr::actor::kProps), addr::props::kBowAmmoObject, 123);
        S c;
        c.nameId = 0x30032;
        c.qty = 144;
        c.qtyMax = 150;
        c.h = 2;
        c.damage = 8;
        c.price = 205;
        club = g.addItem(2, c);
        S e;
        e.cls = addr::cls::kHealthElixir;
        e.type = addr::actor::kTypeUsable;
        e.nameId = 0x300a0;
        e.qty = 100;
        e.qtyMax = 100;
        e.hot = true;
        elixir = g.addItem(3, e);
        S sc;
        sc.cls = addr::cls::kSpellScroll;
        sc.type = addr::actor::kTypeUsable;
        sc.nameId = 0x300ff; // not in the cache at all
        scroll = g.addItem(16, sc);
        g.setDetails(
            0, {"Rynn's Dagger", "Skill Needed: 1", " ", "Damage: 4", "Speed: Fast", "", " ", " ", "Indestructible"});
        g.setSpells({"Fireball", "Ice Blast", ""}, {1, 0, 0}, 0);
        g.setQuests({{1, false, 0x20016, 0, 0, 0, 0, true}, {0, false, 0, 0x2006d, 110, 100, 0, true}});
        g.setRegion(0, "Surdana");
        g.setRegion(13, "iStringTableSize"); // past the table: must not be read
    }
    Snapshot read(ReaderState& st) {
        Snapshot s;
        const FlatGuestMemory m = g.mem();
        readSnapshot(m, st, s);
        return s;
    }
};

void testCodec() {
    for (uint32_t v : {0u, 1u, 376u, 0xffffffffu, 0x12345678u})
        CHECK(decodeValue(encodeValue(v, FakeGame::kKey), FakeGame::kKey) == v);
    CHECK(decodeValue(0x739acd45u, 0x739acd45u) == 0);
    CHECK(latin1ToUtf8("\xe9t\xe9", 3) == "\xc3\xa9t\xc3\xa9");
}

void testPauseReaderUsesTheDiscAddresses() {
    World world;
    constexpr uint32_t delta = 0x4000;
    const SummaryAddresses relocated{addr::kContextPtr + delta, addr::kTopScreenPtr + delta, addr::kStatsBlock + delta,
                                     addr::kDecodeKey + delta, addr::kQuestTable + delta};
    for (const uint32_t address :
         {addr::kContextPtr, addr::kTopScreenPtr, addr::kDecodeKey, addr::kQuestTable, addr::kQuestCount}) {
        world.g.w32(address + delta, world.g.rd(address));
        world.g.w32(address, 0);
    }
    for (uint32_t offset = addr::stats::kHp; offset <= addr::stats::kLevel; offset += 4)
        world.g.w32(relocated.stats + offset, world.g.rd(addr::kStatsBlock + offset));

    ReaderState state;
    Snapshot snapshot;
    CHECK(readPauseSnapshot(world.g.mem(), state, snapshot, relocated) == ReadStatus::Ok);
    CHECK(snapshot.stats.hp == 84 && snapshot.stats.gold == 376 && snapshot.stats.level == 1);
    CHECK(snapshot.quests.size() == 2 && snapshot.quests.front().text.find("Lady Myschala") != std::string::npos);
    CHECK(snapshot.items.empty());
    world.g.w32(relocated.context, 0);
    CHECK(readPauseSnapshot(world.g.mem(), state, snapshot, relocated) == ReadStatus::NoContext);
    CHECK(snapshot.stats.hp == 0 && snapshot.quests.empty());
}

void testExternalBowAndQuiver() {
    World w;
    w.g.setProp(w.g.rd(w.bow + addr::actor::kProps), addr::props::kBowAmmoObject, 0);
    FakeGame::ItemSpec quiver;
    quiver.cls = addr::cls::kAmmoA;
    quiver.type = addr::actor::kTypeUsable;
    quiver.qty = quiver.qtyMax = 100;
    quiver.stack = 20;
    const uint32_t arrows = w.g.addItem(7, quiver);
    quiver.stack = 10;
    const uint32_t magic = w.g.addItem(8, quiver);
    ReaderState st;
    const auto s = w.read(st);
    const auto* bow = s.itemAtCell(1);
    CHECK(bow && bow->quantityKind() == QuantityKind::Durability);
    CHECK(bow && bow->isQuantityStat("Arrows", "15/75") && !bow->isQuantityStat("Arrows", "0"));
    CHECK(s.itemAtCell(7) && s.itemAtCell(7)->quantityKind() == QuantityKind::None);
    w.g.setProp(w.g.rd(w.bow + addr::actor::kProps), addr::props::kBowAmmoObject, 0xffffffffu);
    const auto resolved = w.read(st);
    CHECK(resolved.itemAtCell(1) && resolved.itemAtCell(1)->quantityKind() == QuantityKind::Durability);

    const uint32_t data = w.g.alloc(addr::actor::kBowInternalAmmo + 4);
    w.g.w32(w.g.rd(w.bow + addr::actor::kInstance) + addr::actor::kInstanceData, data);
    w.g.w32(w.g.slotRec(1) + addr::slot::kEquipped, 1);
    w.g.w32(w.g.player + dualwield::kPlayerLeftHolder, dualwield::kBowMode);
    w.g.w32(data + addr::actor::kBowPreferredQuiver, w.g.mem().read16(arrows + addr::actor::kResIndex));
    const auto before = w.read(st);
    const auto action = makeExpectation({1, ActionKind::UseOrEquip, 8, magic}, before);
    CHECK(before.selectedQuiver == arrows && evaluate(action, before) == Outcome::Pending);

    w.g.w32(data + addr::actor::kBowPreferredQuiver, w.g.mem().read16(magic + addr::actor::kResIndex));
    const auto after = w.read(st);
    CHECK(after.selectedQuiver == magic && evaluate(action, after) == Outcome::Confirmed);
    CHECK(after.itemAtCell(7)->amount == 20 && after.itemAtCell(8)->amount == 10);
    w.g.clearCell(8);
    CHECK(w.read(st).selectedQuiver == 0);
}

void testWeaponEffects() {
    World w;
    const uint32_t frost = w.g.resource(0x10020, w.g.props());
    const uint32_t generator = w.g.resource(0x1003f, w.g.props());
    w.g.w32(FakeGame::kResTable + generator * addr::res::kRecordSize + addr::res::kRecId, 0x33cd0);
    const uint32_t weapon = w.g.rd(w.club + addr::actor::kProps);
    w.g.setProp(weapon, addr::props::kMeleeSecondary, generator);
    w.g.setProp(weapon, addr::props::kMeleeHitEffect, frost);
    ReaderState st;
    const auto s = w.read(st);
    CHECK(weaponEffectDescriptions(s.itemAtCell(0)->effects)[0].empty());
    auto lines = weaponEffectDescriptions(s.itemAtCell(2)->effects);
    CHECK(lines[0] == "Special freezes enemies" && lines[1] == "Hits freeze enemies");
    CHECK(readSelectedWeaponEffects(w.g.mem(), w.g.ctl).special == WeaponEffect::None);

    w.g.setDetails(10, {"Ice Blade", "Damage: 15"});
    CHECK(readSelectedWeaponEffects(w.g.mem(), w.g.ctl).special == WeaponEffect::Freeze);
    w.g.setDetails(10, {"Ice Blast"}, 1);
    CHECK(readSelectedWeaponEffects(w.g.mem(), w.g.ctl).special == WeaponEffect::None);
}

// The texts drawn inside `r` (a cell).
std::vector<std::string> textsIn(const DrawList& d, const Rect& r) {
    std::vector<std::string> out;
    for (const DrawCmd& c : d.commands())
        if (c.kind == DrawKind::Text && c.rect.cx() >= r.x && c.rect.cx() <= r.right() && c.rect.cy() >= r.y &&
            c.rect.cy() <= r.bottom())
            out.push_back(c.text);
    return out;
}
// The value drawn on the row of label `label` (the right-aligned text sharing its rect), or "" when none.
std::string rowValue(const DrawList& d, const std::string& label) {
    const auto& cmds = d.commands();
    for (const DrawCmd& c : cmds)
        if (c.kind == DrawKind::Text && c.text == label)
            for (const DrawCmd& v : cmds)
                if (v.kind == DrawKind::Text && &v != &c && v.rect.y == c.rect.y && v.rect.x == c.rect.x)
                    return v.text;
    return {};
}
bool hasText(const DrawList& d, const std::string& t);
UiInput keys(std::initializer_list<UiKey> k);
Snapshot step(World& w, ReaderState& st);

// Issue #23: two Health Elixirs share one cell (the game stacks usables, the count at instance +0x2c). The modern
// screen showed one elixir with no amount and its +0x14 "100" (charges) where the amount belongs; using one left
// that unchanged. Now: amount 2 on the cell and the card, 1 after a use, the charges only on the card's bar.
void testElixirStack() {
    World w;
    w.g.setStack(w.elixir, 2);
    ReaderState st;
    Snapshot s = w.read(st);
    CHECK(s.items.size() == 5); // one entry for the stack, not one per elixir
    const ItemEntry* e = s.itemAtCell(3);
    CHECK(e && e->handle == w.elixir && e->stackable && e->amount == 2 && e->stacked());
    CHECK(e && e->cellBadge() == "2" && e->quantity == 100 && e->quantityKind() == QuantityKind::Charges);
    // Not usables: no amount, whatever the word holds (it is something else there).
    w.g.setStack(w.dagger, 7);
    s = w.read(st);
    const ItemEntry* d = s.itemAtCell(0);
    CHECK(d && !d->stackable && d->amount == 1 && d->cellBadge().empty());
    // The bow keeps its arrow count on the cell.
    CHECK(s.itemAtCell(1) && s.itemAtCell(1)->cellBadge() == "181");

    // The Tab screen: "2" on the elixir's cell, no "100"; the card lists Amount 2 above the charges bar.
    InventoryScreen scr;
    const Viewport vp{0, 0, 2560, 1440};
    scr.open(s);
    FrameOutput o = scr.frame(s, {}, vp);
    Rect cell{};
    for (const HitTarget& t : scr.targets())
        if (t.id.kind == TargetKind::GridCell && t.id.index == 3)
            cell = t.rect;
    CHECK(cell.w > 0);
    auto onCell = textsIn(o.draw, cell); // the amount, and the quick-slot pill "1"
    CHECK(std::count(onCell.begin(), onCell.end(), "2") == 1 && std::count(onCell.begin(), onCell.end(), "1") == 1 &&
          std::count(onCell.begin(), onCell.end(), "100") == 0);
    o = scr.frame(s, keys({UiKey::Right, UiKey::Right, UiKey::Right}), vp);
    CHECK(scr.focus() == TargetId({TargetKind::GridCell, 3}));
    o = scr.frame(s, {}, vp);
    CHECK(rowValue(o.draw, kAmountLabel) == "2" && hasText(o.draw, "Charges"));

    // Use one (confirmed by the amount alone: the charges pair and the equipped flag stay).
    ActionTracker t;
    Snapshot before = step(w, st);
    t.begin({1, ActionKind::UseOrEquip, 3, w.elixir}, before);
    w.g.setStack(w.elixir, 1);
    s = step(w, st);
    auto r = t.update(s);
    CHECK(r && r->outcome == Outcome::Confirmed);
    e = s.itemAtCell(3);
    CHECK(e && e->amount == 1 && !e->stacked() && e->cellBadge().empty());
    o = scr.frame(s, {}, vp);
    onCell = textsIn(o.draw, cell);
    // One item: no amount; the only "1" is the quick-slot pill.
    CHECK(std::count(onCell.begin(), onCell.end(), "1") == 1 && std::count(onCell.begin(), onCell.end(), "100") == 0);
    CHECK(rowValue(o.draw, kAmountLabel) == "1");

    // The last one: the cell empties.
    w.g.clearCell(3);
    s = w.read(st);
    CHECK(!s.itemAtCell(3) && s.items.size() == 4);
    // A word outside 1..9999 (not a stack yet, garbage) reads as one item.
    World g2;
    g2.g.setStack(g2.elixir, 0);
    Snapshot s2 = g2.read(st);
    CHECK(s2.itemAtCell(3) && s2.itemAtCell(3)->amount == 1);
    g2.g.setStack(g2.elixir, -5);
    s2 = g2.read(st);
    CHECK(s2.itemAtCell(3) && s2.itemAtCell(3)->amount == 1);
}

void testReader() {
    World w;
    ReaderState st;
    Snapshot s = w.read(st);
    CHECK(s.native.valid);
    CHECK(s.native.inventoryOpen && s.native.topScreenId == 0x15 && s.native.section == 0);
    CHECK(s.stats.hp == 84 && s.stats.hpMax == 100 && s.stats.mana == 70 && s.stats.gold == 376);
    CHECK(s.stats.xp == 250 && s.stats.level == 1);
    CHECK(s.skills.unspentPoints == 2 && s.skills.entries.size() == 3);
    CHECK(s.skills.entries[1].name == "Archery" && s.skills.entries[1].level == 2 && s.skills.entries[1].max == 8);

    CHECK(s.items.size() == 5);
    const ItemEntry* d = s.itemByHandle(w.dagger);
    CHECK(d && d->name == "Rynn's Dagger" && d->nameResident && d->equipped && !d->dropAllowed);
    CHECK(d && d->category == ItemCategory::Melee && d->quantity == -1 && d->quantityMax == -1 && d->meleeDamage == 4);
    CHECK(d && d->detailsCurrent && d->details.size() == 5 && d->details[3] == "Speed: Fast");
    CHECK(s.details.size() == 5 && s.details.back() == "Indestructible");
    const ItemEntry* b = s.itemAtCell(9); // continuation cell of the bow
    CHECK(b && b->handle == w.bow && b->originCell == 1 && b->width == 1 && b->height == 2);
    CHECK(b && b->category == ItemCategory::Bow && b->quantity == 181 && b->quantityMax == 200 && b->price == 325);
    CHECK(b && b->quantityKind() == QuantityKind::Ammo);
    CHECK(b && !b->detailsCurrent && b->details.empty());
    const ItemEntry* c = s.itemAtCell(10);
    CHECK(c && c->handle == w.club && !c->nameResident && c->name.empty()); // cached but not loaded
    const ItemEntry* e = s.itemAtCell(3);
    CHECK(e && e->category == ItemCategory::Consumable && e->hotSlot &&
          quantityKindFor(e->category) == QuantityKind::Charges);
    const ItemEntry* sc = s.itemAtCell(16);
    CHECK(sc && sc->category == ItemCategory::SpellScroll && sc->name.empty());
    CHECK(s.cellItem[4] == -1 && s.cellItem[17] == -1 && !s.itemAtCell(23));

    CHECK(s.spells.entries.size() == 3 && s.spells.selected == 0);
    CHECK(s.spells.entries[0].name == "Fireball" && s.spells.entries[0].knownLevel == 1);
    CHECK(s.spells.entries[1].name == "Ice Blast" && s.spells.entries[1].knownLevel == 0);
    CHECK(!s.spells.entries[2].nameResident && s.spells.entries[2].nameId == 0x60002);

    CHECK(s.quests.size() == 2);
    CHECK(s.quests[0].listed() && s.quests[0].text == "Find Lady Myschala at the palace in Surdana.");
    CHECK(!s.quests[1].listed() && s.quests[1].marker() && s.quests[1].caption == "The Palace");
    CHECK(s.quests[1].mapX == 110 && s.quests[1].mapY == 100);
    CHECK(s.regions.size() == 1 && s.regions[0].name == "Surdana");
    CHECK(!s.shop.active && !s.shop.hasStock);

    // Selecting the club: its details are cached and give it a name; the dagger keeps its cached lines.
    w.g.setDetails(2, {"Wood Club", "Skill Needed: 1", "Damage: 8", "Speed: Medium", "Durability: 144/150"});
    s = w.read(st);
    c = s.itemAtCell(2);
    CHECK(c && c->detailsCurrent && c->name == "Wood Club" && !c->nameResident);
    d = s.itemByHandle(w.dagger);
    CHECK(d && !d->detailsCurrent && d->details.size() == 5);
    CHECK(s.sequence == 2);

    // Busy controller: details are not trusted.
    w.g.w32(w.g.ctl + addr::ctl::kBusy, 1);
    w.g.setDetails(1, {"Garbage"});
    s = w.read(st);
    CHECK(s.native.controllerBusy && s.details.empty());
    CHECK(s.itemByHandle(w.bow) && s.itemByHandle(w.bow)->details.empty());
    w.g.w32(w.g.ctl + addr::ctl::kBusy, 0);

    // Stale buffers (name mismatch) are not cached for the selected item.
    w.g.setDetails(1, {"Rynn's Dagger", "Damage: 4"});
    s = w.read(st);
    CHECK(s.itemByHandle(w.bow) && !s.itemByHandle(w.bow)->detailsCurrent);

    // Spells pane: the details belong to the selected spell.
    w.g.setDetails(0, {"Fireball", "Spell Level: 1", "Mana Cost: 15%"}, 1);
    s = w.read(st);
    CHECK(s.spells.entries[0].details.size() == 3 && s.spells.entries[0].details[2] == "Mana Cost: 15%");
    CHECK(s.itemByHandle(w.dagger)->details.size() == 5);

    // Dropping the dagger forgets its cache entry.
    w.g.clearCell(0);
    s = w.read(st);
    CHECK(!s.itemByHandle(w.dagger) && st.itemDetails.count(w.dagger) == 0);
}

void testShopAndGuards() {
    World w;
    using S = FakeGame::ItemSpec;
    S stock;
    stock.cls = addr::cls::kSpellScroll;
    stock.type = addr::actor::kTypeUsable;
    stock.nameId = 0x3000b;
    const uint32_t h = w.g.addItem(addr::ctl::kSelShopStock, stock);
    w.g.w32(w.g.slotRec(addr::ctl::kSelShopStock), 0x3f800000); // garbage flags as in the dump
    ReaderState st;
    Snapshot s = w.read(st);
    CHECK(!s.shop.active && !s.shop.hasStock); // record 0x1b ignored without a shop
    w.g.w32(w.g.ctl + addr::ctl::kShopMode, 1);
    w.g.w32(w.g.ctl + addr::ctl::kShopSelection, 3);
    s = w.read(st);
    CHECK(s.shop.active && s.shop.hasStock && s.shop.stock.handle == h && s.shop.selection == 3);
    CHECK(s.shop.stock.category == ItemCategory::SpellScroll && !s.shop.stock.equipped);
    CHECK(s.items.size() == 5);

    // Dragon: the inventory opened on Arokh holds Rynn's player data (screen 0x15), also under a native box.
    const uint32_t dragon = w.g.alloc(0x100);
    w.g.w16(dragon + addr::actor::kResIndex, static_cast<uint16_t>(w.g.resource(addr::cls::kDragon, w.g.props())));
    w.g.w32(FakeGame::kCtx + addr::ctx::kPlayerActor, dragon);
    Snapshot s2;
    const FlatGuestMemory m = w.g.mem();
    CHECK(readSnapshot(m, st, s2) == ReadStatus::Ok);
    CHECK(s2.native.valid && s2.native.onDragon && s2.items.size() == 5);
    const uint32_t helpBox = w.g.alloc(0x200);
    w.g.w32(helpBox + addr::screen::kId, 0x1);
    w.g.w32(addr::kTopScreenPtr, helpBox);
    CHECK(readSnapshot(w.g.mem(), st, s2) == ReadStatus::Ok && s2.native.valid && s2.items.size() == 5);
    // Closed: stats only (the kept player data is dropped with the inventory).
    w.g.w32(addr::kStatsBlock + addr::stats::kInventoryOpen, 0);
    CHECK(readSnapshot(w.g.mem(), st, s2) == ReadStatus::Dragon);
    CHECK(!s2.native.valid && s2.native.onDragon && s2.stats.gold == 376 && s2.items.empty());
    w.g.w32(addr::kStatsBlock + addr::stats::kInventoryOpen, 1);
    CHECK(readSnapshot(w.g.mem(), st, s2) == ReadStatus::Dragon && st.mountedPlayer == 0);
    w.g.w32(addr::kTopScreenPtr, w.g.screen);

    // No context.
    w.g.w32(addr::kContextPtr, 0);
    CHECK(readSnapshot(m, st, s2) == ReadStatus::NoContext && !s2.native.valid);

    // Player from ctx+0x4b0 when 0x15 is not the top screen.
    World w2;
    w2.g.w32(w2.g.screen + addr::screen::kId, 0x16);
    ReaderState st2;
    Snapshot s3 = w2.read(st2);
    CHECK(s3.native.valid && s3.items.size() == 5 && s3.native.section == -1);
}

void testExchange() {
    ModelExchange x;
    CHECK(!x.acquire());
    x.back().stats.gold = 1;
    Snapshot* first = &x.back();
    x.publish();
    auto a = x.acquire();
    CHECK(a && a->stats.gold == 1 && x.published() == 1);
    x.back().stats.gold = 2;
    x.publish(); // `a` still holds buffer 1: the writer must not get it back
    CHECK(&x.back() != first);
    x.back().stats.gold = 3;
    CHECK(a->stats.gold == 1);
    a.reset();
    x.publish();
    CHECK(x.acquire()->stats.gold == 3);

    // Concurrent writer / reader: every acquired snapshot is internally consistent.
    ModelExchange y;
    bool ok = true;
    std::thread writer([&] {
        for (int i = 1; i <= 2000; ++i) {
            Snapshot& b = y.back();
            b.stats.gold = i;
            b.stats.xp = i * 2;
            y.publish();
        }
    });
    for (int i = 0; i < 2000; ++i)
        if (auto s = y.acquire())
            ok = ok && s->stats.xp == s->stats.gold * 2;
    writer.join();
    CHECK(ok && y.acquire()->stats.gold == 2000);
}

Snapshot step(World& w, ReaderState& st) {
    return w.read(st);
}

void testActions() {
    ActionQueue q;
    q.push({0, ActionKind::SelectItem, 1, 0});
    const uint32_t id = q.push({0, ActionKind::SelectItem, 2, 0});
    q.push({0, ActionKind::UseOrEquip, 2, 0});
    q.push({0, ActionKind::SelectItem, 3, 0});
    CHECK(q.size() == 3);
    auto a = q.pop();
    CHECK(a && a->kind == ActionKind::SelectItem && a->target == 2 && a->id == id);
    {
        // Map selection: the newest queued SelectMarker replaces an older one; confirmed when +0x6c is the record.
        ActionQueue mq;
        mq.push({0, ActionKind::SelectMarker, 1, 0});
        mq.push({0, ActionKind::SelectMarker, 4, 0});
        CHECK(mq.size() == 1 && mq.pop()->target == 4);
        Snapshot ms;
        ms.native.valid = ms.native.inventoryOpen = true;
        ms.native.mapSelection = 1;
        const Expectation e = makeExpectation({1, ActionKind::SelectMarker, 4, 0}, ms);
        CHECK(e.effect == Effect::MarkerIs && evaluate(e, ms) == Outcome::Pending);
        ms.native.mapSelection = 4;
        CHECK(evaluate(e, ms) == Outcome::Confirmed);
    }

    World w;
    ReaderState st;
    Snapshot before = step(w, st);

    // Equip the bow: confirmed when its flag flips.
    ActionTracker t;
    t.begin({7, ActionKind::UseOrEquip, 1, w.bow}, before);
    CHECK(t.busy() && !t.update(step(w, st)));
    w.g.w32(w.g.slotRec(1) + addr::slot::kEquipped, 1);
    auto r = t.update(step(w, st));
    CHECK(r && r->outcome == Outcome::Confirmed && r->id == 7 && !t.busy());

    // Hot slot that never changes: refused after the time-out.
    before = step(w, st);
    t.begin({8, ActionKind::ToggleHotSlot, 2, w.club}, before);
    std::optional<ActionResult> res;
    for (int i = 0; i < 40 && !res; ++i)
        res = t.update(step(w, st));
    CHECK(res && res->outcome == Outcome::Refused);
    // A fast EE (4 snapshots per 60 Hz tick) stretches the time-out: still pending after 40, refused by 15 * 4.
    before = step(w, st);
    t.begin({11, ActionKind::ToggleHotSlot, 2, w.club}, before, 4.0f);
    res.reset();
    int n = 0;
    for (; n < 100 && !res; ++n)
        res = t.update(step(w, st));
    CHECK(res && res->outcome == Outcome::Refused && n >= 59 && n <= 61);

    // Drinking the elixir: quantity change confirms.
    before = step(w, st);
    t.begin({9, ActionKind::UseOrEquip, 3, w.elixir}, before);
    w.g.setQuantity(w.elixir, 50);
    r = t.update(step(w, st));
    CHECK(r && r->outcome == Outcome::Confirmed);

    // Drop: the handle leaves the grid.
    before = step(w, st);
    t.begin({10, ActionKind::Drop, 2, w.club}, before);
    w.g.clearCell(2);
    w.g.clearCell(10);
    r = t.update(step(w, st));
    CHECK(r && r->outcome == Outcome::Confirmed);

    // Buy: a Yes / No box over 0x15 confirms (the purchase itself is answered natively).
    before = step(w, st);
    t.begin({11, ActionKind::Buy, 0, 0}, before);
    const uint32_t box = w.g.alloc(0x200);
    w.g.w32(box + addr::screen::kId, 0x30);
    w.g.w32(addr::kTopScreenPtr, box);
    r = t.update(step(w, st));
    CHECK(r && r->outcome == Outcome::Confirmed);
    w.g.w32(addr::kTopScreenPtr, w.g.screen);

    // Spend a point: points drop by one.
    before = step(w, st);
    t.begin({12, ActionKind::SpendSkillPoint, 0, 0}, before);
    w.g.enc(addr::kStatsBlock + addr::stats::kSkillPoints, 1);
    r = t.update(step(w, st));
    CHECK(r && r->outcome == Outcome::Confirmed);

    // Selection steer.
    before = step(w, st);
    t.begin({13, ActionKind::SelectItem, 16, w.scroll}, before);
    CHECK(!t.update(step(w, st)));
    w.g.w32(w.g.ctl + addr::ctl::kSelection, 16);
    r = t.update(step(w, st));
    CHECK(r && r->outcome == Outcome::Confirmed);

    // Screen closed under an equip: aborted, not refused.
    before = step(w, st);
    t.begin({14, ActionKind::UseOrEquip, 16, w.scroll}, before);
    w.g.w32(addr::kStatsBlock + addr::stats::kInventoryOpen, 0);
    r = t.update(step(w, st));
    CHECK(r && r->outcome == Outcome::Aborted);
    // Close: confirmed by the same flag.
    t.begin({15, ActionKind::Close, -1, 0}, before);
    r = t.update(step(w, st));
    CHECK(r && r->outcome == Outcome::Confirmed);

    ResultQueue rq;
    rq.push({1, ActionKind::Drop, 2, Outcome::Refused});
    auto rr = rq.pop();
    CHECK(rr && rr->outcome == Outcome::Refused && !rq.pop());
}

void testCompare() {
    ItemEntry club, dagger;
    club.category = dagger.category = ItemCategory::Melee;
    club.details = {"Wood Club", "Skill Needed: 2", "Damage: 8", "Speed: Medium", "Durability: 144/150"};
    dagger.details = {"Rynn's Dagger", "Skill Needed: 1", "Damage: 4", "Speed: Fast", "Indestructible"};
    const auto d = compareItems(club, dagger);
    auto find = [&](const char* l) -> const StatDelta* {
        for (const StatDelta& x : d)
            if (x.label == l)
                return &x;
        return nullptr;
    };
    CHECK(find("Damage") && find("Damage")->better == 1 && find("Damage")->equipped == "4");
    CHECK(find("Skill Needed") && find("Skill Needed")->better == -1);
    CHECK(find("Speed") && find("Speed")->better == -1);
    CHECK(find("Durability") && find("Durability")->equipped.empty() && find("Durability")->better == 0);
    // property fallback when no details are cached yet
    ItemEntry a, b;
    a.category = b.category = ItemCategory::Melee;
    a.meleeDamage = 8;
    b.meleeDamage = 4;
    const auto p = compareItems(a, b);
    CHECK(!p.empty() && p[0].label == "Damage" && p[0].better == 1);
    std::string l, v;
    CHECK(splitStatLine("Arrows: 200/200", l, v) && l == "Arrows" && v == "200/200");
    CHECK(!splitStatLine("Indestructible", l, v));
    CHECK(categoryFor(0x12345, 10) == ItemCategory::Melee && categoryFor(0x12345, 99) == ItemCategory::Other);
    CHECK(matchesFilter(ItemCategory::Bow, CategoryFilter::Weapons) &&
          !matchesFilter(ItemCategory::Bow, CategoryFilter::Consumables));
}

void testQuickSlotOrder() {
    // The native bar's order is column by column (33fa20): cells 0, 16, 1, 9, 7 for these hot items; 2 is not hot.
    Snapshot s;
    for (int cell : {9, 1, 16, 0, 2, 7}) {
        ItemEntry e;
        e.slot = e.originCell = cell;
        e.hotSlot = cell != 2;
        s.items.push_back(e);
    }
    std::sort(s.items.begin(), s.items.end(), [](const ItemEntry& a, const ItemEntry& b) { return a.slot < b.slot; });
    const auto q = quickSlotItems(s);
    CHECK(q.size() == 5);
    const int want[] = {0, 16, 1, 9, 7};
    for (size_t i = 0; i < q.size() && i < 5; ++i)
        CHECK(q[i]->originCell == want[i]);
    for (const ItemEntry& e : s.items) {
        if (e.originCell == 9)
            CHECK(quickSlotNumber(s, e) == 4);
        if (e.originCell == 2)
            CHECK(quickSlotNumber(s, e) == 0);
    }
    ItemEntry stock; // the shop stock record (0x1b) never counts
    stock.slot = stock.originCell = 0x1b;
    stock.hotSlot = true;
    s.items.push_back(stock);
    CHECK(quickSlotItems(s).size() == 5);
}

void testLayout() {
    LayoutFrame f = computeFrame({0, 0, 1920, 1080});
    CHECK(f.scale == 1 && f.ox == 0 && f.oy == 0);
    f = computeFrame({0, 0, 3840, 2160});
    CHECK(f.scale == 2 && f.map({10, 10, 5, 5}) == Rect({20, 20, 10, 10}));
    f = computeFrame({0, 0, 5120, 1440}); // 32:9: pillarboxed safe area, bands span everything
    auto near = [](float a, float b) { return std::fabs(a - b) < 0.01f; };
    CHECK(near(f.scale, 1440.0f / 1080.0f) && near(f.ox, (5120 - 2560) / 2.0f) && f.oy == 0);
    CHECK(f.band(0, 100).w == 5120);
    f = computeFrame({100, 50, 1024, 768}); // 4:3 in an offset viewport: letterboxed
    CHECK(near(f.scale, 1024.0f / 1920.0f) && near(f.ox, 100) && near(f.oy, 50 + (768 - 576) / 2.0f));

    auto lines = wrapText("Find Lady Myschala at the palace in Surdana.", 200, FontRole::Body, 20, {});
    CHECK(lines.size() >= 3);
    for (const std::string& l : lines)
        CHECK(estimateTextWidth(l, FontRole::Body, 20) <= 200 || l.find(' ') == std::string::npos);
    CHECK(wrapText("a\nb", 1000, FontRole::Body, 20, {}).size() == 2);
    // French spacing: a lone ':' ';' '!' '?' never starts a line, it stays with the word before it.
    for (const std::string& l : wrapText("aaaa bbbb : cccc ; dd ! ee ?", 100, FontRole::Body, 20, {}))
        CHECK(!l.empty() && !std::strchr(":;!?", l[0]));
    CHECK((wrapText("aaaa bbbb : cccc", 100, FontRole::Body, 20, {}) ==
           std::vector<std::string>{"aaaa", "bbbb :", "cccc"}));
    CHECK((wrapText("x :y", 1000, FontRole::Body, 20, {}) == std::vector<std::string>{"x :y"}));
    const std::string e = ellipsize("A very long item name indeed", 100, FontRole::Body, 20, {});
    CHECK(e.size() > 3 && e.substr(e.size() - 3) == "..." && estimateTextWidth(e, FontRole::Body, 20) <= 100);
    CHECK(ellipsize("Short", 1000, FontRole::Body, 20, {}) == "Short");
}

UiInput keys(std::initializer_list<UiKey> k) {
    UiInput in;
    in.keys = k;
    return in;
}

bool hasAction(const FrameOutput& o, ActionKind k, int target = -999) {
    return std::any_of(o.actions.begin(), o.actions.end(),
                       [&](const UiAction& a) { return a.kind == k && (target == -999 || a.target == target); });
}

bool hasText(const DrawList& d, const std::string& t) {
    return std::any_of(d.commands().begin(), d.commands().end(),
                       [&](const DrawCmd& c) { return c.kind == DrawKind::Text && c.text == t; });
}

void testScreenNavigation() {
    World w;
    ReaderState st;
    Snapshot s = w.read(st);
    InventoryScreen scr;
    const Viewport vp{0, 0, 2560, 1440};
    CHECK(scr.frame(s, {}, vp).draw.size() == 0); // closed
    scr.open(s);
    FrameOutput o = scr.frame(s, {}, vp);
    CHECK(scr.isOpen() && scr.page() == Page::Inventory);
    CHECK(scr.focus() == TargetId({TargetKind::GridCell, 0})); // first item
    CHECK(o.draw.size() > 50 && hasText(o.draw, "Rynn's Dagger") && hasText(o.draw, "Inventory"));
    CHECK(hasText(o.draw, "Health") && hasText(o.draw, "84 / 100"));
    s.stats.hp = 94;
    CHECK(hasText(scr.frame(s, {}, vp).draw, "94 / 100"));
    CHECK(!hasAction(o, ActionKind::SelectItem)); // the dagger already has current details

    // Every command lies inside the viewport.
    bool inside = true;
    for (const DrawCmd& c : o.draw.commands())
        if (c.kind != DrawKind::Line && c.kind != DrawKind::ClipPop)
            inside =
                inside && c.rect.x >= -1 && c.rect.y >= -1 && c.rect.right() <= vp.w + 1 && c.rect.bottom() <= vp.h + 1;
    CHECK(inside);

    // Right -> the bow (1x2), steer its selection once.
    o = scr.frame(s, keys({UiKey::Right}), vp);
    CHECK(scr.focus() == TargetId({TargetKind::GridCell, 1}));
    CHECK(hasAction(o, ActionKind::SelectItem, 1) && o.actions[0].handle == w.bow);
    o = scr.frame(s, {}, vp);
    CHECK(!hasAction(o, ActionKind::SelectItem));
    // Down from the bow (rows 0-1) lands in row 2 below it.
    o = scr.frame(s, keys({UiKey::Down}), vp);
    CHECK(scr.focus() == TargetId({TargetKind::GridCell, 17}));
    o = scr.frame(s, keys({UiKey::Up, UiKey::Left}), vp);
    CHECK(scr.focus() == TargetId({TargetKind::GridCell, 0}));

    // Confirm on the equipped dagger does nothing; on the bow it equips.
    o = scr.frame(s, keys({UiKey::Confirm}), vp);
    CHECK(!hasAction(o, ActionKind::UseOrEquip));
    o = scr.frame(s, keys({UiKey::Right, UiKey::Confirm}), vp);
    CHECK(hasAction(o, ActionKind::UseOrEquip, 1));
    // Drop allowed for the bow, not for the dagger; hot slot.
    o = scr.frame(s, keys({UiKey::Secondary, UiKey::Tertiary}), vp);
    CHECK(hasAction(o, ActionKind::Drop, 1) && hasAction(o, ActionKind::ToggleHotSlot, 1));
    o = scr.frame(s, keys({UiKey::Left, UiKey::Secondary}), vp);
    CHECK(!hasAction(o, ActionKind::Drop));

    // Filter: Consumables -> only the elixir and the scroll are reachable; focus moves onto them.
    o = scr.frame(s, keys({UiKey::FilterNext, UiKey::FilterNext, UiKey::FilterNext}), vp);
    CHECK(scr.filter() == CategoryFilter::Consumables);
    CHECK(scr.focus() == TargetId({TargetKind::GridCell, 3}));
    for (const HitTarget& t : scr.targets())
        if (t.id.kind == TargetKind::GridCell && t.id.index == 0)
            CHECK(!t.navigable);
    o = scr.frame(s, keys({UiKey::FilterPrev, UiKey::FilterPrev, UiKey::FilterPrev}), vp);
    CHECK(scr.filter() == CategoryFilter::All);

    // Pages: next = Character (section 0, no switch), next = Spells (switch to section 1), wrap backwards to Map.
    o = scr.frame(s, keys({UiKey::PageNext}), vp);
    CHECK(scr.page() == Page::Character && !hasAction(o, ActionKind::SwitchSection));
    CHECK(!scr.previewRect().empty());
    CHECK(std::any_of(o.draw.commands().begin(), o.draw.commands().end(),
                      [](const DrawCmd& c) { return c.kind == DrawKind::WorldView; }));
    CHECK(scr.focus().kind == TargetKind::EquipSlot);
    CHECK(o.sound == UiSound::Page);
    // Character: the unequipped weapons are listed under the cards (navigable grid targets) for comparison.
    CHECK(std::any_of(scr.targets().begin(), scr.targets().end(),
                      [](const HitTarget& t) { return t.id.kind == TargetKind::GridCell && t.navigable; }));
    // Item icons carry the category silhouette only as their fallback (drawn when no crop exists).
    CHECK(std::any_of(o.draw.commands().begin(), o.draw.commands().end(), [](const DrawCmd& c) {
        return c.kind == DrawKind::Image && c.image.kind == ImageKind::ItemIcon &&
               c.fallback.kind == ImageKind::CategoryIcon;
    }));
    o = scr.frame(s, keys({UiKey::Right}), vp); // from the Weapon card into its pack column
    CHECK(scr.focus().kind == TargetKind::GridCell && o.sound == UiSound::Move);
    o = scr.frame(s, keys({UiKey::Left}), vp);
    CHECK(scr.focus().kind == TargetKind::EquipSlot);
    o = scr.frame(s, keys({UiKey::PageNext}), vp);
    CHECK(scr.page() == Page::Spells && hasAction(o, ActionKind::SwitchSection, 1));
    CHECK(scr.focus() == TargetId({TargetKind::Spell, 0}) && scr.previewRect().empty());
    // Focus selects natively (here it already is the selection); Confirm summons.
    o = scr.frame(s, keys({UiKey::Confirm}), vp);
    CHECK(hasAction(o, ActionKind::CastOrSummon, 0) && !hasAction(o, ActionKind::SelectSpell));
    o = scr.frame(s, keys({UiKey::Down}), vp); // Ice Blast not learned: not focusable
    CHECK(scr.focus() == TargetId({TargetKind::Spell, 0}) && !hasAction(o, ActionKind::SelectSpell));

    // Skills: Right spends, Left returns, Down moves.
    o = scr.frame(s, keys({UiKey::PageNext}), vp);
    CHECK(scr.page() == Page::Skills && scr.focus() == TargetId({TargetKind::Skill, 0}));
    o = scr.frame(s, keys({UiKey::Right, UiKey::Left, UiKey::Down}), vp);
    CHECK(hasAction(o, ActionKind::SpendSkillPoint, 0) && hasAction(o, ActionKind::ReturnSkillPoint, 0));
    CHECK(scr.focus() == TargetId({TargetKind::Skill, 1}));

    // Journal shows the listed quest; Map lists the marker.
    o = scr.frame(s, keys({UiKey::PageNext}), vp);
    CHECK(scr.page() == Page::Journal && scr.focus() == TargetId({TargetKind::Quest, 0}));
    CHECK(hasText(o.draw, "PRIMARY QUESTS") && hasText(o.draw, "Surdana"));
    // The game's map selection (another record) is steered to the focused marker, once per focus.
    s.native.section = 3;
    s.native.mapSelection = 0;
    o = scr.frame(s, keys({UiKey::PageNext}), vp);
    CHECK(scr.page() == Page::Map && scr.focus() == TargetId({TargetKind::Marker, 1}));
    CHECK(hasText(o.draw, "The Palace") && hasAction(o, ActionKind::SelectMarker, 1));
    o = scr.frame(s, {}, vp);
    CHECK(!hasAction(o, ActionKind::SelectMarker));
    scr.onResult({1, ActionKind::SelectMarker, 1, Outcome::Refused});
    CHECK(scr.toast().empty());
    s.native.section = -1;
    s.native.mapSelection = -1;
    o = scr.frame(s, keys({UiKey::PageNext}), vp);
    CHECK(scr.page() == Page::Inventory && scr.focus() == TargetId({TargetKind::GridCell, 0})); // remembered

    // Refusal toast.
    scr.onResult({1, ActionKind::Drop, 1, Outcome::Refused});
    o = scr.frame(s, {}, vp);
    CHECK(!scr.toast().empty() && hasText(o.draw, scr.toast()));

    // Close.
    o = scr.frame(s, keys({UiKey::Back}), vp);
    CHECK(o.wantsClose && hasAction(o, ActionKind::Close) && !scr.isOpen());
}

void testScreenWheelPages() {
    World w;
    ReaderState st;
    Snapshot s = w.read(st);
    InventoryScreen scr;
    const Viewport vp{0, 0, 1920, 1080};
    scr.open(s);
    scr.frame(s, {}, vp);
    // The wheel turns the pages like the original screen's wheel turns its sections.
    UiInput wheelDown;
    wheelDown.wheel = -1;
    FrameOutput o = scr.frame(s, wheelDown, vp);
    CHECK(scr.page() == Page::Character && o.sound == UiSound::Page);
    UiInput wheelUp;
    wheelUp.wheel = 1;
    o = scr.frame(s, wheelUp, vp);
    CHECK(scr.page() == Page::Inventory && scr.focus() == TargetId({TargetKind::GridCell, 0}));
    // The Journal keeps walking its entries instead.
    scr.frame(s, keys({UiKey::PageNext, UiKey::PageNext, UiKey::PageNext, UiKey::PageNext}), vp);
    CHECK(scr.page() == Page::Journal);
    wheelDown.wheel = -1;
    o = scr.frame(s, wheelDown, vp);
    CHECK(scr.page() == Page::Journal); // the entries scroll, the page does not turn
}

void testScreenMouse() {
    World w;
    ReaderState st;
    Snapshot s = w.read(st);
    InventoryScreen scr;
    const Viewport vp{0, 0, 1920, 1080};
    scr.open(s);
    scr.frame(s, {}, vp);
    // Hover the elixir: focus follows; a single click only focuses, a double click uses.
    const Rect cell = design::gridCell(3);
    UiInput in;
    in.pointerValid = in.pointerMoved = true;
    in.pointerX = cell.cx();
    in.pointerY = cell.cy();
    FrameOutput o = scr.frame(s, in, vp);
    CHECK(scr.focus() == TargetId({TargetKind::GridCell, 3}) && scr.hover() == scr.focus());
    in.pointerMoved = false;
    in.leftClick = true;
    o = scr.frame(s, in, vp);
    CHECK(!hasAction(o, ActionKind::UseOrEquip));
    in.doubleClick = true;
    o = scr.frame(s, in, vp);
    CHECK(hasAction(o, ActionKind::UseOrEquip, 3));
    // Click a page tab.
    const Rect tab = design::pageTab(2, 6); // Inventory, Character, Spells, ... (no shop)
    in = {};
    in.pointerValid = in.leftClick = true;
    in.pointerX = tab.cx();
    in.pointerY = tab.cy();
    o = scr.frame(s, in, vp);
    CHECK(scr.page() == Page::Spells);
    // Click the Back hint in the footer.
    const HitTarget* back = nullptr;
    for (const HitTarget& t : scr.targets())
        if (t.id == TargetId{TargetKind::Hint, static_cast<int>(Prompt::Back)})
            back = &t;
    CHECK(back != nullptr);
    if (back) {
        in = {};
        in.pointerValid = in.leftClick = true;
        in.pointerX = back->rect.cx();
        in.pointerY = back->rect.cy();
        o = scr.frame(s, in, vp);
        CHECK(o.wantsClose);
    }
    // Right click closes.
    scr.open(s);
    in = {};
    in.rightClick = true;
    o = scr.frame(s, in, vp);
    CHECK(o.wantsClose && !scr.isOpen());
}

// Multiplayer sessions: the Journal tab is greyed out, skipped by page cycling, not clickable and not enterable.
void testScreenJournalDisabledInMultiplayer() {
    World w;
    ReaderState st;
    Snapshot s = w.read(st);
    const Viewport vp{0, 0, 1920, 1080};
    InventoryScreen scr;
    CHECK(InventoryScreen::pageEnabled(s, Page::Journal)); // single player unchanged
    s.multiplayer = true;
    CHECK(!InventoryScreen::pageEnabled(s, Page::Journal) && InventoryScreen::pageEnabled(s, Page::Map));

    // Opening on the Journal falls back to the Inventory.
    scr.open(s, Page::Journal);
    scr.frame(s, {}, vp);
    CHECK(scr.page() == Page::Inventory);

    // The tab is still listed but disabled.
    bool listed = false, disabled = false;
    for (const HitTarget& t : scr.targets())
        if (t.id == TargetId{TargetKind::PageTab, static_cast<int>(Page::Journal)}) {
            listed = true;
            disabled = !t.enabled;
        }
    CHECK(listed && disabled);

    // Forward cycling goes Skills -> Map, backward Map -> Skills.
    FrameOutput o = scr.frame(s, keys({UiKey::PageNext, UiKey::PageNext, UiKey::PageNext}), vp);
    CHECK(scr.page() == Page::Skills);
    o = scr.frame(s, keys({UiKey::PageNext}), vp);
    CHECK(scr.page() == Page::Map && !hasAction(o, ActionKind::SwitchSection, 4));
    o = scr.frame(s, keys({UiKey::PagePrev}), vp);
    CHECK(scr.page() == Page::Skills && !hasAction(o, ActionKind::SwitchSection, 4));

    // A click on the tab does nothing.
    const Rect tab = design::pageTab(4, 6);
    UiInput in;
    in.pointerValid = in.leftClick = true;
    in.pointerX = tab.cx();
    in.pointerY = tab.cy();
    o = scr.frame(s, in, vp);
    CHECK(scr.page() == Page::Skills && !hasAction(o, ActionKind::SwitchSection, 4));

    // The Journal was current when the session began: back to the Inventory.
    Snapshot sp = w.read(st);
    InventoryScreen j;
    j.open(sp, Page::Journal);
    j.frame(sp, {}, vp);
    CHECK(j.page() == Page::Journal);
    sp.multiplayer = true;
    o = j.frame(sp, {}, vp);
    CHECK(j.page() == Page::Inventory);
}

// A campaign without spells (manifest `campaign_spells = false`): no Spells tab at all, page cycling goes Character ->
// Skills, the page cannot be opened or clicked, and the Character page has no mana bar.
void testScreenSpellsOffInCampaign() {
    World w;
    ReaderState st;
    Snapshot s = w.read(st);
    const Viewport vp{0, 0, 1920, 1080};
    InventoryScreen scr;
    CHECK(s.spellsEnabled && InventoryScreen::pageEnabled(s, Page::Spells)); // the disc game unchanged
    const size_t withSpells = scr.visiblePages(s).size();
    s.spellsEnabled = false;
    const std::vector<Page> pages = scr.visiblePages(s);
    CHECK(pages.size() + 1 == withSpells && !InventoryScreen::pageEnabled(s, Page::Spells));
    for (Page p : pages)
        CHECK(p != Page::Spells);

    // Opening on Spells falls back to the Inventory; no tab target for it.
    scr.open(s, Page::Spells);
    FrameOutput o = scr.frame(s, {}, vp);
    CHECK(scr.page() == Page::Inventory);
    for (const HitTarget& t : scr.targets())
        CHECK(!(t.id == TargetId{TargetKind::PageTab, static_cast<int>(Page::Spells)}));
    CHECK(!hasText(o.draw, "Spells"));

    // Forward cycling: Inventory -> Character -> Skills; backward Skills -> Character. No switch to native section 1.
    o = scr.frame(s, keys({UiKey::PageNext}), vp);
    CHECK(scr.page() == Page::Character && !hasText(o.draw, "Mana"));
    o = scr.frame(s, keys({UiKey::PageNext}), vp);
    CHECK(scr.page() == Page::Skills && !hasAction(o, ActionKind::SwitchSection, 1));
    o = scr.frame(s, keys({UiKey::PagePrev}), vp);
    CHECK(scr.page() == Page::Character && !hasAction(o, ActionKind::SwitchSection, 1));

    // The disc game: the Character page shows the mana bar.
    Snapshot d = w.read(st);
    InventoryScreen c;
    c.open(d, Page::Character);
    o = c.frame(d, {}, vp);
    CHECK(c.page() == Page::Character && hasText(o.draw, "Mana"));

    // Switched to a campaign without spells while the Spells page is up: back to the Inventory.
    InventoryScreen sp;
    sp.open(d, Page::Spells);
    sp.frame(d, {}, vp);
    CHECK(sp.page() == Page::Spells);
    d.spellsEnabled = false;
    sp.frame(d, {}, vp);
    CHECK(sp.page() == Page::Inventory);
}

// A campaign without spells: the Skills page and the Character page list Melee and Archery only, focus never reaches
// the Magic row and no point can be spent on it; the disc game keeps all three.
void testSkillsWithoutMagic() {
    World w;
    ReaderState st;
    const Viewport vp{0, 0, 1920, 1080};
    Snapshot d = w.read(st);
    CHECK(d.skills.entries.size() == 3 && d.skills.entries[2].id == kMagicSkillId && d.skills.unspentPoints > 0);
    InventoryScreen disc;
    disc.open(d, Page::Skills);
    FrameOutput o = disc.frame(d, {}, vp);
    CHECK(hasText(o.draw, "Magic"));
    bool magicTarget = false;
    for (const HitTarget& t : disc.targets())
        magicTarget |= t.id == TargetId{TargetKind::SkillPlus, 2};
    CHECK(magicTarget);

    Snapshot s = w.read(st);
    s.spellsEnabled = false;
    InventoryScreen scr;
    scr.open(s, Page::Skills);
    o = scr.frame(s, {}, vp);
    CHECK(scr.page() == Page::Skills && hasText(o.draw, "Melee") && hasText(o.draw, "Archery") &&
          !hasText(o.draw, "Magic"));
    for (const HitTarget& t : scr.targets())
        CHECK(t.id.index != 2 || (t.id.kind != TargetKind::Skill && t.id.kind != TargetKind::SkillPlus &&
                                  t.id.kind != TargetKind::SkillMinus));
    // Down from Archery stays on Archery (or wraps to Melee); Right there never spends on row 2.
    o = scr.frame(s, keys({UiKey::Down, UiKey::Down, UiKey::Down}), vp);
    CHECK(scr.focus().kind == TargetKind::Skill && scr.focus().index != 2);
    o = scr.frame(s, keys({UiKey::Right}), vp);
    CHECK(!hasAction(o, ActionKind::SpendSkillPoint, 2) &&
          hasAction(o, ActionKind::SpendSkillPoint, scr.focus().index));
    // The rows close up: Archery stands where it stands with spells (row 1), nothing is drawn in row 2's place.
    const HitTarget* archery = nullptr;
    for (const HitTarget& t : scr.targets())
        if (t.id == TargetId{TargetKind::Skill, 1})
            archery = &t;
    const HitTarget* archeryDisc = nullptr;
    for (const HitTarget& t : disc.targets())
        if (t.id == TargetId{TargetKind::Skill, 1})
            archeryDisc = &t;
    CHECK(archery && archeryDisc && archery->rect.y == archeryDisc->rect.y);

    InventoryScreen ch;
    ch.open(s, Page::Character);
    o = ch.frame(s, {}, vp);
    CHECK(ch.page() == Page::Character && hasText(o.draw, "Archery") && !hasText(o.draw, "Magic"));
}

void testScreenShopAndGuards() {
    World w;
    using S = FakeGame::ItemSpec;
    S stock;
    stock.cls = addr::cls::kSpellScroll;
    stock.type = addr::actor::kTypeUsable;
    stock.nameId = 0x3000b;
    w.g.addItem(addr::ctl::kSelShopStock, stock);
    w.g.w32(w.g.ctl + addr::ctl::kShopMode, 1);
    ReaderState st;
    Snapshot s = w.read(st);
    InventoryScreen scr;
    const Viewport vp{0, 0, 1920, 1080};
    scr.open(s);
    FrameOutput o = scr.frame(s, {}, vp);
    CHECK(scr.page() == Page::Shop && scr.focus() == TargetId({TargetKind::ShopStock, 0}));
    CHECK(hasText(o.draw, "Merchant"));
    o = scr.frame(s, keys({UiKey::Confirm, UiKey::FilterNext}), vp);
    CHECK(hasAction(o, ActionKind::Buy) && hasAction(o, ActionKind::ShopBrowse, 1));
    o = scr.frame(s, keys({UiKey::Right, UiKey::Up, UiKey::Confirm}), vp); // card -> empty cell 8 -> dagger
    CHECK(scr.focus() == TargetId({TargetKind::GridCell, 0}) && hasAction(o, ActionKind::Sell, 0));
    // No hot slot in a shop.
    o = scr.frame(s, keys({UiKey::PageNext, UiKey::Tertiary}), vp);
    CHECK(scr.page() == Page::Inventory && !hasAction(o, ActionKind::ToggleHotSlot));

    // Invalid snapshot: a message, Back still closes.
    Snapshot bad;
    bad.native.onDragon = true;
    o = scr.frame(bad, {}, vp);
    CHECK(hasText(o.draw, "The inventory can't be opened while riding Arokh."));
    o = scr.frame(bad, keys({UiKey::Back}), vp);
    CHECK(o.wantsClose);
}

// The key that opened the screen (held, late key-down message, auto-repeat) does not count until it was released.
void testKeyGate() {
    KeyGate g;
    constexpr int kTab = 512, kEsc = 513, kPadBack = 600;
    g.reset();
    // Tab still held from the open: its press (a late WM_KEYDOWN or a repeat after the overlay cleared its key state)
    // is ignored, and so are repeats while it stays down.
    CHECK(!g.accept(kTab, true, true));
    CHECK(!g.armed(kTab));
    CHECK(!g.accept(kTab, true, true)); // auto-repeat
    CHECK(!g.accept(kTab, true, false));
    // Released: armed, the release itself is no press.
    CHECK(!g.accept(kTab, false, false) && g.armed(kTab));
    // A new press counts.
    CHECK(g.accept(kTab, true, true));
    // Keys up at the open are armed at once.
    CHECK(g.accept(kEsc, false, false) == false && g.armed(kEsc));
    CHECK(g.accept(kEsc, true, true));
    // Polled pad buttons follow the same rule: Select held through the open does not close.
    CHECK(!g.accept(kPadBack, true, true));
    CHECK(!g.accept(kPadBack, false, false));
    CHECK(g.accept(kPadBack, true, true));
    // Reopening forgets everything: Tab held again is held over again.
    g.reset();
    CHECK(!g.armed(kTab) && !g.accept(kTab, true, true));
    // Out-of-range ids pass through.
    CHECK(g.accept(-1, true, true) && g.accept(KeyGate::kKeys, true, true));
}

void setAnimation(World& w, float v) {
    uint32_t bits;
    std::memcpy(&bits, &v, 4);
    w.g.w32(w.g.screen + addr::screen::kAnimSpeed, bits);
}

// A close asked for during the open animation waits for it (never dropped); ignored taps are repeated; a screen that
// never closes ends in Failed (the glue falls back to the native page).
void testCloseExecutor() {
    World w;
    ReaderState st;
    setAnimation(w, 1.0f); // opening
    Snapshot s = w.read(st);
    CHECK(s.native.animation > 0);
    CloseExecutor c;
    c.begin();
    for (int i = 0; i < 50; ++i)
        CHECK(c.update(w.read(st)) == CloseExecutor::Step::Wait);
    CHECK(c.deferredFrames() == 50 && c.taps() == 0 && c.active());
    setAnimation(w, 0.0f); // open animation over: tap once the controller has been idle for idleFrames snapshots
    CHECK(c.update(w.read(st)) == CloseExecutor::Step::Wait && c.update(w.read(st)) == CloseExecutor::Step::Wait);
    CHECK(c.update(w.read(st)) == CloseExecutor::Step::Tap && c.taps() == 1);
    setAnimation(w, -2.0f); // 431d10 started the close animation
    CHECK(c.update(w.read(st)) == CloseExecutor::Step::Wait);
    w.g.w32(addr::kStatsBlock + addr::stats::kInventoryOpen, 0);
    CHECK(c.update(w.read(st)) == CloseExecutor::Step::Done && !c.active());

    // Ignored taps: repeated after tapWait, Failed after maxTaps.
    World w2;
    ReaderState st2;
    CloseExecutor::Limits lim;
    lim.tapWait = 5;
    lim.maxTaps = 2;
    CloseExecutor c2(lim);
    c2.begin();
    int taps = 0;
    CloseExecutor::Step last = CloseExecutor::Step::Wait;
    for (int i = 0; i < 40 && last != CloseExecutor::Step::Failed; ++i) {
        last = c2.update(w2.read(st2));
        taps += last == CloseExecutor::Step::Tap;
    }
    CHECK(taps == 2 && last == CloseExecutor::Step::Failed && !c2.active());

    // A box over the screen: the close waits without spending taps.
    World w3;
    ReaderState st3;
    CloseExecutor c3;
    c3.begin();
    const uint32_t box = w3.g.alloc(0x200);
    w3.g.w32(box + addr::screen::kId, 0x30);
    w3.g.w32(addr::kTopScreenPtr, box);
    CHECK(c3.update(w3.read(st3)) == CloseExecutor::Step::Wait && c3.taps() == 0);
    w3.g.w32(addr::kTopScreenPtr, w3.g.screen);
    CloseExecutor::Step s3 = CloseExecutor::Step::Wait;
    for (int i = 0; i < 5 && s3 == CloseExecutor::Step::Wait; ++i)
        s3 = c3.update(w3.read(st3));
    CHECK(s3 == CloseExecutor::Step::Tap && c3.taps() == 1);

    // A busy controller (a selection change in flight): no tap until it has been idle for idleFrames snapshots; a
    // controller that never settles gets the tap after busyWait.
    World w5;
    ReaderState st5;
    CloseExecutor c5;
    c5.begin();
    w5.g.w32(w5.g.ctl + addr::ctl::kBusy, 1);
    for (int i = 0; i < 20; ++i)
        CHECK(c5.update(w5.read(st5)) == CloseExecutor::Step::Wait);
    w5.g.w32(w5.g.ctl + addr::ctl::kBusy, 0);
    CHECK(c5.update(w5.read(st5)) == CloseExecutor::Step::Wait && c5.update(w5.read(st5)) == CloseExecutor::Step::Wait);
    CHECK(c5.update(w5.read(st5)) == CloseExecutor::Step::Tap && c5.busyFrames() == 22);
    // A screen whose controller was already idle before the close was asked for taps at once; a busy controller
    // still waits whatever was seen before.
    World w7;
    ReaderState st7;
    CloseExecutor c7;
    c7.begin(2);
    CHECK(c7.update(w7.read(st7)) == CloseExecutor::Step::Tap && c7.busyFrames() == 0);
    CloseExecutor c8;
    c8.begin(5);
    w7.g.w32(w7.g.ctl + addr::ctl::kBusy, 1);
    CHECK(c8.update(w7.read(st7)) == CloseExecutor::Step::Wait);
    CloseExecutor::Limits lim6;
    lim6.busyWait = 8;
    CloseExecutor c6(lim6);
    c6.begin();
    World w6;
    ReaderState st6;
    w6.g.w32(w6.g.ctl + addr::ctl::kBusy, 1);
    int waits = 0;
    while (c6.update(w6.read(st6)) == CloseExecutor::Step::Wait && waits < 50)
        ++waits;
    CHECK(waits == 8);

    // Endless open animation: Failed after openWait.
    World w4;
    ReaderState st4;
    setAnimation(w4, 1.0f);
    CloseExecutor::Limits lim4;
    lim4.openWait = 10;
    CloseExecutor c4(lim4);
    c4.begin();
    last = CloseExecutor::Step::Wait;
    int n = 0;
    while (last == CloseExecutor::Step::Wait && n < 100) {
        last = c4.update(w4.read(st4));
        ++n;
    }
    CHECK(last == CloseExecutor::Step::Failed && n == 11);
}

// The host screen closes itself on Back; a Close the game refused brings it back where it was.
void testScreenCloseRefused() {
    World w;
    ReaderState st;
    Snapshot s = w.read(st);
    InventoryScreen scr;
    const Viewport vp{0, 0, 1920, 1080};
    scr.open(s);
    scr.frame(s, keys({UiKey::PageNext}), vp);
    CHECK(scr.page() == Page::Character);
    const Rect preview = scr.previewRect();
    FrameOutput o = scr.frame(s, keys({UiKey::Close}), vp);
    CHECK(o.wantsClose && !scr.isOpen() && scr.closePending());
    CHECK(scr.previewRect() == preview && !preview.empty()); // kept through the close animation
    scr.onResult({1, ActionKind::Close, -1, Outcome::Refused});
    CHECK(scr.isOpen() && !scr.closePending() && scr.page() == Page::Character);
    o = scr.frame(s, {}, vp);
    CHECK(o.draw.size() > 0 && !o.wantsClose);
    // Confirmed: stays closed.
    o = scr.frame(s, keys({UiKey::Back}), vp);
    scr.onResult({2, ActionKind::Close, -1, Outcome::Confirmed});
    CHECK(!scr.isOpen() && !scr.closePending() && scr.previewRect().empty());
    // A late refusal for a screen that was not waiting does not reopen it.
    scr.onResult({3, ActionKind::Close, -1, Outcome::Refused});
    CHECK(!scr.isOpen());
}

} // namespace

// A campaign without a gold counter (manifest `campaign_gold_counter = false`): no gold in the header or on the
// Character page; the disc game and an open shop keep it.
void testScreenGoldHiddenInCampaign() {
    World w;
    ReaderState st;
    Snapshot s = w.read(st);
    const Viewport vp{0, 0, 1920, 1080};
    const std::string amount = std::to_string(s.stats.gold);
    CHECK(s.goldShown && goldVisible(s) && s.stats.gold > 0);
    InventoryScreen on;
    on.open(s, Page::Inventory);
    FrameOutput o = on.frame(s, {}, vp);
    CHECK(hasText(o.draw, "Gold") && hasText(o.draw, amount)); // the disc game: header gold
    on.open(s, Page::Character);
    o = on.frame(s, {}, vp);
    CHECK(on.page() == Page::Character && hasText(o.draw, "Gold") && hasText(o.draw, amount));

    s.goldShown = false;
    CHECK(!goldVisible(s));
    InventoryScreen off;
    for (Page p : {Page::Inventory, Page::Character, Page::Skills, Page::Journal}) {
        off.open(s, p);
        o = off.frame(s, {}, vp);
        CHECK(off.page() == p && !hasText(o.draw, "Gold") && !hasText(o.draw, amount));
    }
    // The other Character lines stay.
    off.open(s, Page::Character);
    o = off.frame(s, {}, vp);
    CHECK(hasText(o.draw, "Health") && hasText(o.draw, "Experience") && hasText(o.draw, "Skills"));
    // A shop always shows what the player can pay.
    s.shop.active = true;
    CHECK(goldVisible(s));
}

int main() {
    testCodec();
    testReader();
    testPauseReaderUsesTheDiscAddresses();
    testExternalBowAndQuiver();
    testWeaponEffects();
    testElixirStack();
    testShopAndGuards();
    testExchange();
    testActions();
    testCompare();
    testQuickSlotOrder();
    testLayout();
    testScreenNavigation();
    testScreenWheelPages();
    testScreenMouse();
    testScreenJournalDisabledInMultiplayer();
    testScreenSpellsOffInCampaign();
    testScreenGoldHiddenInCampaign();
    testSkillsWithoutMagic();
    testScreenShopAndGuards();
    testKeyGate();
    testCloseExecutor();
    testScreenCloseRefused();
    std::printf("%d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
