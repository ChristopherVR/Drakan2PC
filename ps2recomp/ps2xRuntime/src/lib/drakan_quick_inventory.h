// EE-thread-only bridge for the blocking Quick Inventory command.
// Native pad dispatch may yield; RecompGuest's synchronous nested calls cannot.
#pragma once
#include "input/QuickSlots.h"
#include <bitset>
#include <cstdint>

namespace drakan_input {
class QuickInventoryBridge {
public:
    template <class Guest, class Call, class Log>
    bool intercept(Guest& g, const Call& call, uint32_t invokeCallback, bool enabled, Log log) {
        if (call.addr != invokeCallback || call.integers().size() < 5 ||
            call.integerRegisters()[1] != quickslot::kCmdQuickInventory)
            return false;
        const unsigned source = call.integerRegisters()[2] & 0x1ffu;
        if (!enabled) {
            reset();
            return true;
        }
        if (!call.integerRegisters()[3]) {
            held_.reset(source);
            if (!held_.any())
                mask_ = 0;
            return true;
        }
        // The live keymap accounts for the user's controller scheme. The pad
        // dispatch table holds 17 {action, button mask, ...} records.
        const uint32_t device = call.integerRegisters()[0];
        for (unsigned n = 0; n < quickslot::kPadTableCount; ++n) {
            const uint32_t record = device + quickslot::kPadTable + n * quickslot::kPadTableStride;
            const uint32_t action = g.read32(record);
            const uint32_t mask = g.read32(record + 4);
            if (action >= 512 || !mask || mask > 0xffffu || (mask & (mask - 1)))
                continue;
            if (g.read16(device + quickslot::kKeymap + action * 2) != quickslot::kCmdQuickInventory)
                continue;
            device_ = device;
            action_ = action;
            mask_ = static_cast<uint16_t>(mask);
            held_.set(source);
            return true;
        }
        // Never fall back to the unsafe synchronous path when this scheme has
        // no native Quick Inventory binding. A later fresh press can retry.
        reset();
        log("[quick-inventory] command suppressed: no native pad binding for 0x403a\n");
        return true;
    }

    template <class Guest>
    uint16_t buttons(Guest& g, bool enabled) {
        if (!enabled ||
            (mask_ && g.read16(device_ + quickslot::kKeymap + action_ * 2) != quickslot::kCmdQuickInventory))
            reset();
        return held_.any() ? mask_ : 0;
    }
    void reset() {
        held_.reset();
        mask_ = 0;
    }

private:
    std::bitset<512> held_;
    uint32_t device_ = 0, action_ = 0;
    uint16_t mask_ = 0;
};
} // namespace drakan_input

bool drakanInterceptQuickInventoryCommand(drakan_input::IGuest& guest, const drakan_input::GuestCall& call);
uint16_t drakanQuickInventoryCommandButtons(drakan_input::IGuest& guest, bool gameplay = true);
void drakanApplyQuickInventoryPad(uint8_t pad[32], uint16_t commandButtons);
