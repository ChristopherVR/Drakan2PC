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
