# Dragon multiplayer mode review

Before this change, the **Dragon's Duel** and **Dragon Master** cards in **Multiplayer > Host Game** both showed
**Coming**. With the converted Order of the Flame pack enabled, **Air Only** and **Master of the Dragon** in **Level
Group** already offered the arena rules. The host can use Deathmatch or Team Deathmatch with either group.

| Card | Arena rules | Maps in rotation order |
| --- | --- | --- |
| Dragon's Duel | Every player starts mounted. The server accepts mounted pose updates for Air Only arenas. Kills and time decide the match. | Grotto of Death, Alwarren of Death, Arena of Death, Nemesis |
| Dragon Master | Players start on foot. One neutral dragon attacks until a player claims the Soul Crystal. Killing the dragon or its owner transfers it to the killer. The crystal returns after the owner disconnects or reports an environmental death. Kills and time decide the match. | Island of Death, Rise to Power, Volcano of Death |

## Implementation

The cards select the same typed arena group that the keyboard and controller select through **Level Group**. A card
selects the first map in the group that supports the current scoring type. Both cards show **No compatible maps** when
the corresponding group is absent. [Host screen](../../../runtime/gameui/src/Multiplayer.cpp#L385)

The catalog and listen server use the same arena rule check. A Dragon Master group map needs a Soul Crystal pickup and
a red dragon launch pad. The selected group limits Next Map, map votes, and automatic rotation to matching maps in
`ootf_order`. [Server options](../../../ps2recomp/ps2xRuntime/src/lib/drakan_netplay.cpp#L423)

After the results timer rotates the map, the client returns to the title before launching the next arena. The client
resets its launch state when it receives the lobby event, including when the lobby and loading events arrive together.
[Match phase handling](../../../ps2recomp/ps2xRuntime/src/lib/drakan_netplay.cpp#L789)

The protocol carries the scoring type and map name. The join list, lobby, scoreboard, and results derive the dragon
mode label from the map. [Host and join bridge](../../../ps2recomp/ps2xRuntime/src/lib/drakan_settings_multiplayer.cpp)

## Verification

The baseline Host Game screen displayed both **Coming** cards and offered four **Air Only** maps and three **Master of
the Dragon** maps. The installed pack marked all seven for Deathmatch and Team Deathmatch. The feature build passed
`gameui_multiplayer_test`, `net_protocol_test`, `net_match_test`, `net_arena_test`, `net_modes_test`,
`net_results_modes_test`, and `net_map_vote_test`. The UI test checks both card clicks, the keyboard group picker, and
the Host Match action. It also covers absent and incompatible maps. Earlier two-client checks covered mounted starts
on all four air maps, the neutral dragon and Soul Crystal on Island of Death, and a dragon handoff on a lethal hit.
[Two-client evidence](../2026-11-22/ootf-parity-verification.md)

In the Windows build, a scripted UDP peer joined one match started from each card. Dragon's Duel advanced from
Alwarren of Death to Arena of Death. Dragon Master advanced from Rise to Power to Volcano of Death. The host and peer
reached Playing on all four maps. Each peer received only maps in its session's arena group as vote choices.
