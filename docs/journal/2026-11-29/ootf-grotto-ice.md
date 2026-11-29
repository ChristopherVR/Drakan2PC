# Order of the Flame Grotto ice floors

Slot 1 opens inside the ice tunnel at grid cell (157, 120). A sheet of ice hung above the passage, and another cut
across the floor. The game drew the sheets through the PS2 water pass, which uses one height for a whole layer.

The PC level has four type-2 ice layers at indices 10, 18, 22, and 26. Each paints translucent texture 5002
over an invisible floor with the same vertices. The texture carries 4-bit alpha with values up to 85 of 255.
The old converter replaced it with Blue Snow and split layer 18 into pools, which discarded its sloping cells.

`restoreGrottoIceFloors` transfers the ice paint onto the paired collision floors. The floors keep their heights,
diagonals, and collision holes. The old ice layers retain their indices for visibility links and have no triangles.
`TerrainTextureBuilder` blends the original ice pixels over snow tile 16 to make an opaque terrain tile.

The installed pack update changed the Grotto level and its distant terrain textures and added the baked tile to
PROCTEES. The pack kept build `493b53de681b8791` and save revision 6. A replay of slot 1 from the play folder showed
the ice following the slopes, with shadows on the floor. The original save matched the replay copy byte for byte.
The formats suite passed all 860 tests. Captures and the original pack are under `build/grotto-ice/`.

## General detection

`TerrainTextureBuilder` now identifies decorative overlays by their source data. A candidate has ordinary ground
materials on every painted triangle, no water vertex types, and one invisible collision floor with the same grid
and heights. The converter keeps the collision floor's diagonals and holes. A translucent tile is blended with the
opaque tile on the closest visible floor below it. If the material, pairing, or underlay is ambiguous, the layer
stays on the existing conversion path.

The converter checked 23 original levels and found the same four overlays in Grotto. The other 505 type-2 layers
were unchanged before standard water conversion. Grotto's eight revised layers matched the installed repair's heights,
flags, and visibility lists. The baked texture matched byte for byte. Synthetic fixtures also cover opaque overlays,
multiple underlays, genuine water and lava, mixed materials, water vertices, and missing data.
