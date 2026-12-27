# AI AUTO DECORATOR

A Geode mod for Geometry Dash 2.2091. The Android64 alpha adds configurable procedural decoration to selected solid blocks in the level editor.

## Alpha 0.5.0

- Adds compact `AUTO DECORATE` and `SETTINGS` buttons side by side in the editor toolbar.
- `SETTINGS` displays the active configuration and explains where to edit it in Geode's mod settings.
- Adds configurable style hint, Automatic Style, Auto Colorize Blocks, Low Detail Mode and Maximum Blocks Per Run.
- Automatic Style cycles coordinated palettes across selected blocks; manual mode uses the chosen style hint.
- Auto Colorize Blocks recolors selected solid blocks and adds layered decoration pieces.
- Raises the default per-run cap from 80 to 250, configurable up to 5,000. Large selections can be slow on mobile and should be tested in stages.
- Generated decoration objects are no-touch; the original block geometry and gameplay collision shapes are not intentionally changed.

## Important limitations

This is a procedural graphics alpha, not a connected generative-AI service. Style selection uses preset palettes and procedural motifs, not bespoke AI-generated geometry. Only selected solid blocks are supported. Spikes, triggers, backgrounds and other object types are not decorated yet. Please test on a copy of a level first; verify colors, performance and undo behavior in the editor before using the result in a published level.

## Build

Pushes to `main` trigger the Android64 GitHub Actions build. Download the `AI-AUTO-DECORATOR-ALPHA` artifact from the latest successful workflow run and install the included `.geode` file with Geode.
