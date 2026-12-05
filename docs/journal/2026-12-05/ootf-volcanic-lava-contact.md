# Coffin-room lava contact and character shadow

The harness quickloaded a private copy of the 7:35 pm Order of the Flame save in Volcanic slot 33 (`618C97147A7B`). Rynn loaded at the invisible bridge entrance, walked back past the Death Mage coffin, and stepped off the rock lip into the adjacent lava. She settled at `(89052, 117369, 51210)` around 9.2 seconds into the trace and stayed at 100 HP through 18 seconds. A second walk reached the same floor with a one-point loss during landing and stayed at 99 HP for the remaining nine seconds. Both runs used ordinary input and left the live card alone.

The pool uses the source Lava FX texture (`0x1002e`), whose material specifies 25 HP/s. The installed floor layers 1019 and 1069 both resolve to Proc Textures tile `0x486a`. Its material 55 is Patchy Snow in the native ODB and specifies zero damage.

The black armed silhouette beside Rynn disappeared in the second replay with the native character projector disabled. The shadow matched her held weapon, and the nearby RAM registry showed no living NPC in the tested pool. The closest NPC-related record was the Death Mage animation waypoint (placed object 1467), which had no live model or HP. The original area also has the coffin and two moving lids.

The D3D11 screenshots are 960 × 540. In 72 stationary captures from each run the lava texture moved without large frame-to-frame changes in the sampled bare surface patch. The strong local changes around the extra silhouette subsided with native character projection off. The captures do not establish the source of any intermittent whole-frame flicker at the player's display resolution.

A newer slot 33 appeared during the replay and loaded beside the Rune Blade sanctum switch. The direct walk toward the nearest lava cells from that save ended at the enclosing rock wall. The pool contact result is from the earlier coffin-area save.

Evidence is under `build/harness/live-drive/volcanic-lava-slot33-contact`, `volcanic-lava-slot33-shadow-off`, and `volcanic-lava-slot33-sanctum-entry`. The matched screenshots are in `build/harness/volcanic-lava-check/shadow-comparison.png`.

## Damage and shadow fixes

The converter copies the source damage into a new Proc Textures floor material and assigns it to converted tile `0x486a`. The installed pack used only the changed tile header and the generated material entries. It retained the existing level data and save revision.

An installed Direct3D 11 replay loaded the same `618C97147A7B` quicksave. Rynn stayed at 100 HP along the rock route. The harness recorded a damage rate of 24.95 HP/s between 95 and 5 HP and death about four seconds after contact. This run used ordinary movement and took damage normally.

Setting the lava depth bias to zero still produced detached blade fragments. The native shadow direction stayed vertical throughout the settled movement sweep. GS logs identify the receiver draw as a depth-tested overlay of the 128 × 128 character mask. The renderer now filters this mask over the projected screen-pixel footprint and treats the outside of the mask as transparent. The change applies to the native character overlay in both hardware renderers and leaves the projection and depth test in place.

Two 100-frame camera and movement sweeps used the same coffin-room save at 960 × 540. The installed replay retained the body and blade silhouette, with a softer edge on the lava. The median number of pixels that changed by more than 48 red-channel values between consecutive samples in the shadow region fell from 1,334 to 681. The sweep used brief harness placement for repeatable camera views and harness invulnerability for the visual comparison. Ray shadows and the native projector were active in the installed replay.

The installed runs are `build/harness/live-drive/volcanic-lava-installed-damage` and `build/harness/live-drive/volcanic-lava-installed-shadow`. The image comparison is `build/harness/volcanic-lava-check/filtered-shadow-comparison.jpg`. The larger window replay (`volcanic-lava-installed-shadow-4k`, 3818 × 2032 client area) also retained the filtered silhouette with ray shadows enabled.
