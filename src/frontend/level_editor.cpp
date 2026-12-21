#include "frontend/level_editor.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace chaotix::editor {
namespace {

constexpr int kChunkWidth = 8;
constexpr int kChunkHeight = 6;
constexpr std::array<std::array<const char*, kChunkHeight>, 5> kChunkArt{{
    {{"........", "........", "........", "########", "########", "########"}},
    {{"........", "........", "....####", "...#####", "..######", "########"}},
    {{"........", "........", "########", "........", "........", "........"}},
    {{"........", "....##..", "...####.", "..######", ".########", "########"}},
    {{"##......", "###.....", "####....", "#####...", "######..", "########"}}
}};
constexpr std::array<const char*, 5> kChunkNames{{
    "FLAT", "RAMP UP", "PLATFORM", "HILL", "RAMP DOWN"
}};
constexpr std::array<SDL_Color, 5> kChunkColours{{
    {91, 164, 213, 255}, {104, 190, 133, 255}, {222, 180, 82, 255},
    {175, 132, 210, 255}, {210, 132, 112, 255}
}};
constexpr SDL_Color ink{13, 17, 28, 245};
constexpr SDL_Color panel{24, 30, 46, 250};
constexpr SDL_Color grid{58, 70, 96, 255};
constexpr SDL_Color accent{255, 218, 72, 255};

void rect(SDL_Renderer* r, float x, float y, float w, float h, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_FRect q{x, y, w, h};
    SDL_RenderFillRect(r, &q);
}
void rule(SDL_Renderer* r, float x, float y, float X, float Y) {
    SDL_SetRenderDrawColor(r, grid.r, grid.g, grid.b, grid.a);
    SDL_RenderLine(r, x, y, X, Y);
}
void label(SDL_Renderer* r, float x, float y, const char* value, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_RenderDebugText(r, x, y, value);
}

} // namespace

bool LevelEditor::open(const std::string& root) {
    root_ = root;
    active_ = true;
    dragging_ = dirty_ = false;
    selected_ = -1;
    selected_chunk_ = 0;
    pending_flip_x_ = pending_flip_y_ = false;
    chunks_.clear();
    undo_.clear();

    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(root_) / "Mods" / "LevelEditor", ec);
    std::ifstream in(project_path());
    std::string line;
    while (std::getline(in, line)) {
        if (line.rfind("name=", 0) == 0) {
            project_name_ = line.substr(5);
        } else if (line.rfind("grid=", 0) == 0) {
            std::replace(line.begin(), line.end(), ',', ' ');
            std::istringstream values(line.substr(5));
            values >> grid_w_ >> grid_h_;
            grid_w_ = std::clamp(grid_w_, 8, 96);
            grid_h_ = std::clamp(grid_h_, 6, 64);
        } else if (line.rfind("chunk=", 0) == 0) {
            std::replace(line.begin() + 6, line.end(), ',', ' ');
            std::istringstream values(line.substr(6));
            int id = 0, x = 0, y = 0, fx = 0, fy = 0;
            if (values >> id >> x >> y >> fx >> fy &&
                id >= 0 && id < int(kChunkArt.size()) &&
                x >= 0 && y >= 0 && x + kChunkWidth <= grid_w_ && y + kChunkHeight <= grid_h_) {
                chunks_.push_back({uint8_t(id), x, y, fx != 0, fy != 0});
            }
        }
    }
    return true;
}

void LevelEditor::close() {
    active_ = false;
    dragging_ = false;
}

std::string LevelEditor::project_path() const {
    return (std::filesystem::path(root_) / "Mods" / "LevelEditor" /
            (project_name_ + ".chaotixlevel")).string();
}

void LevelEditor::checkpoint() {
    undo_.push_back({chunks_});
    if (undo_.size() > 64) undo_.erase(undo_.begin());
}

bool LevelEditor::undo() {
    if (undo_.empty()) return false;
    chunks_ = std::move(undo_.back().chunks);
    undo_.pop_back();
    selected_ = -1;
    dirty_ = true;
    return true;
}

bool LevelEditor::save(std::string* error) {
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(root_) / "Mods" / "LevelEditor", ec);
    std::ofstream file(project_path(), std::ios::binary | std::ios::trunc);
    if (!file) {
        if (error) *error = "Cannot write project";
        return false;
    }
    file << "CHAOTIX_LEVEL 2\n"
         << "name=" << project_name_ << "\n"
         << "grid=" << grid_w_ << "," << grid_h_ << "\n"
         << "chunk_size=" << kChunkWidth << "," << kChunkHeight << "\n"
         << "chunks=" << chunks_.size() << "\n";
    for (const auto& chunk : chunks_) {
        file << "chunk=" << int(chunk.chunk) << "," << chunk.x << "," << chunk.y << ","
             << int(chunk.flip_x) << "," << int(chunk.flip_y) << "\n";
    }
    if (!file) {
        if (error) *error = "Project write failed";
        return false;
    }
    dirty_ = false;
    return true;
}

bool LevelEditor::canvas_cell(float x, float y, int& gx, int& gy) const {
    if (x < view_x_ || y < view_y_ ||
        x >= view_x_ + cell_ * grid_w_ || y >= view_y_ + cell_ * grid_h_) return false;
    gx = int((x - view_x_) / cell_);
    gy = int((y - view_y_) / cell_);
    return true;
}

int LevelEditor::chunk_at(int gx, int gy) const {
    for (int i = int(chunks_.size()) - 1; i >= 0; --i) {
        const auto& chunk = chunks_[size_t(i)];
        if (gx >= chunk.x && gx < chunk.x + kChunkWidth &&
            gy >= chunk.y && gy < chunk.y + kChunkHeight) return i;
    }
    return -1;
}

void LevelEditor::place_chunk(int gx, int gy) {
    const int x = (gx / kChunkWidth) * kChunkWidth;
    const int y = (gy / kChunkHeight) * kChunkHeight;
    if (x + kChunkWidth > grid_w_ || y + kChunkHeight > grid_h_) return;

    const int existing = chunk_at(gx, gy);
    if (existing >= 0) {
        selected_ = existing;
        return;
    }
    checkpoint();
    chunks_.push_back({uint8_t(selected_chunk_), x, y, pending_flip_x_, pending_flip_y_});
    selected_ = int(chunks_.size()) - 1;
    dirty_ = true;
}

void LevelEditor::flip_selected(bool horizontal) {
    if (selected_ >= 0 && selected_ < int(chunks_.size())) {
        checkpoint();
        if (horizontal) chunks_[size_t(selected_)].flip_x = !chunks_[size_t(selected_)].flip_x;
        else chunks_[size_t(selected_)].flip_y = !chunks_[size_t(selected_)].flip_y;
        dirty_ = true;
    } else {
        if (horizontal) pending_flip_x_ = !pending_flip_x_;
        else pending_flip_y_ = !pending_flip_y_;
    }
}

void LevelEditor::pointer_down(float x, float y) {
    if (!active_) return;
    if (y < 66.0f) {
        const float button_w = view_width_ / 7.0f;
        if (button_w <= 0.0f) return;
        const int action = std::clamp(int(x / button_w), 0, 6);
        switch (action) {
            case 0: selected_chunk_ = (selected_chunk_ + 1) % int(kChunkArt.size()); notice_ = kChunkNames[size_t(selected_chunk_)]; break;
            case 1: flip_selected(true); notice_ = "FLIP X"; break;
            case 2: flip_selected(false); notice_ = "FLIP Y"; break;
            case 3: undo(); notice_ = "UNDO"; break;
            case 4: {
                std::string error;
                const bool ok = capture_ && capture_(&error);
                notice_ = ok ? "STAGE CAPTURED" : (error.empty() ? "LOAD A STAGE FIRST" : error);
                break;
            }
            case 5: {
                std::string error;
                notice_ = save(&error) ? "PROJECT SAVED" : error;
                break;
            }
            case 6: close(); break;
        }
        return;
    }
    int gx = 0, gy = 0;
    if (canvas_cell(x, y, gx, gy)) {
        const bool began_on_empty_space = chunk_at(gx, gy) < 0;
        place_chunk(gx, gy);
        dragging_ = began_on_empty_space;
    }
}

void LevelEditor::pointer_move(float x, float y) {
    if (!active_ || !dragging_) return;
    int gx = 0, gy = 0;
    if (!canvas_cell(x, y, gx, gy)) return;
    const int x0 = (gx / kChunkWidth) * kChunkWidth;
    const int y0 = (gy / kChunkHeight) * kChunkHeight;
    if (x0 + kChunkWidth > grid_w_ || y0 + kChunkHeight > grid_h_) return;
    const int existing = chunk_at(gx, gy);
    if (existing >= 0 || (!chunks_.empty() && chunks_.back().x == x0 && chunks_.back().y == y0)) return;
    checkpoint();
    chunks_.push_back({uint8_t(selected_chunk_), x0, y0, pending_flip_x_, pending_flip_y_});
    selected_ = int(chunks_.size()) - 1;
    dirty_ = true;
}

void LevelEditor::pointer_up() { dragging_ = false; }

void LevelEditor::key(SDL_Keycode key) {
    if (!active_) return;
    if (key == SDLK_ESCAPE) { close(); return; }
    if (key == SDLK_TAB) { selected_chunk_ = (selected_chunk_ + 1) % int(kChunkArt.size()); return; }
    if (key == SDLK_X) { flip_selected(true); return; }
    if (key == SDLK_Y) { flip_selected(false); return; }
    if (key == SDLK_Z && (SDL_GetModState() & SDL_KMOD_CTRL)) { undo(); return; }
    if (key == SDLK_S && (SDL_GetModState() & SDL_KMOD_CTRL)) { save(); return; }
    if ((key == SDLK_DELETE || key == SDLK_BACKSPACE) &&
        selected_ >= 0 && selected_ < int(chunks_.size())) {
        checkpoint();
        chunks_.erase(chunks_.begin() + selected_);
        selected_ = -1;
        dirty_ = true;
    }
}

void LevelEditor::draw(SDL_Renderer* r, int w, int h) {
    if (!active_ || !r) return;
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    rect(r, 0, 0, float(w), float(h), ink);
    rect(r, 0, 0, float(w), 66, panel);

    view_width_ = float(w);
    cell_ = std::max(8.0f, std::min(24.0f, (float(h) - 100.0f) / grid_h_));
    const float canvas_w = cell_ * grid_w_;
    const float canvas_h = cell_ * grid_h_;
    view_x_ = std::max(8.0f, (float(w) - canvas_w) * 0.5f);
    view_y_ = 72.0f + std::max(8.0f, (float(h) - 100.0f - canvas_h) * 0.5f);

    rect(r, view_x_ - 6, view_y_ - 6, canvas_w + 12, canvas_h + 12, panel);
    for (int x = 0; x <= grid_w_; ++x)
        rule(r, view_x_ + x * cell_, view_y_, view_x_ + x * cell_, view_y_ + canvas_h);
    for (int y = 0; y <= grid_h_; ++y)
        rule(r, view_x_, view_y_ + y * cell_, view_x_ + canvas_w, view_y_ + y * cell_);

    for (size_t i = 0; i < chunks_.size(); ++i) {
        const auto& placed = chunks_[i];
        const SDL_Color colour = kChunkColours[placed.chunk % kChunkColours.size()];
        for (int py = 0; py < kChunkHeight; ++py) {
            for (int px = 0; px < kChunkWidth; ++px) {
                const int source_x = placed.flip_x ? kChunkWidth - 1 - px : px;
                const int source_y = placed.flip_y ? kChunkHeight - 1 - py : py;
                if (kChunkArt[placed.chunk][size_t(source_y)][source_x] == '.') continue;
                rect(r, view_x_ + (placed.x + px) * cell_ + 1,
                     view_y_ + (placed.y + py) * cell_ + 1,
                     cell_ - 2, cell_ - 2, colour);
            }
        }
        SDL_SetRenderDrawColor(r, int(i) == selected_ ? accent.r : 235,
                               int(i) == selected_ ? accent.g : 235,
                               int(i) == selected_ ? accent.b : 235, 255);
        SDL_FRect outline{view_x_ + placed.x * cell_, view_y_ + placed.y * cell_,
                          kChunkWidth * cell_, kChunkHeight * cell_};
        SDL_RenderRect(r, &outline);
    }

    const float button_w = float(w) / 7.0f;
    const std::array<const char*, 7> names{{"CHUNK", "FLIP X", "FLIP Y", "UNDO", "CAPTURE", "SAVE", "CLOSE"}};
    for (int i = 0; i < 7; ++i) {
        const float x = i * button_w + 3;
        const SDL_Color c = i == 6 ? SDL_Color{160, 68, 68, 255} :
                            i == 0 ? kChunkColours[size_t(selected_chunk_)] : grid;
        rect(r, x, 7, button_w - 6, 52, c);
        label(r, x + 6, 18, names[size_t(i)], SDL_Color{255, 255, 255, 255});
    }
    label(r, 10, 50, kChunkNames[size_t(selected_chunk_)], SDL_Color{255, 255, 255, 255});
    const std::string status = dirty_ ? "UNSAVED CHANGES" : notice_;
    label(r, 12, float(h) - 20, status.c_str(), SDL_Color{210, 220, 238, 255});
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
}

} // namespace chaotix::editor
