// Optional presentation only. Never write these pixels to the scratchpad or a conversion.
#include "trainman/native_scene.hpp"
#include <algorithm>
#include <memory>
#include <sstream>

#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_MAX_DIMENSIONS 2048
#define STB_IMAGE_IMPLEMENTATION
#include "../../third_party/stb/stb_image.h"

namespace trainman::field {
using namespace doja::assets;

std::optional<Image> field_sheet(const doja::Bytes& pack, int entry, int palette, int record,
                                 const Animation& anim, const std::filesystem::path& directory,
                                 std::uint32_t sp_crc, NativeSceneReport& report) {
    if (directory.empty() || entry <= 0 || palette < 0 || record < 0 || pack_entry_present(pack, entry))
        return pack_entry_image(pack, entry, palette);
    if (anim.sprites.empty()) return std::nullopt;

    const auto key = std::to_string(sp_crc) + "-" + std::to_string(entry) + "-" +
                     std::to_string(palette) + "-" + std::to_string(record) + ".ftref";
    const auto link = directory / key;
    if (!std::filesystem::is_regular_file(link)) return std::nullopt;
    const auto bytes = doja::read_local_file(link, 8192);
    std::istringstream input(std::string(bytes.begin(), bytes.end()));
    std::string header, path;
    if (!std::getline(input, header) || !std::getline(input, path) || input.peek() != EOF ||
        path.find('\0') != std::string::npos) fail("invalid_field_reference");
    const auto png = std::filesystem::u8path(path);
    if (!png.is_absolute() || png.extension() != ".png" || path.rfind("//", 0) == 0 ||
        path.rfind("\\\\", 0) == 0) fail("invalid_field_reference_path");
    const auto prefix = "FTREF1 reviewed " + std::to_string(sp_crc) + " " + std::to_string(entry) +
                        " " + std::to_string(palette) + " " + std::to_string(record) + " ";
    if (header.compare(0, prefix.size(), prefix) != 0) fail("unreviewed_field_reference");
    const auto raw = doja::read_local_file(png, 4 * 1024 * 1024);
    if (header != prefix + std::to_string(doja::crc32(raw))) fail("changed_field_reference");
    int w, h, channels;
    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
        raw.empty() ? nullptr : stbi_load_from_memory(raw.data(), int(raw.size()), &w, &h, &channels, 4),
        stbi_image_free);
    if (!pixels) fail("invalid_reference_png");
    for (const auto& s : anim.sprites) {
        if (s.slot != 0 || s.x < 0 || s.y < 0 || s.w <= 0 || s.h <= 0 || s.x > w - s.w || s.y > h - s.h)
            fail("field_reference_layout_mismatch");
    }
    Image image{unsigned(w), unsigned(h)};
    for (std::size_t i = 0; i < image.pixels.size(); ++i) {
        const auto* p = pixels.get() + i * 4;
        image.pixels[i] = (std::uint32_t(p[3]) << 24) | (p[0] << 16) | (p[1] << 8) | p[2];
    }
    auto& used = report.references_used;
    if (std::find(used.begin(), used.end(), key) == used.end()) used.push_back(key);
    return image;
}
} // namespace trainman::field
