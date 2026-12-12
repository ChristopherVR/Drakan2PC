#pragma once
// Which terrain layer the view is drawn from when the follow camera's point has none (issue #6 item 1, the Surdana
// spider cellar: "Rynn gets completely stuck and the entire rendering bugs out").
//
// The engine keeps a view layer (PAL 0x4dade4) and updates it every frame with the cell lookup from that layer at a
// point 32 units behind the camera; the lookup only searches the layers the old one lists as visible. A camera point
// behind a wall of an interior lies over none of them: the result is -1, the next frame searches all layers and
// finds the outdoor layer above the interior, which does not list the interior back. From then on the outdoor world
// is drawn from below and the player, whose layer is no longer among the visible ones, stops being moved. The PC
// camera reaches such points far more often than the PS2 pad camera: the mouse turns Rynn at once and the camera
// follow carries the camera round her on an arc, through the corner of a room.
//
// Rule (view only; nothing here moves an actor): while the camera point is near the controlled actor, the view must
// be drawn from a layer whose `visible` list holds her layer. A lookup that finds no layer, or that finds a layer
// which does not list hers, is answered from her layer instead: the lookup is repeated from her layer, and when that
// finds nothing that lists her either, the view uses her layer itself. A camera far from her (a cut scene elsewhere,
// a camera in flight) keeps the engine's handling, and so does every frame for a while after she was placed rather
// than moved (Settle below).
//
// The second half is issue #37 (the Surdana alchemist's shop). The lists of a house's layers are not symmetric: the
// lower hall (273) lists the upper landing (277), the workroom (276) and the outdoor ground (272), but the outdoor
// ground lists neither the landing nor the workroom, and the landing does not list the outdoor ground. A camera point
// in a wall or below the stair ramp moves the view one listed step at a time (landing -> lower hall -> outdoor
// ground) and ends in a layer that is valid but does not list Rynn's. Then the landing floor is not drawn (the grass
// below the house shows through), Rynn is not drawn (only her shadow is) and the world update, which runs from the
// view layer's list, stops moving her. From the outdoor ground the lookup cannot find the landing again, so this
// lasts until the camera point happens to cross the lower hall's rectangle.
#include <cstdint>

namespace drakan_view_layer {

constexpr int32_t kNoLayer = -1;
// On foot the follow camera sits about 1500 units behind Rynn and trails by up to 600 more while she runs.
constexpr float kFollowRange = 2560.0f;
// In Ravenshold Arokh's camera sits about 2400 units away on the ground and 4406 during landing. Allow some follow
// lag but leave distant cameras to the engine. Only a live dragon follow camera can use the wider range.
constexpr float kDragonFollowRange = 5120.0f;

inline bool nearActor(float dx, float dy, float dz, float range = kFollowRange) {
    return dx * dx + dy * dy + dz * dz <= range * range;
}

// A controlled actor that moved further than this between two view updates was not walking, flying or falling: it
// was placed (a script teleport, a play-test placement, a level arrival, a mount). For kSettleUpdates view updates
// after that, and after a change of the controlled actor, the on-foot rule stands aside. A mounted
// camera can already be following Arokh while the mount or landing animation is running (issue #50).
constexpr float kTeleportStep = 2048.0f;
constexpr int kSettleUpdates = 600;

inline bool teleported(float dx, float dy, float dz) {
    return dx * dx + dy * dy + dz * dz > kTeleportStep * kTeleportStep;
}

// Counts the view updates since the controlled actor was last placed or replaced.
struct Settle {
    int left = kSettleUpdates; // nothing is known about the first frames of a level either

    // Once per view update. Returns true during the on-foot placement delay.
    bool update(bool placedOrReplaced) {
        if (placedOrReplaced)
            left = kSettleUpdates;
        else if (left > 0)
            --left;
        return left > 0;
    }
};

// The actor must have a valid layer before bypassing the placement delay. Otherwise keep the existing
// between-layers handling, including the delay for a load or a teleport.
inline bool followCamera(float dx, float dy, float dz, bool settling, bool dragonGameplay, int32_t actorLayer) {
    if (dragonGameplay && actorLayer != kNoLayer)
        return nearActor(dx, dy, dz, kDragonFollowRange);
    return !settling && nearActor(dx, dy, dz);
}

enum class Action {
    Native,    // the engine's result stands
    FromActor, // repeat the lookup from the controlled actor's layer; nothing there either: her layer itself
    KeepOld,   // the view keeps the layer it had
};

struct Lookup {
    int32_t oldLayer = kNoLayer;   // the view layer the lookup started from (-1: a search over all layers)
    int32_t native = kNoLayer;     // what the engine's lookup returned
    int32_t actorLayer = kNoLayer; // the controlled actor's layer (-1: none, or no controlled actor)
    bool cameraNearActor = false;  // nearActor(camera point - actor position)
    bool nativeShowsActor = false; // native is the actor's layer or lists it as visible
};

// The repeated lookup from the actor's layer, for FromActor.
struct FromActorResult {
    int32_t layer = kNoLayer;
    bool showsActor = false; // the layer is the actor's or lists it
};

inline Action decide(const Lookup& l) {
    if (!l.cameraNearActor)
        return Action::Native;
    if (l.actorLayer == kNoLayer) {
        // She is between layers for a tick (the engine's own wall handling): do not let the view start a search
        // over all layers on that tick.
        return l.native == kNoLayer && l.oldLayer != kNoLayer ? Action::KeepOld : Action::Native;
    }
    if (l.native == kNoLayer || !l.nativeShowsActor)
        return Action::FromActor;
    return Action::Native;
}

// The view layer after `action`. fromActor is the lookup repeated from the actor's layer (only used by FromActor);
// a result that does not list her either is not taken.
inline int32_t resolve(Action action, const Lookup& l, FromActorResult fromActor) {
    switch (action) {
        case Action::FromActor:
            return fromActor.layer != kNoLayer && fromActor.showsActor ? fromActor.layer : l.actorLayer;
        case Action::KeepOld:
            return l.oldLayer;
        case Action::Native:
            break;
    }
    return l.native;
}

} // namespace drakan_view_layer
