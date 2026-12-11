// Native per-vertex model lighting. Addresses below use PAL as the profile key.
//
// The model relight routine 0x186260 lights the vertices of a model with smooth normals in a loop at 0x1870a0: for
// every vertex it decodes the packed normal (three signed bytes through 0x151bc8), adds the ambient colour and every
// light of the model's light set (directional and point lights, diffuse and, when the object asks for it, the specular
// term), clamps the sum and packs it with the object's alpha into the vertex colour word. In the Order of the Flame
// levels it is the largest single cost of the game thread (about 40 % of its samples in the Rift Crystal corridor).
//
// The loop starts right after the call to 0x185a00 at 0x187048, which returns the normals; a zero result makes the
// routine skip the loop and go on with the same tail (0x18705c is the same code as 0x1879cc). The hook on 0x185a00 runs
// the original, does the loop natively and returns zero to that one caller. Every floating-point operation goes
// through the runtime's PS2 FPU helpers in the guest's order, so the colours are the same bits as the recompiled loop.
//
//   [video] native_vertex_lighting (env DRAKAN_NATIVE_VERTEX_LIGHTING), 1 = on (default), 0 = the recompiled loop.
//   DRAKAN_NATIVE_VERTEX_LIGHTING_VERIFY=1 runs both: the native loop into a buffer, then the guest loop, and compares
//   every colour word after 0x186260 returns (reported every 5 s; a mismatch is also listed with its inputs).
#pragma once

class PS2Runtime;

namespace drakan_vertex_lighting {

void install(PS2Runtime& runtime);

} // namespace drakan_vertex_lighting
