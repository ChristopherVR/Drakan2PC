# Magic Arrows in the Alwarren quicksave

Order of the Flame quicksave slot 33 had 10 Magic Arrows in inventory cell 19. The original build showed the
quantity with a blank image in both inventory grids and a blank detail preview in Modern. The adjacent stack
of 20 arrows drew normally in both grids.

The save resolves Magic Arrows to class 17264 in `RESOURES.ODB`. The class uses imported model 7017.
`fixOotfInventoryModels` now assigns StandardQuiver (5276) to that class and model pair in the Order of the Flame
pack. It uses the same fallback as Ice Arrows. The loader changes the model reference and retains the ammo
class and projectile link. The `mod_test` fixture checks the full class record after installation.

An F8 load of the same quicksave in the rebuilt game showed the quiver in the grid and detail preview on both
the Modern and Original screens. The selected stack showed 10 arrows and 15 damage. Both builds used the
same level pack. Recipes, captures, and logs are under `build/review/magic-arrows/`.
