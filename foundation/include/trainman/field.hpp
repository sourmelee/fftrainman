#pragma once
#include "trainman/mobile_import.hpp"
#include "trainman/field_events.hpp"

namespace trainman::field {
struct Surface {
    unsigned width = 0, height = 0;
    std::vector<std::uint32_t> pixels;
};
struct Object { unsigned x = 0, y = 0; Surface image; Program program; };
struct Message { int bank = 0, id = 0; std::vector<Surface> pages; };
struct Scene {
    unsigned width = 0, height = 0, spawn_x = 0, spawn_y = 0;
    std::vector<std::uint8_t> masks;
    Surface lower, upper, avatar, name, help, info, nothing;
    std::vector<Object> objects;
    std::vector<Message> messages;
};
// Local, offline-prepared pixels only. This is not a native Mobile map decoder.
Scene parse_scene(const doja::Bytes&);
Scene load_scene(const std::filesystem::path&);
enum class Direction : unsigned { up, down, left, right };

// Provisional exploration policy, not Mobile-verified collision or timing.
class Walker {
public:
    explicit Walker(const Scene& scene) : scene_(scene) { reset(); }
    void reset();
    bool move(Direction);
    void tick();
    int object_ahead() const;
    unsigned x() const { return x_; }
    unsigned y() const { return y_; }
    Direction facing() const { return facing_; }
    unsigned progress() const { return progress_; }
    bool moving() const { return moving_; }
    int pixel_x() const;
    int pixel_y() const;
    unsigned steps() const { return steps_; }
    unsigned blocked() const { return blocked_; }
private:
    const Scene& scene_;
    unsigned x_ = 0, y_ = 0, target_x_ = 0, target_y_ = 0, progress_ = 0;
    unsigned steps_ = 0, blocked_ = 0;
    Direction facing_ = Direction::down;
    bool moving_ = false;
};
} // namespace trainman::field
