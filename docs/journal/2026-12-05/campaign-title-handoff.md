# Campaign title handoff

The campaign chooser used a quarter-second art hold and a one-second speculative backdrop override. A slow game thread, image decoder, or renderer could outlast either timer. The Modern menu could also display the previous campaign's state while the choice was still queued.

The chooser now covers the screen until the game thread acknowledges the selection and the renderer composes a title frame for its backdrop revision. Campaigns with unavailable artwork use black. The title watchdog leaves the host in charge during the handoff.

Windows Direct3D 11 verification used one logical processor and captured the transition into Order of the Flame in the Modern menu at 16:9 and the Original menu at 4:3. The Modern run also switched back to The Ancients' Gates. In the capture series after the Order of the Flame choice, the covered frames gave way to the selected campaign's backdrop and the configured menu. The Modern menu stayed covered for about 1.3 seconds in that run. `gameui_saveload_test`, `title_backdrop`, and `hud_page` passed.
