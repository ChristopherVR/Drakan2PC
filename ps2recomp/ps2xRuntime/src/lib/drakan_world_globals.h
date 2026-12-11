#pragma once

#include "drakan_region.h"
#include "world/Reader.h"

namespace drakan_region {

inline world::Globals translatedWorldGlobals() {
    world::Globals g;
    g.contextPtr = guestAddress(g.contextPtr);
    g.handleVtable = guestAddress(g.handleVtable);
    g.hpKey = guestAddress(g.hpKey);
    g.playerStats = guestAddress(g.playerStats);
    return g;
}

inline const world::Globals& worldGlobals() {
    static const auto globals = translatedWorldGlobals();
    return globals;
}

} // namespace drakan_region
