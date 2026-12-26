# Level Editor Phase 2: expanded document model

This is the first implementation foundation for the second step of issue
[#229](https://github.com/Aquastub/ChaotixRecompiled/issues/229). It is
separate from the v0.22.0 editor's legacy level-mod model.

## Why a second model

The v1 level-mod format mirrors the original game's data layout: byte-sized
layout entries, at most 256 chunks, 10-bit block references, shared collision
tables, and object records constrained by the game's respawn table. Those
limits remain useful for compatibility, but must not define what the editor
can represent internally.

The new header, src/runtime/level_document.h, defines an editor-owned model.
Its layout uses 32-bit chunk references and explicit width and height; chunks
refer to blocks through 32-bit indices; blocks refer to tiles and per-path
collision shapes; objects and checkpoints use dynamic collections. A document
also carries a player start position.

## Current foundation

The header currently provides:

- bounded layout resizing that preserves overlapping old cells;
- layout painting using 32-bit chunk indices;
- append operations for tiles, blocks, chunks and collision shapes;
- block painting inside a chunk, with independent solidity for both paths;
- object and checkpoint insertion;
- whole-document validation of dimensions, references, pixel values,
  collision heights, object types and resource limits.

The model uses 8x8 4-bit indexed tiles, 2x2-tile blocks, 8x8-block chunks,
and 16 samples per custom collision profile. These are editor-side logical
units; a later renderer/exporter translates them into the game's native
representation where that is possible.

## Deliberate compatibility boundary

This commit does not change the original runtime loader, the existing
LEVEL_MODS.md v1 format, or the current in-game editor. It does not claim
that larger levels, custom tiles, custom collision, or custom checkpoints
are playable yet.

A later integration step must provide:

1. a versioned serializer and parser for the expanded document;
2. conversion of v1 level mods into this model without losing data;
3. explicit runtime allocation and rendering for expanded layouts;
4. safe handling of custom tiles and collision in rendering and physics;
5. a tested compatibility path for original-sized levels;
6. an explicit fallback or refusal when a document uses a feature the
   original game runtime cannot represent.

Increasing a vector's size does not increase the original game's work RAM.
Runtime integration must never write beyond the game's allocated level data
or overwrite adjacent work RAM.

## Resource limits

The first model uses hard caps to avoid unbounded allocations: dimensions are
at most 4096 chunks per side, a layout is at most 16 million cells, and each
major resource collection has an explicit cap. These are validation limits,
not promises that every target device can comfortably render the maximum.
The editor should expose a practical project-size budget and memory estimate
before loading large projects.
