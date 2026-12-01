# Islands lava in the Mystic Key trial

The lava in this room is separate from the Rift Crystal flame emitters. Switches 3830 and 3707 lower two
mechanisms, 6054 and 6055. Both mechanisms draw the same `lavamech` mesh, whose source texture (Tropical
Common 5458) names a material with 666 HP/s damage. The mechanism itself has no impact damage.

The converted model texture had material 0, so Rynn could stand and walk on the lava at full health. The
converter now gives the texture a native damage material in the host ODB using the source damage,
landability and density. The contact material rides with the mesh as the switches move it.

In an on-foot replay, the original pack let Rynn walk across the upper sheet at 100 HP. The patched
pack dropped her to 65 HP on contact, then killed her. In a second replay she stayed at 100 HP on the
ledge while the first switch lowered the upper sheet, then died on the exposed lower sheet. The local
update keeps the existing save build and revision; the Islands save hash is unchanged.
