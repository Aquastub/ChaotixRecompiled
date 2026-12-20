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
- **CAPTURE** snapshots a running regular stage's VDP VRAM, registers, CRAM, VSRAM, and 68K work RAM into a local `.chxsnap` file under `Mods/LevelEditor/Captures/`. It is a diagnostic source capture for reverse-engineering native stage chunks; it does not modify the game.
- **SAVE** or Ctrl+S saves the project.
- Delete/Backspace removes the selected chunk.
- Escape closes the editor.

Chunk placement, chunk type and both flip flags are saved in the version 2 project format. Each placement stores its own transform, so flipping one copy does not change the others.

## Native stage capture and integration boundary

The editor can now capture the live machine state while a regular stage is running (game mode `0x18`). The capture is local to the user's data directory and contains a small text header followed by raw VDP VRAM, VDP registers, CRAM, VSRAM, and 68K work RAM. The header records zone, level, frame, and the VDP plane-table register values. Captures are not committed to the repository and do not contain the ROM image.

This is the first reverse-engineering bridge: it gives us the actual runtime tile and map data for the user's own ROM instead of guessing from placeholder art. The next step is to decode the captured plane name tables and their tile patterns into reusable visual chunks, then separately trace the game's collision and object structures. The current editor still does not write custom data into a playable stage; collision, object placement, and runtime stage injection remain unimplemented.
