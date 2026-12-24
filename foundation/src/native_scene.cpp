#include "trainman/native_scene.hpp"
#include <algorithm>
#include <set>

namespace trainman::field {
using namespace doja::assets;
namespace {
struct Writer {
    doja::Bytes body;
    void u32(std::uint32_t v) { for (int s = 0; s < 32; s += 8) body.push_back(std::uint8_t(v >> s)); }
    void surface(const Image& image) {
        u32(image.width); u32(image.height);
        for (auto px : image.pixels) u32(px);          // little-endian 0xAARRGGBB = BGRA bytes
    }
    void bytes(const doja::Bytes& b) { body.insert(body.end(), b.begin(), b.end()); }
};
struct Names { const std::vector<Member>* members; std::size_t* resolved; };
std::string resolve_tag(const std::string& tag, long n, const void* context) {
    const auto& names = *static_cast<const Names*>(context);
    // <chaN>: member N's name. Default chara_set names; renames (op 0x79) are not modelled. MEDIUM.
    if (tag == "cha" && n >= 0 && std::size_t(n) < names.members->size()) {
        ++*names.resolved;
        return (*names.members)[std::size_t(n)].name;
    }
    throw std::runtime_error("tag " + tag + " needs game state");
}
const char* const help_text = u8"FFTrainman フィールド試作版\n"
    u8"矢印 / WASD: 移動　Enter / Z: 調べる\n"
    u8"Tab / X / Esc: メニュー\n"
    u8"R: 初期位置　C: 当たり判定　H: 操作\n"
    u8"F10: 終了　セーブ・戦闘は準備中";
const char* const info_text = u8"このイベントは未対応です。\n"
    u8"移動と表示を確認できます。";
const char* const nothing_text = u8"ここには調べられる対象がありません。";
} // namespace

doja::Bytes build_native_scene_bundle(const NativeSceneRequest& request, NativeSceneReport* report_out) {
    NativeSceneReport report;
    report.map_id = request.map_id;
    const auto sp = doja::read_local_file(request.scratchpad, doja::scratchpad_limit);
    const auto sp_crc = request.references.empty() ? 0u : doja::crc32(sp);
    const Chapter chapter(doja::read_scratchpad(sp));
    report.app_data_version = chapter.app_data_version();
    const auto record = map_bytes(chapter, request.map_id);
    if (record.empty()) fail("map_missing_from_selected_recovery");
    const auto map = parse_map(record);
    const unsigned w = map.width, h = map.height;
    if (w < 1 || w > 128 || h < 1 || h > 128 || (map.flags & 2048)) fail("prototype_supports_bounded_2d_maps_only");
    if (map.layers[0].empty()) fail("map_without_tile_layer_0");
    std::array<std::optional<Image>, 2> sheets;
    std::array<std::optional<ChipSet>, 2> chips;
    for (int slot = 0; slot < 2; ++slot) {
        if (map.tilesets[slot] < 0) continue;
        sheets[slot] = tileset_image(chapter, map.tilesets[slot], map.palettes[slot]);
        chips[slot] = parse_capk(chapter.require("capk.dat"), map.tilesets[slot], slot);
    }
    std::array<Image, 2> layers{Image(w * 16, h * 16, 0xFF000000u), Image(w * 16, h * 16)};
    for (int k = 0; k < 2; ++k) {
        for (std::size_t i = 0; i < map.layers[k].size(); ++i) {
            const int tile = map.layers[k][i];
            const int slot = tile >> 8;
            if (slot < 0 || slot > 1 || !sheets[slot]) fail("tileset_unavailable");
            composite_region(layers[k], *sheets[slot], (tile & 255) % 16 * 16, (tile & 255) / 16 * 16, 16, 16,
                             int(i % w) * 16, int(i / w) * 16);
        }
    }
    // Provisional policy (HYPOTHESIS), unchanged from the offline preparer: layer-0 chip pass bits.
    doja::Bytes masks;
    for (const int tile : map.layers[0]) {
        const int slot = tile >> 8;
        if (slot < 0 || slot > 1 || !chips[slot] || std::size_t(tile & 255) >= chips[slot]->tiles.size())
            fail("chip_attribute_unavailable");
        masks.push_back(std::uint8_t(chips[slot]->tiles[std::size_t(tile & 255)][1] & 15));
    }
    const auto& chpk = chapter.require("chpk.dat");
    auto sprite = [&](int record_id, int sheet_id, int palette, int animation, int frame) {
        const auto anim = field_animation_record(chapter, record_id);
        const auto sheet = field_sheet(chpk, sheet_id, palette, record_id, anim, request.references, sp_crc, report);
        if (!sheet) fail("character_sheet_missing");
        const std::map<int, const Image*> images{{0, &*sheet}};
        return render_animation_frame(anim, images, animation, frame, 16, 32, 32, 48);
    };
    const auto members = chara_set_members(chapter.require("chara_set.dat"));
    if (request.avatar_member < 0 || std::size_t(request.avatar_member) >= members.size()) fail("avatar_member_missing");
    const auto& member = members[std::size_t(request.avatar_member)];
    Image atlas(160, 192);
    for (int d = 0; d < 4; ++d) {
        composite(atlas, sprite(member.record, member.sheet, member.palette, 1 + d, 0), 0, d * 48);
        for (int f = 0; f < 4; ++f)
            composite(atlas, sprite(member.record, member.sheet, member.palette, 5 + d, f), (f + 1) * 32, d * 48);
    }
    const PanelFont font(doja::read_local_file(request.font, 8 * 1024 * 1024));
    std::string title = map.name;
    std::replace(title.begin(), title.end(), '\n', ' ');
    const Image name = font.panel(title, 24), help = font.panel(request.help_text.empty() ? std::string(help_text) : request.help_text, 84);
    const Image info = font.panel(info_text, 56), nothing = font.panel(nothing_text, 56);

    struct Npc { unsigned x, y; Image image; const std::vector<doja::Bytes>* commands; };
    std::vector<Npc> npcs;
    for (const auto& npc : map.npcs) {
        const auto& d = npc.record;
        const int sheet_id = std::int16_t(d[43] << 8 | d[44]);
        if (d[40] > 0 && sheet_id > 0 && d[2] < w && d[3] < h)
            npcs.push_back({d[2], d[3], sprite(d[40], sheet_id, d[45], d[41], 0), &npc.commands});
    }
    if (npcs.size() > 64) fail("visible_object_budget_exceeded");
    const auto field_text = field_names(chapter);
    std::vector<std::string> system_text;
    bool have_system = false;
    if (!request.jar.empty()) {
        for (const auto& member_file : doja::read_zip(doja::read_local_file(request.jar, 8 * 1024 * 1024)))
            if (member_file.name == "sysmes.dat" && member_file.valid) { system_text = system_messages(member_file.data); have_system = true; }
        if (!have_system) fail("jar_without_sysmes");
    }
    std::map<std::pair<int, int>, std::vector<Image>> messages;
    std::set<std::pair<int, int>> skipped;
    const Names names{&members, &report.resolved_names};
    for (const auto& npc : npcs) {
        for (const auto& command : *npc.commands) {
            if (command.empty() || command[0] != 0) continue;
            if (command.size() != 7) fail("bad_mobile_message_command");
            const int bank = (command[5] & 16) ? 0 : 1;
            const int id = std::int16_t(command[1] << 8 | command[2]);
            if (id < 0) fail("negative_message_reference");
            const std::pair<int, int> key{bank, id};
            if (messages.count(key) || skipped.count(key)) continue;
            auto skip = [&](const std::string& why) {
                skipped.insert(key);
                report.skipped_messages.push_back(std::to_string(bank) + ":" + std::to_string(id) + " " + why);
            };
            std::string text, speaker;
            if (bank == 0) {
                if (std::size_t(id) >= field_text.size()) { skip("missing"); continue; }
                text = field_text[std::size_t(id)].first; speaker = field_text[std::size_t(id)].second;
            } else {
                if (!have_system) { skip("system text needs --jar"); continue; }
                if (std::size_t(id) >= system_text.size()) { skip("missing"); continue; }
                text = system_text[std::size_t(id)];
            }
            std::string combined = (speaker.empty() ? std::string() : speaker + "\n") + text;
            if (has_tags(combined)) {
                try { combined = expand_tags(combined, resolve_tag, &names); }
                catch (const std::exception& e) { skip(e.what()); continue; }
            }
            const auto lines = font.wrap(combined);
            std::vector<Image> pages;
            for (std::size_t start = 0; start < lines.size(); start += 3) {
                std::string page;
                for (std::size_t l = start; l < std::min(lines.size(), start + 3); ++l) page += (l > start ? "\n" : "") + lines[l];
                pages.push_back(font.panel(page, 56));
            }
            if (pages.size() > 32) { skip("page budget"); continue; }
            messages.emplace(key, std::move(pages));
        }
    }
    if (messages.size() > 128) fail("message_budget_exceeded");
    const unsigned sx = map.entry[1], sy = map.entry[2];
    if (!(sx < w && sy < h && masks[std::size_t(sy) * w + sx])) fail("default_prototype_spawn_is_not_walkable");

    Writer out;
    out.u32(w); out.u32(h); out.u32(sx); out.u32(sy);
    out.bytes(masks);
    for (const Image* image : std::initializer_list<const Image*>{&layers[0], &layers[1], &atlas, &name, &help, &info, &nothing}) out.surface(*image);
    out.u32(std::uint32_t(npcs.size()));
    for (const auto& npc : npcs) { out.u32(npc.x); out.u32(npc.y); out.surface(npc.image); }
    out.u32(std::uint32_t(npcs.size()));
    for (const auto& npc : npcs) {
        if (npc.commands->size() > 1024) fail("event_command_budget_exceeded");
        out.u32(std::uint32_t(npc.commands->size()));
        for (const auto& command : *npc.commands) {
            if (command.empty() || command.size() > 255) fail("event_command_length_out_of_range");
            out.u32(std::uint32_t(command.size())); out.bytes(command);
        }
    }
    out.u32(std::uint32_t(messages.size()));
    for (const auto& [key, pages] : messages) {
        out.u32(std::uint32_t(key.first)); out.u32(std::uint32_t(key.second)); out.u32(std::uint32_t(pages.size()));
        for (const auto& page : pages) out.surface(page);
    }
    doja::Bytes bundle{'F', 'T', 'F', 'I', 'E', 'L', 'D', '2'};
    const auto crc = doja::crc32(out.body);
    for (int s = 0; s < 32; s += 8) bundle.push_back(std::uint8_t(crc >> s));
    bundle.insert(bundle.end(), out.body.begin(), out.body.end());
    report.width = w; report.height = h; report.spawn_x = sx; report.spawn_y = sy;
    report.objects = npcs.size(); report.messages = messages.size(); report.bundle_crc = crc;
    if (report_out) *report_out = report;
    return bundle;
}
} // namespace trainman::field
