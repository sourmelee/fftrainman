#include "trainman/mobile_shelf.hpp"
#include "trainman/mobile_import.hpp"
#include "trainman/mobile_saves.hpp"
#include <algorithm>

namespace trainman::mshelf {
std::unique_ptr<Cartridge> open(const std::filesystem::path& path) {
    const auto bytes = doja::read_local_file(path, doja::scratchpad_limit);
    auto c = std::make_unique<Cartridge>();
    c->path = path; c->crc = doja::crc32(bytes);
    c->chapter = std::make_unique<doja::assets::Chapter>(doja::read_scratchpad(bytes));
    c->names = doja::assets::field_names(*c->chapter);
    for (int k = 0; k < 2; ++k) c->slots[std::size_t(k)] = msave::slot_image(bytes, k);
    return c;
}
bool has_doors(const doja::assets::Chapter& chapter) {
    std::map<int, doja::assets::PackLocation> maps;
    try { maps = doja::assets::pack_directory(chapter, 36); } catch (const std::exception&) {}
    for (const auto& [number, where] : maps) {
        (void)where;
        try {
            const auto bytes = doja::assets::map_bytes(chapter, number);
            if (bytes.empty()) continue;
            for (const auto& e : doja::assets::parse_map(bytes).npcs)
                for (const auto& c : e.commands)
                    if (c.size() == 17 && c[0] == 3 && c[3] == 0 && c[4] == 5 && c[5] == 0 && c[6] == 3) return true;
        } catch (const std::exception&) {}                                    // a record this reader does not know
    }
    return false;
}
const std::vector<std::shared_ptr<const Cartridge>>& Shelf::all() {
    if (all_) return *all_;
    all_.emplace();
    std::error_code ec;
    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::directory_iterator(folder_.empty() ? std::filesystem::path(".") : folder_, ec)) {
        auto ext = entry.path().extension().u8string();
        for (auto& c : ext) if (c >= 'A' && c <= 'Z') c = char(c + 32);
        if (ext == ".sp" && files.size() < 64) files.push_back(entry.path());
    }
    std::sort(files.begin(), files.end());
    for (const auto& f : files) try { all_->push_back(open(f)); } catch (const std::exception&) {}   // no chapter: passed over
    return *all_;
}
std::shared_ptr<const Cartridge> Shelf::find(int id, int map) {
    std::shared_ptr<const Cartridge> other;
    for (const auto& c : all()) {
        if (c->id() != id) continue;
        try { if (map >= 0 && doja::assets::map_bytes(*c->chapter, map).empty()) continue; } catch (const std::exception&) { continue; }
        const auto known = doors_.find(c.get());
        const bool doors = known != doors_.end() ? known->second : (doors_[c.get()] = has_doors(*c->chapter));
        if (doors) return c;
        if ((map < 0 || id > 10) && !other) other = c;
    }
    return other;
}
void fill_pages(field::EventState& state, const std::vector<doja::Bytes>& images, const mdata::Tables& tables, int starting) {
    std::map<int, field::EventState> by_chapter;                             // the last image of a chapter counts
    for (const auto& image : images) {
        const auto p = msave::preview(image);
        if (!p || !p->is_clear() || p->chapter < 0 || std::size_t(p->chapter) >= tables.chapters.size()) continue;
        mparty::GameState party; field::EventState e; msave::Slot s;
        if (msave::load(image, tables, p->chapter, party, e, s)) by_chapter[p->chapter] = std::move(e);
    }
    // Flags that Android's scripts set in these chapters and the phone's do not, so that a second visit does not begin the story again
    // (Android: map 1015 event 12, map 212 event 11, map 2603 event 13; HIGH). A clear save of a dumped chapter lacks them.
    static constexpr std::pair<int, int> later[] = {{4, 65}, {3, 169}, {0, 157}};
    for (const auto& [chapter, flag] : later) if (const auto it = by_chapter.find(chapter); it != by_chapter.end()) it->second.control_flag(1, flag, 1);
    std::map<int, field::EventState::Page> found;
    const auto over = [](auto& to, const auto& from) { for (std::size_t i = 0; i < to.size() && i < from.size(); ++i) if (from[i]) to[i] = from[i]; };
    const auto with = [](auto& to, const auto& from) { for (std::size_t i = 0; i < to.size() && i < from.size(); ++i) to[i] |= from[i]; };
    for (const auto& [chapter, e] : by_chapter) {
        const int page = field::page_of(chapter);
        if (page == state.page) {
            if (starting <= 11 || chapter >= starting) continue;
            for (int bank : {1, 4}) over(state.variables[std::size_t(bank)], e.variables[std::size_t(bank)]);
            for (int bank : {1, 3, 4}) with(state.flags[std::size_t(bank)], e.flags[std::size_t(bank)]);
            continue;
        }
        if (state.pages.count(page)) continue;
        auto& p = found[page];
        over(p.v1, e.variables[1]); over(p.v4, e.variables[4]);
        with(p.f1, e.flags[1]); with(p.f3, e.flags[3]); with(p.f4, e.flags[4]);
    }
    for (auto& [page, what] : found) state.pages[page] = std::move(what);
}
}  // namespace trainman::mshelf
