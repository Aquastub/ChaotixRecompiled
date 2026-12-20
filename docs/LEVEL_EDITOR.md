# Integrated Chunk Level Editor

Open **LEVEL EDITOR** from the title/front-end menu. Projects are stored in the user data directory:

`Mods/LevelEditor/untitled.chaotixlevel`

## Building with chunks

The editor is chunk-first: the canvas is made from reusable 8x6-cell pieces. Choose a chunk from the toolbar, then tap/click an empty area to place it. Drag across empty areas to place more copies. Tapping a placed chunk selects it.

Included starter chunk shapes are Flat, Ramp Up, Platform, Hill, and Ramp Down. These are editor placeholder geometry patterns; they are not yet extracted from the original game's art or collision data.

- **CHUNK** cycles the chunk palette (Tab also works).
- **FLIP X** mirrors the selected chunk left-to-right. With no chunk selected, it sets the orientation for the next placement.
- **FLIP Y** mirrors the selected chunk top-to-bottom (upside down). With no chunk selected, it sets the orientation for the next placement.
- **UNDO** or Ctrl+Z reverses the last edit.
- **SAVE** or Ctrl+S saves the project.
- Delete/Backspace removes the selected chunk.
- Escape closes the editor.

Chunk placement, chunk type and both flip flags are saved in the version 2 project format. Each placement stores its own transform, so flipping one copy does not change the others.

## Current integration boundary

The chunk canvas is a modular level-layout prototype. It is not yet connected to Chaotix's native zone tilemaps, collision definitions, or runtime object data, and it cannot yet launch a playable custom stage. The next step is to map these chunk patterns to the game's actual stage format and add an in-game preview/playtest bridge. No ROM or original game asset is modified by saving an editor project.
