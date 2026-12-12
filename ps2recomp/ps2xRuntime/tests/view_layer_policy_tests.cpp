// drakan_view_layer: the layer the view is drawn from when the follow camera's point has none (issue #6 item 1).
// The numbers are the Surdana spider cellar on the PAL disc: 4 is the room at the head of the stairs (layer 453),
// 5 the corridor below it, 195 the outdoor layer above both, which lists neither. Issue #37 adds the alchemist's
// shop in the same level: 272 the outdoor ground, 273 the lower hall, 276 the workroom and 277 the upper landing.
// 273 lists all of them; 272 lists 273 but neither 276 nor 277; 277 lists 273 and 276 but not 272.
#include "../src/lib/drakan_view_layer.h"
#include <cassert>
#include <iostream>

using namespace drakan_view_layer;

namespace {

Lookup lookup(int32_t oldLayer, int32_t native, int32_t actorLayer, bool nearActor, bool showsActor) {
    Lookup l;
    l.oldLayer = oldLayer;
    l.native = native;
    l.actorLayer = actorLayer;
    l.cameraNearActor = nearActor;
    l.nativeShowsActor = showsActor;
    return l;
}

FromActorResult from(int32_t layer, bool showsActor) {
    FromActorResult r;
    r.layer = layer;
    r.showsActor = showsActor;
    return r;
}

// Which layer lists which in the synthetic shop of issue #37 (only the links the tests need).
bool shopLists(int32_t a, int32_t b) {
    if (a == b)
        return true;
    switch (a) {
        case 272:
            return b == 273;
        case 273:
            return b == 272 || b == 276 || b == 277;
        case 276:
            return b == 272 || b == 273 || b == 277;
        case 277:
            return b == 273 || b == 276;
        default:
            return false;
    }
}

// One view update of the hook: the engine's lookup from the old view layer gave `native`, the lookup repeated from
// the actor's layer gives `fromActor`.
int32_t viewUpdate(int32_t oldLayer, int32_t native, int32_t actorLayer, int32_t fromActor) {
    Lookup l = lookup(oldLayer, native, actorLayer, true, native != kNoLayer && shopLists(native, actorLayer));
    const Action a = decide(l);
    return resolve(a, l, from(fromActor, fromActor != kNoLayer && shopLists(fromActor, actorLayer)));
}

} // namespace

int main() {
    // The reported fault, frame 1: the camera is carried 5 units past the east wall of the room; the lookup from
    // the room finds no listed layer there. The view is answered from Rynn's layer: nothing listed holds the point,
    // so it is her layer itself.
    {
        const Lookup l = lookup(4, kNoLayer, 4, true, false);
        assert(decide(l) == Action::FromActor);
        assert(resolve(Action::FromActor, l, from(kNoLayer, false)) == 4);
        // ...or the listed layer that does hold the point, when the lookup from her layer finds one.
        assert(resolve(Action::FromActor, l, from(5, true)) == 5);
    }
    // Frame 2 without the rule: the view has no layer, the search over all layers returns the outdoor layer 195,
    // which is unrelated to her layer. Refused the same way (a view that reaches -1 by any other path).
    {
        const Lookup l = lookup(kNoLayer, 195, 4, true, false);
        assert(decide(l) == Action::FromActor);
        assert(resolve(Action::FromActor, l, from(kNoLayer, false)) == 4);
    }
    // A search over all layers that ends in a layer that lists hers stands (a level start, a cut back to her).
    {
        const Lookup l = lookup(kNoLayer, 5, 4, true, true);
        assert(decide(l) == Action::Native);
        assert(resolve(Action::Native, l, from(kNoLayer, false)) == 5);
    }
    // Ordinary frames: the lookup finds a layer that lists hers; the engine's result stands.
    assert(decide(lookup(4, 5, 4, true, true)) == Action::Native);
    assert(decide(lookup(4, 4, 4, true, true)) == Action::Native);
    assert(decide(lookup(205, 259, 205, true, true)) == Action::Native);
    assert(decide(lookup(195, 195, 195, true, true)) == Action::Native);
    // Issue #37: a lookup from a known layer that finds a layer which does not list hers is answered from her layer
    // too (until 2026-12-10 that was left to the engine, and the view could walk away from her one listed step at a
    // time).
    {
        const Lookup l = lookup(11, 272, 11, true, false);
        assert(decide(l) == Action::FromActor);
        assert(resolve(Action::FromActor, l, from(272, false)) == 11); // her own lookup also leaves her: her layer
        assert(resolve(Action::FromActor, l, from(10, true)) == 10);   // a listed neighbour that shows her
    }
    // The alchemist's shop, Rynn outdoors on 272 and the camera pushed into the house at landing height. Without
    // the rule: 272 -> 273 (lower hall, lists 272: fine) -> 277 (the landing, does not list 272): her ground and she
    // are no longer drawn and the world update stops moving her, for as long as the camera point stays there.
    {
        int32_t view = 272;
        view = viewUpdate(view, 273, 272, 273);
        assert(view == 273);
        for (int i = 0; i < 8; ++i) { // the camera stays in the wall: every update finds the landing again
            view = viewUpdate(view, 277, 272, 273);
            assert(view == 273);
        }
    }
    // Rynn at the top of the stairs on the landing 277, the camera below the stair ramp: the view went 277 -> 273
    // -> 272 (the outdoor ground, which does not list the landing). Now the second step is answered from 277.
    {
        int32_t view = 277;
        view = viewUpdate(view, 273, 277, 273);
        assert(view == 273);
        view = viewUpdate(view, 272, 277, 273);
        assert(view == 273);
        view = viewUpdate(view, 272, 277, 272); // her own lookup reaches the outdoor ground too: her layer
        assert(view == 277);
    }
    // Rynn in the workroom 276 and the camera outside its wall below the terrace: 276 lists 272, but 272 does not
    // list 276. The symmetric test used until 2026-12-10 called these related and left the view outdoors.
    assert(decide(lookup(276, 272, 276, true, shopLists(272, 276))) == Action::FromActor);
    // The lower hall lists everyone in the house: a view there stands for any of them.
    for (int32_t actor : {272, 276, 277})
        assert(decide(lookup(277, 273, actor, true, shopLists(273, actor))) == Action::Native);
    // Rynn between layers for a tick (the engine's own handling at walls): the view keeps its layer instead of
    // starting the search over all layers; with a result, or with no old layer, the engine's result stands.
    {
        const Lookup l = lookup(4, kNoLayer, kNoLayer, true, false);
        assert(decide(l) == Action::KeepOld);
        assert(resolve(Action::KeepOld, l, from(kNoLayer, false)) == 4);
        assert(decide(lookup(4, 5, kNoLayer, true, false)) == Action::Native);
        assert(decide(lookup(kNoLayer, 195, kNoLayer, true, false)) == Action::Native);
        assert(decide(lookup(kNoLayer, kNoLayer, kNoLayer, true, false)) == Action::Native);
    }
    // A camera that is not following her (a placement in flight, a cut scene elsewhere, a level arrival): the
    // engine's handling in every case, also the ones answered above.
    assert(decide(lookup(4, kNoLayer, 4, false, false)) == Action::Native);
    assert(decide(lookup(kNoLayer, 195, 4, false, false)) == Action::Native);
    assert(decide(lookup(4, kNoLayer, kNoLayer, false, false)) == Action::Native);
    assert(resolve(Action::Native, lookup(4, kNoLayer, 4, false, false), from(5, true)) == kNoLayer);
    assert(decide(lookup(272, 277, 272, false, false)) == Action::Native);
    // Issue #50, Ravenshold. The camera turns into the cave during Mount. The mouth (564) lists the
    // cave (563), but the cave does not list the mouth. Waiting for the normal placement delay stalls Mount.
    {
        Settle s;
        const bool settling = s.update(true); // control just passed from Rynn to Arokh
        const bool following = followCamera(-89, 1196, -2066, settling, true, 564);
        assert(following);
        const Lookup mount = lookup(564, 563, 564, following, false);
        assert(decide(mount) == Action::FromActor);
        assert(resolve(decide(mount), mount, from(563, false)) == 564);
        assert(resolve(decide(mount), mount, from(564, true)) == 564);
        assert(decide(lookup(564, 563, 564, following, true)) == Action::Native);
        // On foot, scripted control and unfiled actors do not bypass the delay.
        assert(!followCamera(-89, 1196, -2066, settling, false, 564));
        assert(!followCamera(-89, 1196, -2066, settling, true, kNoLayer));
        // The landing camera can stall over the same boundary, beyond the normal on-foot range.
        assert(followCamera(0, 1265, -4220, settling, true, 564));
        assert(followCamera(0, 1265, -4220, false, true, 564));
        assert(!followCamera(0, 1265, -4220, false, false, 564));
        assert(!followCamera(0, 0, kDragonFollowRange + 1, false, true, 564));
    }
    // On-foot follow range: the camera 1500 units behind her is near (2200 with the travel lag); one
    // parked 3900 units off after a placement, Arokh's at 4400 and one 5000 units off are not.
    assert(nearActor(1200.0f, 400.0f, 800.0f));
    assert(nearActor(0.0f, 0.0f, kFollowRange));
    assert(nearActor(2100.0f, 300.0f, 600.0f));
    assert(!nearActor(3800.0f, 400.0f, 800.0f));
    assert(!nearActor(4300.0f, 900.0f, 0.0f));
    assert(!nearActor(3000.0f, 0.0f, 4000.0f));
    assert(!nearActor(0.0f, 20000.0f, 0.0f)); // straight above the cellar on the outdoor terrain
    // A placed actor: more than 2048 units between two view updates. Running (about 30 units a frame), a fall and
    // Arokh at full speed are far below it.
    assert(!teleported(30.0f, -80.0f, 20.0f));
    assert(!teleported(600.0f, 0.0f, 600.0f));
    assert(teleported(0.0f, 16000.0f, 0.0f)); // from the cellar onto the terrain above it
    assert(teleported(-190000.0f, 44000.0f, -199000.0f));
    // After a placement the rule stands aside for kSettleUpdates view updates, then acts again; a second placement
    // in that time starts the count again; a new level or a new controlled actor counts as a placement.
    {
        Settle s;
        assert(s.update(false)); // the first frames of a level
        for (int i = 0; i < kSettleUpdates; ++i)
            s.update(false);
        assert(!s.update(false));
        assert(s.update(true));
        for (int i = 0; i < kSettleUpdates - 2; ++i)
            assert(s.update(false));
        assert(s.update(true)); // placed again shortly before the end
        for (int i = 0; i < kSettleUpdates - 1; ++i)
            assert(s.update(false));
        assert(!s.update(false));
        assert(!s.update(false));
    }
    std::cout << "view_layer_policy_tests: ok\n";
    return 0;
}
