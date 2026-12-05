# Ambient occlusion options

Issue [#35](https://github.com/ChristopherVR/Drakan2PC/issues/35) requests selectable SSAO and HBAO. Both use the world camera and depth buffer at the end of the world pass, before guest HUD drawing. The Direct3D 11 depth cache needs to create shader-readable targets even when ambient occlusion is the only active world effect.

The synthetic renderer test uses two depth planes and an overlapping HUD sprite. On Direct3D 11 and WebGPU via Vulkan, both modes darkened the contact and preserved the open surface and HUD colors.
