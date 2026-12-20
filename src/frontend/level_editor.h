#pragma once
#include <SDL3/SDL.h>
#include <cstdint>
#include <string>
#include <vector>
namespace chaotix::editor {
enum class ObjectKind : uint8_t { Start, Ring, Spring, Enemy, Platform, Marker };
struct Object { ObjectKind kind = ObjectKind::Marker; int x = 0; int y = 0; };
class LevelEditor {
public:
 bool open(const std::string& user_data_dir); void close(); bool active() const { return active_; }
 void draw(SDL_Renderer* renderer,int width,int height); void key(SDL_Keycode key);
 void pointer_down(float x,float y); void pointer_move(float x,float y); void pointer_up();
 bool save(std::string* error=nullptr); bool undo(); const std::vector<Object>& objects() const { return objects_; }
private:
 struct Snapshot { std::vector<Object> objects; };
 void checkpoint(); bool canvas_cell(float x,float y,int& gx,int& gy) const; void place(int gx,int gy);
 std::string project_path() const;
 bool active_=false,dragging_=false,dirty_=false; int tool_=0,selected_=-1,grid_w_=32,grid_h_=18;
 float view_x_=0,view_y_=0,cell_=24; std::string root_,project_name_="untitled";
 std::vector<Object> objects_; std::vector<Snapshot> undo_;
};
} // namespace chaotix::editor
