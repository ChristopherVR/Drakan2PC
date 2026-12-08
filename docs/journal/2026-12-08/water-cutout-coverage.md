# Modern water cutout coverage

The screen-space coverage rays treated a hit on any reconstructed water triangle
as proof that water was drawn there. They did not account for the original GS
alpha test, so the ray pass could shade dry pixels behind the transparent part of
a water-scope quad.

Coverage now excludes rejected alpha-tested hits when the relevant alpha is
available. The reconstructed triangle retains colour coverage when the GS writes
colour on a failed test (`FB_ONLY` or `RGB_ONLY`). For surviving hits, the strongest
vertex opacity still wins: a faint sheen does not replace the main water layer.

The DXR and WebGPU regression draws a synthetic half-cutout above a known water
surface. The former shaders changed a dry-bank pixel, while the protected result
keeps its original RGBA. The other half remains visibly shaded and keeps its
original alpha. A surface-builder test covers all four alpha-failure actions.
The specific camera and save from issue #47 were not reproduced.
