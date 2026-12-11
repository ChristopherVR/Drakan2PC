# Mounted breath on PAL and USA

The Windows Ravenshold replays began in playable mounted control with the same fireball and flame-stream
resources selected. Both snapshots had zero active breath projectiles before input, two fireballs during
the primary attack, and one fireball plus one flame stream during the alternate attack. Both runs exited
through the script. Each dragon knew one breath type, so the wheel input could only retain the selection.

The native attack dispatcher on both discs checks the same rider state word before calling the mounted
controller. The rider registry reference and mounted flag also match. The stale-attack correction now
runs at the shared gameplay input boundary using each disc's engine context. The stock Ravenshold runs
started with the rider's attack flag clear. A saved stale attack state and the imported campaign's
stand-in breath repair still need paired replay evidence.
