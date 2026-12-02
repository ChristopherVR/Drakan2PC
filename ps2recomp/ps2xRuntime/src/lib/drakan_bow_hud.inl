// Included by drakan_input_glue.cpp. PAL hooks for Order of the Flame's carried bow ammunition.
constexpr uint32_t kHudWeaponLookup = 0x49e2d0u, kHudBowLookupReturn = 0x3add8cu;
constexpr uint32_t kHudNumberDraw = 0x3ae5b8u, kHudOrbNumberReturn = 0x3ae300u;
constexpr uint32_t kFindBowQuiver = 0x49cac8u;
constexpr uint32_t kBuildBowDetails = 0x342f90u;
constexpr uint32_t kDropItem = 0x31b188u, kInventoryDropReturn = 0x33c5c4u;
constexpr uint32_t kDetachQuiver = 0x210b58u, kRemoveNockedArrow = 0x20e5a8u, kNockArrow = 0x20f9c8u;
constexpr uint32_t kPlayerBowItem = 0xa58u, kAttachedItem = 0x400000u;
constexpr uint32_t kHudCountLocal = 0xa4u;
// The orb uses a positive count to choose its ammo icon and to draw the number. Reserve a value outside the
// number renderer's range for an empty quiver, and draw it as zero.
constexpr uint32_t kHudEmptyQuiver = 100000;
PS2Runtime::RecompiledFunction g_origHudWeaponLookup = nullptr, g_origHudNumberDraw = nullptr;
PS2Runtime::RecompiledFunction g_origBowDetails = nullptr, g_origBowItemDrop = nullptr;

bool ootfBowAmmoActive() {
    return drakan_game::current() == drakan_game::Game::Ootf && !arenaWorldMode();
}

uint32_t bowInventoryItem(const uint8_t* ram, uint32_t inventory, uint32_t index) {
    using namespace gameui::addr;
    if (index > ctl::kSelShopStock)
        return 0;
    uint32_t offset = ctl::kSlots + index * ctl::kSlotStride;
    if (index == ctl::kSelSlot1A)
        offset = ctl::kSlot1A;
    else if (index == ctl::kSelShopStock)
        offset = ctl::kSlotShopStock;
    return guest::readHeap32(ram, inventory + offset + slot::kItem);
}

uint32_t bowItemData(const uint8_t* ram, uint32_t item) {
    using namespace gameui::addr;
    const uint32_t instance = guest::readHeap32(ram, item + actor::kInstance);
    return guest::readHeap32(ram, instance + actor::kInstanceData);
}

uint32_t bowItemClass(const uint8_t* ram, uint32_t item) {
    using namespace gameui::addr;
    const guest::RamView<gameui::IGuestMemory> mem(ram);
    const uint32_t context = mem.read32(kContextPtr);
    return gameui::isItemHandle(mem, item)
               ? gameui::resourceClass(mem, mem.read32(context + ctx::kResourceDb), mem.read16(item + actor::kResIndex))
               : 0;
}

uint32_t bowQuiverCount(const uint8_t* ram, uint32_t item) {
    const uint32_t count = guest::readHeap32(ram, bowItemData(ram, item) + gameui::addr::actor::kStackCount);
    return count < kHudEmptyQuiver ? count : 0;
}

std::optional<uint32_t> findBowQuiver(uint8_t* ram, R5900Context& c, PS2Runtime& rt, uint32_t holder,
                                      uint32_t inventory, uint32_t bow) {
    const auto slot =
        drakan_guest::callImmediate(ram, c, rt, GuestCall(kFindBowQuiver).arg(holder).arg(inventory).arg(bow));
    if (!slot)
        return std::nullopt;
    const uint32_t quiver = bowInventoryItem(ram, inventory, *slot);
    return bowQuiverCount(ram, quiver) ? quiver : 0;
}

void showBowQuiverCount(uint8_t* ram, uint32_t inventory, uint32_t count) {
    using namespace gameui::addr;
    // Keep the game's localized label and replace the durability pair on its original details screen.
    char* quantity = reinterpret_cast<char*>(ram + guest::ramOffset(inventory + ctl::kBowQuantityLine));
    if (std::memchr(quantity, '\0', ctl::kDetailLineSize)) {
        char* separator = std::strrchr(quantity, ' ');
        if (separator && std::strchr(separator, '/'))
            std::snprintf(separator + 1, ctl::kDetailLineSize - (separator + 1 - quantity), "%u", count);
    }
}

void hookBowDetails(uint8_t* ram, R5900Context* c, PS2Runtime* rt) {
    using namespace gameui::addr;
    const uint32_t inventory = getRegU32(c, 4), cell = getRegU32(c, 5);
    if (c->pc != kBuildBowDetails || !ootfBowAmmoActive() || cell >= ctl::kSlotCount ||
        !guest::isHeapPtr(inventory, ctl::kDetailsValid + 4) || guest::readHeap32(ram, inventory + ctl::kShopMode))
        return g_origBowDetails(ram, c, rt);

    const uint32_t item = bowInventoryItem(ram, inventory, cell);
    const uint32_t bow = bowItemData(ram, item);
    if (bowItemClass(ram, item) != cls::kBow || guest::readHeap32(ram, bow + actor::kBowInternalAmmo) != 0xffffffffu)
        return g_origBowDetails(ram, c, rt);

    const uint32_t holder = inventory - player::kController + gameui::dualwield::kPlayerLeftHolder;
    const auto quiver = findBowQuiver(ram, *c, *rt, holder, inventory, bow);
    if (!quiver)
        return g_origBowDetails(ram, c, rt);

    // The builder formats projectile stats from the saved preference. Give it the quiver the bow can actually use.
    const uint32_t preference = bow + actor::kBowPreferredQuiver;
    const uint32_t saved = guest::read32(ram, preference);
    const uint32_t available = *quiver ? guest::read16(ram, *quiver + actor::kResIndex) : 0xffffffffu;
    const uint32_t returnPc = getRegU32(c, 31);
    const ScopedEeNoPreempt noPreempt;
    guest::write32(ram, preference, available);
    g_origBowDetails(ram, c, rt);
    guest::write32(ram, preference, saved);
    if (c->pc == returnPc && guest::read32(ram, inventory + ctl::kDetailsValid))
        showBowQuiverCount(ram, inventory, bowQuiverCount(ram, *quiver));
}

void hookBowItemDrop(uint8_t* ram, R5900Context* c, PS2Runtime* rt) {
    using namespace gameui::addr;
    const uint32_t playerData = getRegU32(c, 4), item = getRegU32(c, 5);
    if (c->pc != kDropItem || getRegU32(c, 31) != kInventoryDropReturn || !ootfBowAmmoActive() ||
        !(guest::readHeap32(ram, item + world::handle::kRefTag) & kAttachedItem) ||
        bowItemClass(ram, item) != cls::kAmmoA)
        return g_origBowItemDrop(ram, c, rt);

    const ScopedEeNoPreempt noPreempt;
    // The carried stack itself is attached to Rynn as a visual quiver. Detach it before native drop physics.
    drakan_guest::callImmediate(ram, *c, *rt, GuestCall(kDetachQuiver).arg(playerData));
    const uint32_t bow = bowItemData(ram, guest::readHeap32(ram, playerData + kPlayerBowItem));
    const uint32_t holder = playerData + gameui::dualwield::kPlayerLeftHolder;
    const bool drawn = guest::readHeap32(ram, holder) == gameui::dualwield::kBowMode &&
                       guest::readHeap32(ram, bow + actor::kBowInternalAmmo) == 0xffffffffu;
    if (drawn)
        drakan_guest::callImmediate(ram, *c, *rt, GuestCall(kRemoveNockedArrow).arg(bow));

    g_origBowItemDrop(ram, c, rt);
    if (drawn && c->pc == kInventoryDropReturn) {
        const auto next = findBowQuiver(ram, *c, *rt, holder, playerData + player::kController, bow);
        if (next && *next)
            drakan_guest::callImmediate(ram, *c, *rt, GuestCall(kNockArrow).arg(playerData));
    }
}

void hookHudWeaponLookup(uint8_t* ram, R5900Context* c, PS2Runtime* rt) {
    const uint32_t holder = getRegU32(c, 4);
    const bool bowLookup = getRegU32(c, 31) == kHudBowLookupReturn;
    g_origHudWeaponLookup(ram, c, rt);
    const uint32_t bow = getRegU32(c, 2);
    if (!bowLookup || c->pc != kHudBowLookupReturn || !ootfBowAmmoActive() ||
        guest::readHeap32(ram, bow + gameui::addr::actor::kBowInternalAmmo) != 0xffffffffu)
        return;

    using namespace gameui::addr;
    const uint32_t inventory = getRegU32(c, 20) + player::kController; // HUD's s4 is the player
    const auto quiver = findBowQuiver(ram, *c, *rt, holder, inventory, bow);
    if (!quiver)
        return;

    // The HUD loads v0 + 0x14, then decodes and stores the count at sp + 0xa4. Feed that load from the HUD's own
    // count local so the renderer uses the selected quiver without changing the weapon or the inventory.
    const uint32_t count = bowQuiverCount(ram, *quiver);
    const uint32_t countLocal = getRegU32(c, 29) + kHudCountLocal;
    guest::write32(ram, countLocal,
                   gameui::encodeValue(count ? count : kHudEmptyQuiver, guest::read32(ram, kDecodeKey)));
    SET_GPR_U32(c, 2, countLocal - actor::kQtyCur);
}

void hookHudNumberDraw(uint8_t* ram, R5900Context* c, PS2Runtime* rt) {
    if (c->pc == kHudNumberDraw && getRegU32(c, 31) == kHudOrbNumberReturn && getRegU32(c, 5) == kHudEmptyQuiver &&
        ootfBowAmmoActive())
        SET_GPR_U32(c, 5, 0);
    g_origHudNumberDraw(ram, c, rt);
}

void installBowHudHooks(PS2Runtime& rt) {
    g_origHudWeaponLookup = rt.lookupFunction(kHudWeaponLookup);
    g_origHudNumberDraw = rt.lookupFunction(kHudNumberDraw);
    if (g_origHudWeaponLookup && g_origHudNumberDraw && rt.hasFunction(kFindBowQuiver)) {
        rt.replaceFunction(kHudWeaponLookup, &hookHudWeaponLookup);
        rt.replaceFunction(kHudNumberDraw, &hookHudNumberDraw);
    }
    g_origBowDetails = rt.lookupFunction(kBuildBowDetails);
    if (g_origBowDetails && rt.hasFunction(kFindBowQuiver))
        rt.replaceFunction(kBuildBowDetails, &hookBowDetails);
    g_origBowItemDrop = rt.lookupFunction(kDropItem);
    if (g_origBowItemDrop && rt.hasFunction(kDetachQuiver) && rt.hasFunction(kRemoveNockedArrow) &&
        rt.hasFunction(kNockArrow) && rt.hasFunction(kFindBowQuiver))
        rt.replaceFunction(kDropItem, &hookBowItemDrop);
}
