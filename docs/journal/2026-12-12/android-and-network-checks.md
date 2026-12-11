# Android, multiplayer and installation checks

## Android

Both NDK builds compiled the runtime and launcher and linked the Vulkan renderer check.
The packaging smoke test used small synthetic ARM64 and x86-64 libraries and a placeholder file.
Both APKs passed signature and alignment verification and contained the matching ELF architecture.
A launcher-only USA APK displayed its missing-disc message on the Android 15 x86-64 emulator
at 2400 × 1080 and 1920 × 1200 with larger text. A native geometry probe checked the touch
rectangles for overlap and clipping at six heights and seven aspect ratios.

The launcher limits settings and campaign metadata reads, checks available space before copying
the optional campaign, and preserves the previous file until the new copy is complete.
The native input pump yields after 64 polls. Menu taps reserve both press and release in a queue
of 32 edges. The APK still reads the uncompressed ISO by file descriptor.

These checks do not measure frame times, peak RAM, sustained thermal performance or campaign
progress on x86-64 hardware. The existing ARM64 gameplay results are in the disc region matrix.

## Co-op and arena

The shared UDP transport already limits datagram size, receive work per tick, outstanding reliable
packets and peer counts. Its 2,048 waiting messages could hold 2.5 MiB of full-sized payload per
peer. The new 512 KiB byte limit complements the count limit and releases the accounting as messages
enter the send window. A stalled receiver test covers orderly disconnect when that limit is reached.
Snapshot creation reserves the current player count once. The 12 network tests and both disc tests
passed on Windows, including localhost UDP, co-op, arena, lobby and loopback.

Session traffic and lobby passwords are still plaintext. Use trusted peers over a LAN or private VPN.
This review covered resource management and the existing trust model. It does not certify public hosting.

## Website

Chrome rendered all 19 installation steps at 360, 768 and 1440 CSS pixels without horizontal overflow.
The build illustration title ended at x=886 inside its 960-unit view box.
