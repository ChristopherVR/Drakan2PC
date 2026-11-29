// Included by drakan_input_glue.cpp. These PAL hooks only affect the OotF campaign HUD.
constexpr uint32_t kHudWeaponLookup = 0x49e2d0u, kHudBowLookupReturn = 0x3add8cu;
constexpr uint32_t kHudNumberDraw = 0x3ae5b8u, kHudOrbNumberReturn = 0x3ae300u;
constexpr uint32_t kFindBowQuiver = 0x49cac8u, kBowInternalAmmo = 0x14cu;
constexpr uint32_t kHudCountLocal = 0xa4u;
// The orb uses a positive count to choose its ammo icon and to draw the number. Reserve a value outside the
// number renderer's range for an empty quiver, and draw it as zero.
constexpr uint32_t kHudEmptyQuiver = 100000;
PS2Runtime::RecompiledFunction g_origHudWeaponLookup = nullptr, g_origHudNumberDraw = nullptr;

bool ootfBowHudActive() {
    return drakan_game::current() == drakan_game::Game::Ootf && !arenaWorldMode();
}

uint32_t hudQuiverCount(const uint8_t* ram, uint32_t inventory, uint32_t index) {
    using namespace gameui::addr;
    if (index > ctl::kSelShopStock)
        return 0;
    uint32_t offset = ctl::kSlots + index * ctl::kSlotStride;
    if (index == ctl::kSelSlot1A)
        offset = ctl::kSlot1A;
    else if (index == ctl::kSelShopStock)
        offset = ctl::kSlotShopStock;
    const uint32_t item = guest::readHeap32(ram, inventory + offset + slot::kItem);
    const uint32_t instance = guest::readHeap32(ram, item + actor::kInstance);
    const uint32_t data = guest::readHeap32(ram, instance + actor::kInstanceData);
    const uint32_t count = guest::readHeap32(ram, data + actor::kStackCount);
    return count < kHudEmptyQuiver ? count : 0;
}

void hookHudWeaponLookup(uint8_t* ram, R5900Context* c, PS2Runtime* rt) {
    const uint32_t holder = getRegU32(c, 4);
    const bool bowLookup = getRegU32(c, 31) == kHudBowLookupReturn;
    g_origHudWeaponLookup(ram, c, rt);
    const uint32_t bow = getRegU32(c, 2);
    if (!bowLookup || c->pc != kHudBowLookupReturn || !ootfBowHudActive() ||
        guest::readHeap32(ram, bow + kBowInternalAmmo) != 0xffffffffu)
        return;

    using namespace gameui::addr;
    const uint32_t inventory = getRegU32(c, 20) + player::kController; // HUD's s4 is the player
    const auto slot =
        drakan_guest::callImmediate(ram, *c, *rt, GuestCall(kFindBowQuiver).arg(holder).arg(inventory).arg(bow));
    if (!slot)
        return;

    // The HUD loads v0 + 0x14, then decodes and stores the count at sp + 0xa4. Feed that load from the HUD's own
    // count local so the renderer uses the selected quiver without changing the weapon or the inventory.
    const uint32_t count = hudQuiverCount(ram, inventory, *slot);
    const uint32_t countLocal = getRegU32(c, 29) + kHudCountLocal;
    guest::write32(ram, countLocal,
                   gameui::encodeValue(count ? count : kHudEmptyQuiver, guest::read32(ram, kDecodeKey)));
    SET_GPR_U32(c, 2, countLocal - actor::kQtyCur);
}

void hookHudNumberDraw(uint8_t* ram, R5900Context* c, PS2Runtime* rt) {
    if (c->pc == kHudNumberDraw && getRegU32(c, 31) == kHudOrbNumberReturn && getRegU32(c, 5) == kHudEmptyQuiver &&
        ootfBowHudActive())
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
}
