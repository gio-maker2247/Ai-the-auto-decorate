# AI AUTO DECORATOR

A Geode mod for Geometry Dash 2.2091. The first Android64 alpha adds procedural decoration objects to selected solid blocks in the level editor.

## Alpha 0.4.0

- Adds a large, clearly labeled `AUTO DECORATE` button directly in the editor playback toolbar, beside tools such as Layout Generator.
- Works only on the current selection.
- Shows `NO OBJECTS FOUND` when the selection is empty.
- Builds a layered procedural motif around selected solid blocks: outline frame, center diamond, shine, small gear accent and inset frame in High Detail Mode.
- Low Detail Mode uses fewer layers for a lighter result.
- Style keywords select palette presets for Cyberpunk/Neon, Anime/Fate, Fantasy/Legendary, Minecraft, Fire and Ice.
- Generated objects are decoration/no-touch objects; the original selected blocks are not modified.
- A run is still capped at 80 selected solid blocks in this alpha.

## Important limitations

This is a procedural graphics alpha, not a connected generative-AI service. The style field selects preset palette channels and procedural motifs; it does not yet understand arbitrary art directions or generate bespoke geometry. Only solid blocks are supported in this first alpha. Spikes, triggers, backgrounds and other object types are not decorated yet.

Please test on a copy of a level first and verify the result in the editor before using it in a published level.

## Build

Pushes to `main` trigger the Android64 GitHub Actions build. Download the `AI-AUTO-DECORATOR-Android64` artifact from the latest successful workflow run and install the included `.geode` file with Geode.


The current alpha is intentionally limited to a simple procedural block treatment. The custom mod cover/icon is not included in this build yet.
