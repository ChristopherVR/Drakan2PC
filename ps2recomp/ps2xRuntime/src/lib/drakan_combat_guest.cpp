#include "drakan_combat_guest.h"

#include "drakan_region.h"
#include "input/GuestInterface.h"
#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"
#include "runtime/guest_access.h"

namespace drakan_combat_guest {
namespace {

constexpr uint32_t kFrameSize = 0x30, kDamageOffset = 0x20, kReturnOffset = 0x24;
uint32_t g_dispatch = 0, g_finish = 0, g_method = 0;

void dispatch(uint8_t* rdram, R5900Context* context, PS2Runtime*) {
    const uint32_t sp = getRegU32(context, 29) - kFrameSize;
    // The native call receives a pointer to the damage word. Keep it on the dispatcher stack until return.
    guest::write32(rdram, sp + kDamageOffset, getRegU32(context, 5));
    guest::write32(rdram, sp + kReturnOffset, getRegU32(context, 31));
    SET_GPR_U32(context, 5, sp + kDamageOffset);
    SET_GPR_U32(context, 6, 0);
    SET_GPR_U32(context, 7, 0);
    SET_GPR_U32(context, 8, 0);
    SET_GPR_U32(context, 9, 1);
    SET_GPR_U32(context, 29, sp);
    SET_GPR_U32(context, 31, g_finish);
    context->pc = g_method;
}

void finish(uint8_t* rdram, R5900Context* context, PS2Runtime*) {
    const uint32_t sp = getRegU32(context, 29);
    const uint32_t ra = guest::read32(rdram, sp + kReturnOffset);
    SET_GPR_U32(context, 29, sp + kFrameSize);
    SET_GPR_U32(context, 31, ra);
    context->pc = ra;
}

} // namespace

bool installPlayerDamage(PS2Runtime& runtime) {
    g_method = drakan_region::guestAddress(kPlayerDamage);
    if (!g_method || !runtime.hasFunction(g_method))
        return false;
    for (uint32_t address = 0x100500u; address < 0x100600u && !g_finish; address += 4) {
        if (runtime.hasFunction(address))
            continue;
        if (!g_dispatch && runtime.registerFunction(address, &dispatch))
            g_dispatch = address;
        else if (g_dispatch && runtime.registerFunction(address, &finish))
            g_finish = address;
    }
    return g_dispatch && g_finish;
}

bool postPlayerDamage(drakan_input::IGuest& guest, uint32_t playerData, uint32_t damage) {
    return playerData && g_finish && !guest.postBusy() &&
           guest.post(drakan_input::GuestCall(g_dispatch).arg(playerData).arg(damage));
}

} // namespace drakan_combat_guest
