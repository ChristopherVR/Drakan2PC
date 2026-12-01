# Rift Crystal trial fire damage

The fire beside the quicksave is a trap with separate objects for the visible particles and for contact damage.
Detector 1082 activates both. The PC `Flame` class uses the `Tall Damager` model (0.3 × 0.8 × 0.3 level units)
for its contact volume and specifies 3,000 HP/s. The converter preserved the damage setting and trigger links
but chose a model-less particle template, leaving the visible fire without a usable damage volume.

The converter now preserves `Tall Damager` for this class. In the original pack, a centered walk across the
active doorway flame (object 1079) left Rynn at 85/100 HP. With the regenerated pack, the same walk from a copy of
the quicksave killed her and showed the reload prompt. She still had 85/100 HP before touching the trap.

The local pack update carries only the changed class record and its model. The save build (`493b53de681b8791`)
and revision (9) are the same.
