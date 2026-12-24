#pragma once
#include "trainman/foundation.hpp"
#include <filesystem>
#include <utility>

namespace trainman::doja {
using Bytes = std::vector<std::uint8_t>;
constexpr std::size_t scratchpad_limit = 64 + (std::size_t(4) << 20);   // the largest chapter file read (a phone's has 64 + 800,000 bytes)
struct ImportLimits {
    std::size_t archive_bytes = 8 * 1024 * 1024;
    std::size_t resource_bytes = 4 * 1024 * 1024;
    std::size_t expanded_bytes = 16 * 1024 * 1024;
    std::size_t entries = 512;
};
struct Resource {
    std::string name;
    std::size_t declared_size = 0;
    Bytes data;
    bool valid = true;
    std::string error;
};
struct Scratchpad {
    std::uint8_t app_data_version = 0, sync_flag = 0;
    std::vector<Resource> resources;
    std::uint8_t chapter_id = 0;   // scratchpad byte 8 (j.field_931 = method_1019(8))
};
struct Descriptor {
    std::string version;
    std::size_t jar_bytes = 0, scratchpad_bytes = 0;
    unsigned width = 0, height = 0;
};
struct ImportReport {
    Descriptor descriptor;
    std::size_t jar_entries = 0, classes = 0;
    bool resources_valid = true;
    std::vector<std::pair<std::string, Scratchpad>> scratchpads;
};

// Pure bounded parsers: no extraction, code execution, source mutation or network.
std::uint32_t crc32(const Bytes& data);
Bytes read_local_file(const std::filesystem::path&, std::size_t limit);
std::vector<Resource> read_zip(const Bytes&, const ImportLimits& = {});
Descriptor read_jam(const Bytes&);
Scratchpad read_scratchpad(const Bytes&, const ImportLimits& = {});
ImportReport inspect_mobile(const std::filesystem::path& jar, const std::filesystem::path& jam,
    const std::vector<std::filesystem::path>& scratchpads, const ImportLimits& = {});

class NativeMobileImporter final : public MobileImporter {
public:
    ImportResult inspect(const MobileImportRequest&) override;
};
} // namespace trainman::doja
