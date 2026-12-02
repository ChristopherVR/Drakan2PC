# Fullscreen render scale for issue #31

The reporter described jerky input and rendering in maximized and borderless windows in both campaigns. A smaller
window ran smoothly, and reducing upscaling helped. The issue contains no settings or renderer log.
[GitHub issue #31](https://github.com/ChristopherVR/Drakan2PC/issues/31)

The old Auto policy used the longer side of the fitted picture once the GS used its 512×512 display. At 3840×2160,
it selected 6× for a 4:3 picture and 8× for a 16:9 picture. Every scale change recreates the scaled render targets.
A single scale applies to both axes, so matching the width of the widescreen picture also raised the internal
height to 4096 pixels.

A screening run in Surdana reproduced the load on an RTX 5080 at 3840×2160 with Direct3D 11, VSync on and DLSS off.
The late gameplay samples showed about 23–25 completed world frames per second at Auto 8× and 50–55 at fixed 5×.
The Direct3D timestamp queries also showed less time in the lighting guide passes at 5×. Each setting ran once on
a shared GPU, so these rates describe the reproduction conditions. Measurements are under
`build/harness/issue31-play-d2-fullscreen` and `build/harness/issue31-play-d2-scale5`.

Auto now rounds the fitted picture height up to the next multiple of 512 pixels, with the existing 1×–8× bounds.
The 4:3 menu and 16:9 world both select 5× when the visible height is 2160. This reduces the square target from
4096×4096 to 2560×2560. The explicit scale choices remain available for more horizontal detail. With DLSS Super
Resolution, Auto at 4K can use the target-sized resolve because its target is narrower than the window.

## Verification

The installed build in `dist/DrakanPC` was checked with Drakan 2 and Order of the Flame, both on Direct3D 11.
The local build fell back to Direct3D 11 when Order of the Flame requested WebGPU.
Both started windowed at 1280×960 and 2× with Settings open. The live window-mode setting selected 5× at
3840×2160, restoring the window returned to 2×, and Windows maximize selected 5× at 3840×2054. A fixed 3×
selection survived a second switch to borderless, and switching back to Auto selected 5×. Both runs captured
the presented window in each mode and exited cleanly. Logs and captures are under `build/issue31/verify-*`.

Gameplay runs in Surdana and Ruined Village each kept Auto at 5× from startup through the move into gameplay.
Both presented a 3840×2160 gameplay screenshot and exited cleanly. The last two-second samples were 56
world frames per second in Surdana and 60 in Ruined Village. These were smoke runs on the shared machine.
Logs and screenshots are under `build/harness/issue31-fixed-*-gameplay`.

The six targeted CTest cases passed, covering the settings schema, menu, host bridge pacing and upscaler sizing.

## Windows CI follow-up

The Windows runtime job could not compile `native_display_commit_test` because it still passed the removed
native display and minimize arguments to the Auto policy and called the removed `native512Display` helper.
The updated test checks that the 4:3 menu and 16:9 world share 5× at 4K without reapplying render settings,
while a letterboxed 21:9 picture queues 4× at the next frame boundary. It also checks that minimizing preserves
the active scale and that fixed scale settings survive a resize. The Windows target built locally and the
`native_display_commit` CTest case passed.
