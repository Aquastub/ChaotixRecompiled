#include "runtime/level_document.h"

#include "test_framework.h"

using namespace chaotix::level_document;

TEST(LevelDocument, ResizingPreservesOverlapAndInitializesNewCells) {
    Plane plane;
    plane.width = 2;
    plane.height = 2;
    plane.chunks.push_back(Chunk{});
    plane.layout = {0, 0, 0, 0};
    CHECK(resize_layout(plane, 3, 2));
    CHECK_EQ(plane.width, 3u);
    CHECK_EQ(plane.height, 2u);
    CHECK_EQ(plane.layout.size(), size_t(6));
    CHECK_EQ(plane.layout[0], 0u);
    CHECK_EQ(plane.layout[3], 0u);
    CHECK(!resize_layout(plane, 0, 2));
}

TEST(LevelDocument, SupportsChunkIndicesBeyondLegacyByteRange) {
    Plane plane;
    plane.blocks.push_back(Block{});
    plane.chunks.resize(257);
    CHECK(!set_layout_chunk(plane, 0, 0, 256));
    CHECK(resize_layout(plane, 1, 1));
    CHECK(set_layout_chunk(plane, 0, 0, 256));
    CHECK_EQ(plane.layout[0], 256u);
    ChunkCell cell;
    cell.block = 0;
    cell.solidity_path0 = 3;
    CHECK(set_chunk_block(plane, 256, 63, cell));
    CHECK_EQ(plane.chunks[256].cells[63].solidity_path0, 3);
}

TEST(LevelDocument, CollisionAndCheckpointCollectionsAreDynamic) {
    LevelDocument doc;
    CollisionShape shape;
    shape.heights.fill(16);
    CHECK_EQ(append_collision_shape(doc, shape), 1u);
    CHECK(add_checkpoint(doc, {10, 128, 256}));
    CHECK(!add_checkpoint(doc, {10, 300, 400}));
    CHECK_EQ(doc.checkpoints.size(), size_t(1));
}

TEST(LevelDocument, ValidatesReferencesAndRejectsInvalidPixels) {
    LevelDocument doc;
    doc.tiles.push_back(Tile{});
    Plane& plane = doc.planes[0];
    CHECK(resize_layout(plane, 1, 1));
    plane.blocks.push_back(Block{});
    plane.chunks.push_back(Chunk{});
    CHECK(set_layout_chunk(plane, 0, 0, 0));
    CHECK(set_chunk_block(plane, 0, 0, ChunkCell{}));
    CHECK(validate(doc));
    plane.layout[0] = 7;
    CHECK(!validate(doc));
    plane.layout[0] = 0;
    Tile tile;
    tile.pixels[0] = 16;
    CHECK_EQ(append_tile(doc, tile), UINT32_MAX);
}
