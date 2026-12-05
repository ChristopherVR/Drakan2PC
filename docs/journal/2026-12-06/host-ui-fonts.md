# Host UI font selection

Issue [#35](https://github.com/ChristopherVR/Drakan2PC/issues/35) requests a typeface shared by the game and host UI. The Game bitmap option uses font 96 from `INTERFCE.TXD` and the character map from the pack supplying its active override. The Custom TrueType option loads the `[general] ui_font_path` file at startup and supports switching to and from that face during play.

The Surdana pause screen was captured with the built-in, stock game bitmap, and Consolas TrueType faces in the same session. The reporter's translation pack was unavailable. The mod tests check that the winning atlas carries its own Cyrillic mapping, while the menu test verifies the mapped glyph is baked into the ImGui atlas.
