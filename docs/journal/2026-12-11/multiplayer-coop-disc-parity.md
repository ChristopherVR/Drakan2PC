# Campaign co-op across PAL and USA discs

The USA runtime installs campaign co-op after the regional lifecycle and peer session hooks. Both profiles resolve
the game's message dispatcher from the live context and use their own chest component, open, gold generation and
random-number generator addresses. Posted engine messages carry their payload on the guest dispatcher's stack for
the duration of the native call. The PAL implementation used an address in the idle speech buffer for that payload.

On Windows, the two-instance transition replay opened a co-op session on each disc. The guest was refused an exit
attempt, followed the host after the latter took the exit, and saw the host's replica move again in the destination.
Every instance exited cleanly. The paired harness runs are `{pal,usa}-parity-campaign-coop-transition`.

The chest replay relocated copies of the respective native Slot 33 saves near the same Surdana chest. The harness
now releases its positioning step when the renderer produces `pre.png`. The old log marker varied with the capture
path. The guest opened the chest, the host opened its copy and sent the loot, and the guest reproduced the exact set
of pickup keys for its match. PAL matched six keys and USA matched eight. The runs are
`{pal,usa}-parity-coop-chest-timed`. All four processes quit cleanly.

The first USA fight found two remaining PAL assumptions. Attacker recognition used fixed player weapon-holder offsets.
The guest damage method also took its amount from a word in PAL's idle speech buffer. Attacker recognition now reads
the regional holder layout. Co-op and PvP post player damage through the guest scheduler with the amount on the
dispatcher's stack. The PAL fight passed all harness checks, including a guest hit claim and the resulting creature
death. USA reproduced the creature deaths and the guest's HP stepped from 100 to 50 as it took damage from host
enemies. The USA fixture did not land the guest hit needed to check its claim path. These runs are
`{pal,usa}-parity-coop-fight-regional`.

A follow-up USA replay started each peer on its own side of the encounter with both weapons already equipped.
The guest sent two claims from right-hand contacts and the host applied both to the same creature. The guest also
took host-enemy damage and received creature deaths. Both processes quit cleanly. The run is
`usa-parity-coop-offhand-claim`.

In `usa-coop-left-window`, the guest landed two left-hand hits against the creature with key `e9fa4287`. Each
claim carried 7 damage, the host applied both claims, and both processes quit cleanly on Windows. On native Linux
PAL, `pal-linux-coop-fight` sent and applied several 7-damage left-hand claims against the creature with key
`b8c48910`. The host quit through its script. The software-rendered guest reached its run deadline after the host
had applied those claims. In `usa-linux-coop-offhand-final`, the guest's left hand produced seven-damage claims for
`f9758554` and `08f0c821`, which the host applied. The follow-up `pal-linux-coop-offhand-final` applied a matching left-hand claim for
`49a1c465`. Both clients quit through their scripts in each follow-up.

In `{pal,usa}-coop-chest-late-join`, each host sent an open door and an open chest to a late guest. The guests
opened the matching native door and chest and received the host's loot seed. All four processes quit cleanly.
The nearby guests in `{pal,usa}-coop-chest-late-near` also spawned the host's chest loot. These replays use the
Windows command-line session switches.

In `{pal,usa}-win-active-migration`, guest Bravo was receiving creatures before Alpha quit.
The dedicated server then transferred authority to Bravo, which made all 137 keyed creatures real and continued
sending creature state. Both clients exited cleanly on each disc.

In `{pal,usa}-win-coop-roster`, Alpha selected Male Villager (`0xee7`) and Bravo selected Capn Serris (`0x1798`). The other client
spawned each named player and mapped its actual movement to the selected body's clips, including `0x58643` for
Alpha and `0x58543` for Bravo on both discs. Both clients quit cleanly in each Windows session.

On native Linux USA, **New Game → Co-op → Host Game → Begin Game** opened the campaign lobby and connected the
local player to a Surdana session. The run used the Modern title and no matchmaking environment switches.
In `usa-native-coop-join-live`, a guest connected to a local dedicated server through **Join Game**, reached Surdana
through the original intro and quit cleanly. The replay sent controller buttons to advance the intro.

In `{pal,usa}-win-native-campaign-coop`, two Windows clients hosted or joined through **New Game → Co-op** and reached
Surdana. Each guest matched all 137 of the host's creatures, and both runs passed the 17 menu and gameplay checks.
The PAL clients reached their scripted exits. The USA follow-up `usa-win-native-campaign-coop-final` allowed time for
the full intro and also verified clean exits for both clients.

In `{pal,usa}-win-coop-door-native-placement`, both peers emitted an open event for the Town Door with stable key
`bf8f29cd` after the guest keyed the level. The guest stayed about 4,600 units away, and its native door state changed
from closed to open after the host moved toward the door. Catch-up had named door `a6a7c59c` on both discs.
All four players exited cleanly.

In `usa-win-native-menu-ranged`, the Windows host selected the custom ranged map and the guest joined through the
LAN list. The host equipped the stock Short Wood Bow and landed a native arrow hit for 5 base damage. The guest
received the corresponding 40 scaled damage. The guest hit with native spell projectiles and both clients reported
JoinRynn winning 5–0 at the frag limit before clean exits. The replay used controlled target placement and an 8×
damage multiplier. The menu harness still expected Surdana Meadow, so its custom map-name assertion failed.
In `pal-linux-arena-ranged-grounded`, the host picked up, equipped and fired the same native bow, and the server
credited an arrow kill. The follow-up `pal-linux-arena-ranged-adopt` again replicated arrow damage and credited
an arrow kill, with clean exits.

The freshly built PAL Windows client passed all 14 menu checks in `pal-win-native-menu-ranged`. The guest landed
five native spell hits, the host received the resulting deaths and both clients reported the same 5–0 frag-limit
result before clean exits. The host equipped and fired the native bow during this run. The accepted PAL arrow hits
are in the separate native Linux replays.

In `pal-win-native-coop-dragon-clean` and `usa-win-native-coop-dragon-flight`, two players started mounted in
Ravenshold on each disc. The host climbed and flew while the guest hovered. Each peer created its partner's
dragon and rider. The native rider links stayed intact and both clients exited cleanly. The PAL replay gave
the host extra time to let the guest exit first.
