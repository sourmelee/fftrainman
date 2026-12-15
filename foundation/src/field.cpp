#include "trainman/field.hpp"
#include <algorithm>
#include <stdexcept>

namespace trainman::field {
namespace {
constexpr int dx[] = {0, 0, -1, 1}, dy[] = {-1, 1, 0, 0};
[[noreturn]] void invalid() { throw std::runtime_error("invalid_field_bundle"); }
class Reader {
public:
    explicit Reader(const doja::Bytes& bytes) : data(bytes) {}
    unsigned word() {
        if (data.size() - pos < 4) invalid();
        unsigned value = 0;
        for (unsigned shift = 0; shift < 32; shift += 8) value |= unsigned(data[pos++]) << shift;
        return value;
    }
    std::vector<std::uint8_t> bytes(std::size_t count) {
        if (count > data.size() - pos) invalid();
        std::vector<std::uint8_t> result(data.begin() + pos, data.begin() + pos + count);
        pos += count; return result;
    }
    Surface surface(unsigned expected_w, unsigned expected_h) {
        Surface result; result.width = word(); result.height = word();
        if (result.width != expected_w || result.height != expected_h) invalid();
        const auto count = std::size_t(result.width) * result.height;
        if (count > 8 * 1024 * 1024 - pixel_count || count > (data.size() - pos) / 4) invalid();
        pixel_count += count;
        result.pixels.reserve(count);
        for (std::size_t i = 0; i < count; ++i) result.pixels.push_back(word());
        return result;
    }
    bool done() const { return pos == data.size(); }
private:
    const doja::Bytes& data;
    std::size_t pos = 0, pixel_count = 0;
};
}
Scene parse_scene(const doja::Bytes& bytes) {
    constexpr char magic[] = "FTFIELD";
    if (bytes.size() < 12 || bytes.size() > 40 * 1024 * 1024 ||
        !std::equal(magic, magic + 7, bytes.begin()) || (bytes[7]!='1' && bytes[7]!='2')) invalid();
    unsigned expected_crc = 0;
    for (unsigned i = 0; i < 4; ++i) expected_crc |= unsigned(bytes[8 + i]) << (8 * i);
    doja::Bytes body(bytes.begin() + 12, bytes.end());
    if (doja::crc32(body) != expected_crc) invalid();
    Reader in(body);
    Scene scene;
    scene.width = in.word(); scene.height = in.word();
    scene.spawn_x = in.word(); scene.spawn_y = in.word();
    if (!scene.width || !scene.height || scene.width > 128 || scene.height > 128 ||
        scene.spawn_x >= scene.width || scene.spawn_y >= scene.height) invalid();
    scene.masks = in.bytes(std::size_t(scene.width) * scene.height);
    for (auto mask : scene.masks) if (mask > 15) invalid();
    if (!scene.masks[scene.spawn_y * scene.width + scene.spawn_x]) invalid();
    scene.lower = in.surface(scene.width * 16, scene.height * 16);
    scene.upper = in.surface(scene.width * 16, scene.height * 16);
    scene.avatar = in.surface(160, 192);
    scene.name = in.surface(240, 24); scene.help = in.surface(240, 84);
    scene.info = in.surface(240, 56); scene.nothing = in.surface(240, 56);
    unsigned count = in.word();
    if (count > 64) invalid();
    for (unsigned i = 0; i < count; ++i) {
        Object object;
        object.x = in.word(); object.y = in.word();
        if (object.x >= scene.width || object.y >= scene.height ||
            (object.x == scene.spawn_x && object.y == scene.spawn_y)) invalid();
        object.image = in.surface(32, 48);
        scene.objects.push_back(std::move(object));
    }
    if (bytes[7]=='2') {
        if (in.word()!=scene.objects.size()) invalid();
        for (auto& object : scene.objects) {
            unsigned commands=in.word();
            if (commands>1024) invalid();
            for (unsigned i=0;i<commands;++i) {
                const auto size=in.word();
                if (!size || size>255) invalid();
                object.program.push_back(in.bytes(size));
            }
        }
        const unsigned messages=in.word();
        if (messages>128) invalid();
        for (unsigned i=0;i<messages;++i) {
            Message message; const auto bank=in.word(), id=in.word();
            const unsigned pages=in.word();
            if (bank>1 || id>32767 || !pages || pages>32) invalid();
            message.bank=int(bank); message.id=int(id);
            for (const auto& previous : scene.messages)
                if (previous.bank==message.bank && previous.id==message.id) invalid();
            for (unsigned page=0;page<pages;++page) message.pages.push_back(in.surface(240,56));
            scene.messages.push_back(std::move(message));
        }
    }
    if (!in.done()) invalid();
    return scene;
}
Scene load_scene(const std::filesystem::path& path) {
    return parse_scene(doja::read_local_file(path, 40 * 1024 * 1024));
}
void Walker::reset() {
    x_ = target_x_ = scene_.spawn_x; y_ = target_y_ = scene_.spawn_y;
    progress_ = steps_ = blocked_ = 0; moving_ = finished_ = false; frame_ = accumulator_ = 0; facing_ = Direction::down;
}
void Walker::place(unsigned x, unsigned y, Direction facing, unsigned steps) {
    if (x >= scene_.width || y >= scene_.height || !scene_.masks[std::size_t(y) * scene_.width + x])
        throw std::runtime_error("saved_position_not_walkable");
    if (unsigned(facing) >= 4) throw std::runtime_error("invalid_direction");
    x_ = target_x_ = x; y_ = target_y_ = y;
    progress_ = blocked_ = 0; steps_ = steps; moving_ = finished_ = false; frame_ = accumulator_ = 0; facing_ = facing;
}
bool Walker::move(Direction direction) {
    unsigned d = unsigned(direction);
    if (d >= 4) throw std::runtime_error("invalid_direction");
    if (moving_) return false;
    // The animation restarts only when its id changes (class_10.method_244).
    if (!finished_ || facing_ != direction) frame_ = accumulator_ = 0;
    facing_ = direction;
    const int nx = int(x_) + dx[d], ny = int(y_) + dy[d];
    bool pass = nx >= 0 && ny >= 0 && nx < int(scene_.width) && ny < int(scene_.height);
    if (pass) {
        pass = (scene_.masks[y_ * scene_.width + x_] & (1u << d)) &&
            (scene_.masks[ny * scene_.width + nx] & (1u << (d ^ 1)));
        for (const auto& object : scene_.objects)
            if (object.x == unsigned(nx) && object.y == unsigned(ny)) pass = false;
    }
    if (!pass) { ++blocked_; return false; }
    target_x_ = unsigned(nx); target_y_ = unsigned(ny); progress_ = 0; moving_ = true; finished_ = false;
    return true;
}
// class_18.method_840 for the retail party walk (record 1, animations 5-8):
// four frames of duration 2, loop 0..3, clock speed 16.
void Walker::tick_clock() {
    for (;;) {
        if (accumulator_ < (2u << 4)) { accumulator_ += 16; return; }
        accumulator_ -= 2u << 4;
        frame_ = frame_ == 3 ? 0 : frame_ + 1;
    }
}
void Walker::tick() {
    if (!moving_) { finished_ = false; frame_ = accumulator_ = 0; return; }
    tick_clock();
    if (++progress_ == ticks_per_tile) {
        x_ = target_x_; y_ = target_y_; progress_ = 0; moving_ = false; finished_ = true; ++steps_;
    }
}
int Walker::pixel_x() const { return int(x_) * 16 + 8 + (int(target_x_) - int(x_)) * int(16 * progress_ / ticks_per_tile); }
int Walker::pixel_y() const { return int(y_) * 16 + 16 + (int(target_y_) - int(y_)) * int(16 * progress_ / ticks_per_tile); }
int Walker::object_ahead() const {
    if (moving_) return -1;
    const auto d = unsigned(facing_);
    const int nx = int(x_) + dx[d], ny = int(y_) + dy[d];
    for (std::size_t i = 0; i < scene_.objects.size(); ++i)
        if (int(scene_.objects[i].x) == nx && int(scene_.objects[i].y) == ny) return int(i);
    return -1;
}
} // namespace trainman::field
