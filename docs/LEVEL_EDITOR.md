# Integrated Level Editor (first implementation)

The editor is opened from the title/front-end menu with **LEVEL EDITOR**. It is an SDL3 overlay and stores projects under the user's application data directory:

`Mods/LevelEditor/untitled.chaotixlevel`

## Current tools

- Select an existing marker.
- Place a start marker, ring, spring, enemy, platform, or generic marker.
- Drag to paint repeated objects.
- Undo the most recent edit (toolbar or Ctrl+Z).
- Save (toolbar or Ctrl+S); the last saved project is loaded again when the editor opens.
- Delete/backspace removes the selected object.
- Tab cycles tools; Escape closes the editor.

## Data safety and current boundary

Projects are sidecar layout documents. They never patch the supplied ROM, generated C++, or original game assets. The grid is an editor canvas, **not yet the game's native tile/collision coordinate system**. Consequently this first implementation is a layout-prototype and does not yet inject objects into a playable stage or offer in-editor playtest. The next engineering step is to map the game's zone/act data and object handlers to a documented, versioned project schema, then add a runtime preview/import bridge.

The file format is plain text and versioned:

```
CHAOTIX_LEVEL 1
name=untitled
grid=32,18
objects=2
0,4,8
1,7,8
```

Object kinds are numeric: 0 start, 1 ring, 2 spring, 3 enemy, 4 platform, 5 marker.
