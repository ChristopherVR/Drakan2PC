// Model detail options: characters keep their detailed model further out and objects are drawn further out than the
// PS2 budgets allowed ([video] lod_distance / draw_distance, env DRAKAN_LOD_DISTANCE / DRAKAN_DRAW_DISTANCE).
//
// How: four guest functions are wrapped and see changed numbers for the length of the call; no code and no model data
// is changed, and nothing outside those calls (saves, physics, collision, hit detection, the scene capture) sees a
// changed value.
//   * 0x102c90, the LOD selector of skinned models (a0 = skeleton controller, a1 = model resource, f12 = squared camera
//     distance), and 0x18b760, the near / far model switch of static objects (f12 = the same distance): f12 is divided
//     by factor^2. A character whose lower LOD draws from other texture sheets than its full model never reaches that
//     LOD while the option is on (the rule is read from the resident model: per LOD, the material indices of its
//     polygons).
//   * 0x18ba28, the draw-distance test of an object (a0 = object), and 0x189b38, its render method (the distance fade
//     of the draw call reads the same field): the object's draw distance at +0xf8 is multiplied by the factor for the
//     call and put back afterwards. The level's view distance still caps it inside the guest code. With the taper
//     on, large props (own distance at or beyond the cap) keep their own distance and the rest stop at the cap.
//     Weapons, usable items and power-ups use at least 4x their own draw distance and bypass the taper.
//     Sprite animations (engine class 0x10001: smoke, breath trail puffs, explosion cards) whose distance comes from
//     their card's size are drawn out to 70,000 units (or the nearer view distance) at any factor, so a breath trail is
//     seen along its path (world::model_detail::effectDrawDistance; env DRAKAN_EFFECT_DRAW_DISTANCE=0 turns it off).
// The distance rules in runtime/world/include/world/ModelDetail.h are tested by world_model_detail_test.
// PAL only (the addresses are PAL values; other disc profiles never install it).
#pragma once

#include <cstdint>

class PS2Runtime;

namespace drakan_model_detail {

// Installs the hooks when the disc profile has PAL addresses and the functions exist. Safe to call more than once.
void install(PS2Runtime& runtime);
// True when the hooks are installed (the settings page greys the options out otherwise).
bool available();

// Live settings (any thread). Factors are clamped to 1 .. 8 (LOD) and 1 .. 4 (general draw distance).
void configure(float lodFactor, float drawFactor);
// [video] draw_distance_taper (env DRAKAN_DRAW_DISTANCE_TAPER): the draw distance factor extends an object at most to
// 70,000 units (env DRAKAN_DRAW_DISTANCE_TAPER_CAP), and objects with a larger own distance keep theirs
// (world::model_detail::taperedDrawDistance). On by default; off = the factor applies to every object.
void configureTaper(bool on);
bool taper();
float lodFactor();
float drawFactor();

} // namespace drakan_model_detail
