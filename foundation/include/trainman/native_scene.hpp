#pragma once
#include "trainman/field.hpp"
#include "trainman/mobile_assets.hpp"

namespace trainman::field {
// Builds an FTFIELD2 scene directly from the user's local Mobile files, without Python,
// FFOracle or offline-baked pixels. It reproduces the decisions of the earlier offline
// preparer (tools/trainman/prepare_field.py); differences are listed in FIELD_PROTOTYPE.md.
struct NativeSceneRequest {
    std::filesystem::path scratchpad, jar, font;
    int map_id = 500;
    int avatar_member = 4;
    std::string help_text;       // UTF-8 override of the on-screen help panel; empty = the prototype default
    std::filesystem::path references; // opt-in, reviewed local field links only
};
struct NativeSceneReport {
    int map_id = 0;
    unsigned width = 0, height = 0, spawn_x = 0, spawn_y = 0, app_data_version = 0;
    std::size_t objects = 0, messages = 0, resolved_names = 0;
    std::vector<std::string> skipped_messages;   // "bank:id reason"
    std::uint32_t bundle_crc = 0;
    std::vector<std::string> references_used;
};
std::optional<doja::assets::Image> field_sheet(
    const doja::Bytes& pack, int entry, int palette, int record, const doja::assets::Animation&,
    const std::filesystem::path& directory, std::uint32_t sp_crc, NativeSceneReport&);
doja::Bytes build_native_scene_bundle(const NativeSceneRequest&, NativeSceneReport* = nullptr);

// Text panels: PixelMplus12 through stb_truetype, laid out like the offline preparer.
class PanelFont {
public:
    explicit PanelFont(doja::Bytes ttf);
    ~PanelFont();
    PanelFont(const PanelFont&) = delete;
    PanelFont& operator=(const PanelFont&) = delete;
    float measure(const std::string& utf8) const;
    doja::assets::Image panel(const std::string& utf8, unsigned height) const;
    // One line of white glyphs on a transparent image (12 px em, 14 px high), tinted by the caller.
    doja::assets::Image line(const std::string& utf8) const;
    // Lines of at most 226 pixels, wrapped by character as the preparer does.
    std::vector<std::string> wrap(const std::string& utf8) const;
private:
    struct Impl;
    Impl* impl_;
    void draw(doja::assets::Image&, int x, int y, const std::string& utf8) const;
};
} // namespace trainman::field
