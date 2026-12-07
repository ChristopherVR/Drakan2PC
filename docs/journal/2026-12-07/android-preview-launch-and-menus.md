# Android preview launch and menus

The private APK now contains the supplied PAL disc as a stored asset. The native ISO reader seeks inside the APK using a 64-bit file offset. The public builder kit still takes the player's disc on the build PC. It produces a private APK without a second ISO import on the phone.

ADB installed the 3.74 GB APK over the existing Galaxy S25 Ultra install with the same signing key. The bundled ISO matched the source byte for byte, and the game opened 1,195 disc entries from `assets/game.iso`.

Both campaign covers and descriptions appeared on the phone. Tapping a campaign changed the preview while the current campaign stayed marked Playing. Play opened Order of the Flame, and Switch Campaigns returned to the picker and switched back to The Ancients' Gates. The Vulkan path reads bundled covers through Android's asset manager before decoding them from memory.

The Controls tab showed touch guidance and supported controller options. I toggled L3 crouches off and restored it to on. The settings schema and campaign picker regression tests passed on Windows.

In Options, a vertical swipe starting on VSync scrolled Display without toggling it. A horizontal swipe moved from Display to Audio. A slider drag exposed an early configuration read that cached `//drakan.ini`. The runtime now waits for the app's private directory before loading and caching persisted settings. A rebuilt APK accepted a voice volume drag and a tap to restore the original value.

The launcher now prepares the optional campaign and starts the game automatically. The Android SDK source and launcher check passed. The desktop HD pack was too large to add to the APK, so the builder staged it separately for transfer to the app's external files directory. The phone disconnected during the transfer, before the direct-launch APK and HD textures could be checked together on the device.
