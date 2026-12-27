# AI AUTO DECORATOR

![AI AUTO DECORATOR neon cover](logo.svg)

A Geode mod for Geometry Dash 2.2091 (Android64). The project is evolving from vanilla-object decoration toward original, persistent custom editor objects with a coordinated neon visual identity.

## Current release

Version 0.6.5 is the latest installable Android64 build. It still uses vanilla decoration object IDs for its generated layers; it does **not** yet deliver fully original custom block objects. The new neon cover artwork is included in this repository as `logo.svg`.

## Next development target

- Create original block artwork with a layered cyan/magenta neon shell, beveled frame, central core and glow.
- Keep gameplay collision geometry independent from the visual artwork.
- Make generated objects persist after saving and reopening a level.
- Expand the in-editor STYLE / FEATURE panel and mobile-friendly controls.

## Important technical note

A visual overlay drawn only in the editor would disappear or fail to serialize correctly. Persistent custom objects require a compatible custom-object registration and save/load path. Until that is integrated and tested on Android64, the project must not claim that its blocks are fully custom or independent of vanilla object IDs.

## Build

Pushes to `main` trigger the Android64 GitHub Actions build. Use the installable `.geode` artifact from a successful workflow run.
