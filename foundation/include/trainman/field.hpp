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

// Collision remains a provisional policy. Step timing and the walk animation
// clock follow the decoded Mobile model (docs/trainman/FIELD_PROTOTYPE.md,
// "Walk cadence"): 7 ticks per tile at 15 Hz, position 16*n/7 px, and a
// 4-frame walk cycle of 2 ticks per frame that keeps running across consecutive
// steps in the same direction.
class Walker {
public:
    static constexpr unsigned ticks_per_tile = 7;
    explicit Walker(const Scene& scene) : scene_(scene) { reset(); }
    void reset();
    // Restores a saved position: standing, facing `facing`, with the saved step count.
    // Throws when (x, y) is outside the grid or not walkable.
    void place(unsigned x, unsigned y, Direction facing, unsigned steps);
    bool move(Direction);
    void tick();
    int object_ahead() const;
    unsigned x() const { return x_; }
    unsigned y() const { return y_; }
    Direction facing() const { return facing_; }
    unsigned progress() const { return progress_; }
    bool moving() const { return moving_; }
    // Avatar atlas column: 0 = standing, 1..4 = walk frames 0..3.
    unsigned pose() const { return (moving_ || finished_) ? 1 + frame_ : 0; }
    int pixel_x() const;
    int pixel_y() const;
    unsigned steps() const { return steps_; }
    unsigned blocked() const { return blocked_; }
private:
    const Scene& scene_;
    unsigned x_ = 0, y_ = 0, target_x_ = 0, target_y_ = 0, progress_ = 0;
    unsigned steps_ = 0, blocked_ = 0;
    Direction facing_ = Direction::down;
    bool moving_ = false, finished_ = false;
    unsigned frame_ = 0, accumulator_ = 0;
    void tick_clock();
};
} // namespace trainman::field
