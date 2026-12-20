#pragma once
#include <SDL3/SDL.h>
#include <cstdint>
#include <string>
#include <vector>

namespace chaotix::editor {

struct ChunkPlacement {
    uint8_t chunk = 0;
    int x = 0;
    int y = 0;
    bool flip_x = false;
    bool flip_y = false;
};

class LevelEditor {
public:
    bool open(const std::string& user_data_dir);
    void close();
    bool active() const { return active_; }
    void draw(SDL_Renderer* renderer, int width, int height);
    void key(SDL_Keycode key);
    void pointer_down(float x, float y);
    void pointer_move(float x, float y);
    void pointer_up();
    bool save(std::string* error = nullptr);
    bool undo();

private:
    struct Snapshot { std::vector<ChunkPlacement> chunks; };
    void checkpoint();
    bool canvas_cell(float x, float y, int& gx, int& gy) const;
    void place_chunk(int gx, int gy);
    int chunk_at(int gx, int gy) const;
    void flip_selected(bool horizontal);
    std::string project_path() const;

    bool active_ = false;
    bool dragging_ = false;
    bool dirty_ = false;
    bool pending_flip_x_ = false;
    bool pending_flip_y_ = false;
    int selected_ = -1;
    int selected_chunk_ = 0;
    int grid_w_ = 32;
    int grid_h_ = 18;
    float view_width_ = 0;
    float view_x_ = 0;
    float view_y_ = 0;
    float cell_ = 24;
    std::string root_;
    std::string project_name_ = "untitled";
    std::vector<ChunkPlacement> chunks_;
    std::vector<Snapshot> undo_;
};

} // namespace chaotix::editor
