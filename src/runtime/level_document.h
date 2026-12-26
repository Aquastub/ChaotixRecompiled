// Expanded, editor-owned level document model (Level Editor Phase 2).
// This model deliberately does not mirror the original game's fixed-width
// level structures. Conversion to/from legacy level mods belongs at the
// serialization/runtime boundary, not in the editor's editing operations.
#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace chaotix::level_document {
inline constexpr uint32_t kFormatVersion = 2;
inline constexpr uint32_t kMaxDimension = 4096;
inline constexpr uint64_t kMaxLayoutCells = 16u * 1024u * 1024u;
inline constexpr uint32_t kMaxTiles = 1u << 20;
inline constexpr uint32_t kMaxBlocks = 1u << 20;
inline constexpr uint32_t kMaxChunks = 1u << 20;
inline constexpr uint32_t kMaxObjects = 1u << 20;
inline constexpr uint32_t kMaxCollisionShapes = 1u << 16;
inline constexpr size_t kTilePixels = 8 * 8;
inline constexpr size_t kChunkCells = 8 * 8;

struct Tile { std::array<uint8_t, kTilePixels> pixels{}; };
struct BlockTile {
    uint32_t tile = 0;
    bool flip_x = false, flip_y = false;
    uint8_t palette = 0;
    bool priority = false;
};
struct Block {
    std::array<BlockTile, 4> tiles{};
    std::array<uint32_t, 2> collision_shape{};
};
struct ChunkCell {
    uint32_t block = 0;
    bool flip_x = false, flip_y = false;
    uint8_t solidity_path0 = 0, solidity_path1 = 0;
};
struct Chunk { std::array<ChunkCell, kChunkCells> cells{}; };
struct Plane {
    uint32_t width = 0, height = 0;
    std::vector<uint32_t> layout;
    std::vector<Chunk> chunks;
    std::vector<Block> blocks;
};
struct CollisionShape {
    std::array<uint8_t, 16> heights{};
    int16_t angle = 0;
};
struct Object { uint32_t type = 0; int32_t x = 0, y = 0; uint32_t parameter = 0; };
struct Checkpoint { uint32_t id = 0; int32_t x = 0, y = 0; };
struct LevelDocument {
    uint32_t format_version = kFormatVersion;
    std::string name;
    std::array<Plane, 2> planes;
    std::vector<Tile> tiles;
    std::vector<CollisionShape> collision_shapes{CollisionShape{}};
    std::vector<Object> objects;
    int32_t start_x = 0, start_y = 0;
    std::vector<Checkpoint> checkpoints;
};

inline bool resize_layout(Plane& plane, uint32_t width, uint32_t height, std::string* error = nullptr) {
    auto fail = [&](const char* message) { if (error) *error = message; return false; };
    if (!width || !height || width > kMaxDimension || height > kMaxDimension)
        return fail("layout dimensions are outside the supported range");
    const uint64_t count = uint64_t(width) * height;
    if (count > kMaxLayoutCells) return fail("layout exceeds the cell limit");
    std::vector<uint32_t> layout(size_t(count), 0);
    const uint32_t copy_width = std::min(width, plane.width);
    const uint32_t copy_height = std::min(height, plane.height);
    for (uint32_t y = 0; y < copy_height; ++y)
        for (uint32_t x = 0; x < copy_width; ++x) {
            const size_t old_index = size_t(y) * plane.width + x;
            const size_t new_index = size_t(y) * width + x;
            if (old_index < plane.layout.size()) layout[new_index] = plane.layout[old_index];
        }
    plane.width = width; plane.height = height; plane.layout = std::move(layout);
    return true;
}
inline bool set_layout_chunk(Plane& plane, uint32_t x, uint32_t y, uint32_t chunk) {
    if (x >= plane.width || y >= plane.height || chunk >= plane.chunks.size()) return false;
    const size_t index = size_t(y) * plane.width + x;
    if (index >= plane.layout.size()) return false;
    plane.layout[index] = chunk; return true;
}
inline uint32_t append_tile(LevelDocument& doc, const Tile& tile) {
    if (doc.tiles.size() >= kMaxTiles) return UINT32_MAX;
    for (uint8_t pixel : tile.pixels) if (pixel > 15) return UINT32_MAX;
    doc.tiles.push_back(tile); return uint32_t(doc.tiles.size() - 1);
}
inline uint32_t append_block(Plane& plane, const Block& block) {
    if (plane.blocks.size() >= kMaxBlocks) return UINT32_MAX;
    plane.blocks.push_back(block); return uint32_t(plane.blocks.size() - 1);
}
inline uint32_t append_chunk(Plane& plane, const Chunk& chunk) {
    if (plane.chunks.size() >= kMaxChunks) return UINT32_MAX;
    plane.chunks.push_back(chunk); return uint32_t(plane.chunks.size() - 1);
}
inline bool set_chunk_block(Plane& plane, uint32_t chunk_index, uint32_t cell_index, const ChunkCell& cell) {
    if (chunk_index >= plane.chunks.size() || cell_index >= kChunkCells ||
        cell.block >= plane.blocks.size() || cell.solidity_path0 > 3 || cell.solidity_path1 > 3) return false;
    plane.chunks[chunk_index].cells[cell_index] = cell; return true;
}
inline uint32_t append_collision_shape(LevelDocument& doc, const CollisionShape& shape) {
    if (doc.collision_shapes.size() >= kMaxCollisionShapes) return UINT32_MAX;
    for (uint8_t height : shape.heights) if (height > 16) return UINT32_MAX;
    doc.collision_shapes.push_back(shape); return uint32_t(doc.collision_shapes.size() - 1);
}
inline bool add_object(LevelDocument& doc, const Object& object) {
    if (doc.objects.size() >= kMaxObjects || object.type == 0 || object.type > 0x320 ||
        object.type % 4 != 0 || object.x < 0 || object.y < 0) return false;
    doc.objects.push_back(object); return true;
}
inline bool add_checkpoint(LevelDocument& doc, const Checkpoint& checkpoint) {
    if (doc.checkpoints.size() >= kMaxObjects || checkpoint.x < 0 || checkpoint.y < 0) return false;
    if (std::any_of(doc.checkpoints.begin(), doc.checkpoints.end(),
                    [&](const Checkpoint& c) { return c.id == checkpoint.id; })) return false;
    doc.checkpoints.push_back(checkpoint); return true;
}
inline bool validate(const LevelDocument& doc, std::string* error = nullptr) {
    auto fail = [&](const std::string& message) { if (error) *error = message; return false; };
    if (doc.format_version != kFormatVersion) return fail("unsupported level document version");
    if (doc.tiles.size() > kMaxTiles || doc.objects.size() > kMaxObjects ||
        doc.collision_shapes.empty() || doc.collision_shapes.size() > kMaxCollisionShapes)
        return fail("a resource collection exceeds its limit");
    for (const Tile& tile : doc.tiles)
        for (uint8_t pixel : tile.pixels)
            if (pixel > 15) return fail("tile contains a pixel outside the 4-bit palette range");
    for (const CollisionShape& shape : doc.collision_shapes)
        for (uint8_t height : shape.heights)
            if (height > 16) return fail("collision height is outside 0..16");
    for (size_t p = 0; p < doc.planes.size(); ++p) {
        const Plane& plane = doc.planes[p];
        if (plane.width == 0 && plane.height == 0 && plane.layout.empty() &&
            plane.chunks.empty() && plane.blocks.empty()) continue;
        if (!plane.width || !plane.height || plane.width > kMaxDimension || plane.height > kMaxDimension ||
            uint64_t(plane.width) * plane.height > kMaxLayoutCells ||
            plane.layout.size() != size_t(plane.width) * plane.height)
            return fail("plane " + std::to_string(p) + " has invalid layout dimensions");
        if (plane.chunks.size() > kMaxChunks || plane.blocks.size() > kMaxBlocks)
            return fail("plane " + std::to_string(p) + " exceeds chunk or block limits");
        for (uint32_t chunk : plane.layout)
            if (chunk >= plane.chunks.size()) return fail("layout references a missing chunk");
        for (const Chunk& chunk : plane.chunks)
            for (const ChunkCell& cell : chunk.cells)
                if (cell.block >= plane.blocks.size() || cell.solidity_path0 > 3 || cell.solidity_path1 > 3)
                    return fail("chunk references an invalid block or solidity value");
        for (const Block& block : plane.blocks) {
            for (const BlockTile& tile : block.tiles)
                if (tile.tile >= doc.tiles.size() || tile.palette > 3)
                    return fail("block references an invalid tile or palette");
            for (uint32_t shape : block.collision_shape)
                if (shape >= doc.collision_shapes.size()) return fail("block references a missing collision shape");
        }
    }
    for (const Object& object : doc.objects)
        if (!object.type || object.type > 0x320 || object.type % 4 || object.x < 0 || object.y < 0)
            return fail("object has an unsupported type or negative position");
    for (const Checkpoint& checkpoint : doc.checkpoints)
        if (checkpoint.x < 0 || checkpoint.y < 0) return fail("checkpoint has a negative position");
    if (doc.start_x < 0 || doc.start_y < 0) return fail("start position is negative");
    return true;
}
} // namespace chaotix::level_document
