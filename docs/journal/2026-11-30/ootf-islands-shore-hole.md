# See-through rock near the Islands shore

The Order of the Flame Islands manual Slot 1 shows a triangle of sky through the rock ahead of Arokh. The saved view is near (453410, 57904, 670936). The gap is also visible after turning away and back in a replay on a copied card.

The rays through the gap intersect cell (227, 323) in the terrain grid. The PC source stores its first rock triangle in floor layer 143 and its second in water layer 151. The triangles share a texture, diagonal and UVs. The second triangle's vertices all have the normal vertex kind and exactly match the corresponding floor vertices. The converted floor has the second-triangle hole bit set. The PS2 water pass cannot draw the missing face as rock.

The converter restores a dry triangle to the floor when there is a unique matching complementary half with the same geometry and texture mapping. It removes the rock ref from the water layer and links the floor from views that listed the water layer. The normal terrain conversion then draws the entire tile with its original geometry. The source layers are preserved in memory for callers. `pc.test.ts` checks the solid tile, the nearby water texture and the inherited viewing link.

Both runs loaded a copy of Slot 1 and used the D3D11 renderer at 1280 × 720. The patched run showed solid rock where the original showed sky. The same crop contained 2,204 sky-coloured pixels before the change and zero after it. The regenerated level's floor cell has both triangles enabled. The staged update replaces the Islands level and its splat textures while retaining every other entry from the installed pack. The save compatibility ID and revision are unchanged. Captures and the private replay card are under `build/review/islands-cave/`.
