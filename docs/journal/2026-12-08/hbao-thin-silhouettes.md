# Ambient occlusion at thin silhouettes

In a 1536 × 1536 world pass, a two-pixel-wide foreground surface above a
farther plane came out at RGB 130 instead of 180 with HBAO. It received
occlusion from geometry behind it. The two neighbouring depth fits both failed,
but the shader still chose one and treated that discontinuity as a steep slope.

Both AO shaders now omit a directional slope when neither side extrapolates
back to the centre pixel within the existing depth tolerance. The remaining axis
and centre depth still define the local plane. Supported fits, the AO reach, and
the strength of intentional contact shadows are unchanged.

The synthetic room checks an unoccluded foreground edge, a distant flat area,
and the other AO tests still check grazing floors, wall-floor contacts, and
untouched HUD colour. No reporter save was opened; the reported camera angles
and in-game wall banding in #46 were not reproduced by this fixture.

The follow-up puts the same foreground surface beside a depth gap. When the
other side had no depth, the shader still accepted the only available fit
without checking that it belonged to the centre surface. That turned four
pixels from RGB 180 to 131, on both D3D11 and Vulkan through WebGPU. Both shaders
now apply the same extrapolation check to each available side, keeping all four
pixels at RGB 180. A continuous sloping surface next to the gap still provides a
valid inward fit, and real wall-floor contact continues to darken.
