# Order of the Flame multiplayer

The installed campaign pack contains all ten arenas in their original rotation: four Air Only, three Ground Only and
three Master of the Dragon maps. The [previous arena audit](../2026-11-21/ootf-multiplayer-parity.md) records the original
spawn and pickup data. It also records the mounted starts, Soul Crystal control and dragon handoffs observed in
two-client play. The unclaimed dragon uses the port's own pursuit and breath logic. The original master server is retired.

The host can now choose two, three or four teams for a standard match and enable friendly fire. The server advertises
the choices with protocol v15 and applies them to weapon hits and Fire Summon. A team kill earns zero standard frags.
The protocol, match and arena tests check client team assignments, final team scores, and teammate damage with the
setting enabled and disabled.

In a hosted Relic match, the arena unlocked all ten spells in both builds. The test opened Spells by keyboard, dismissed
the native help and captured the page before selecting a spell row. The old build had only Fireball's name resident.
The new build requested and displayed all ten names. RAM dumps, logs and screenshots are in
`build/harness/mp-spells-before2` and `build/harness/mp-spells-after`.

All 13 arena previews were recaptured from the installed levels and visually inspected. Automatic preview runs now
skip the spell grant that produced the “Spells Unlocked” messages. The top edge of three pictures was cropped to remove
the native quick-slot hint. The builder kit and installed play folder contain the regenerated images, and the Order of
the Flame pack embeds its ten pictures without changing its save-compatibility build ID.
