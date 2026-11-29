# Death prompt spacing

Grimstone's death screen showed the second line of the Enter/Esc prompt spread into separate groups at the left,
centre, and right. The native font sends the words in separate draws. The existing shared map for a full-width
top banner covered only the first 64 rows of a 512-row frame, but the second line's glyph quads span rows 47–69.
Those words fell through to the normal HUD map, which picks an anchor for each cluster independently.

`hud::tutorialBand` now covers the upper sixth of the native frame. The existing band coverage and centre checks
still identify which draws share the banner's map. The second line follows the first line's origin, so native word
spacing survives HUD resizing. The renderer leaves the string table and input bindings alone.

The HUD policy test covers the observed glyph rows. Private game runs reproduced the old 3840 × 2160 layout and
showed two centred lines with the fix at 3840 × 2160 and 1920 × 1080 in English and 1280 × 720 in German.
Captures and reproduction recipes are in `build/deathtext/`.
