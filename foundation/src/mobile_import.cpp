#include "trainman/mobile_import.hpp"
#include <algorithm>
#include <fstream>
#include <limits>
#include <map>
#include <set>
#include <sstream>

namespace trainman::doja {
Bytes inflate_raw(const std::uint8_t*, std::size_t, std::size_t);
namespace {
void require(bool condition, const char* error) {
    if (!condition) throw std::runtime_error(error);
}
void span(const Bytes& b, std::size_t offset, std::size_t size) {
    require(offset <= b.size() && size <= b.size() - offset, "truncated_range");
}
std::uint32_t le(const Bytes& b, std::size_t offset, unsigned count) {
    span(b, offset, count);
    std::uint32_t result = 0;
    for (unsigned i = 0; i < count; ++i) result |= std::uint32_t(b[offset + i]) << (8 * i);
    return result;
}
std::uint32_t be(const Bytes& b, std::size_t offset, unsigned count) {
    span(b, offset, count);
    std::uint32_t result = 0;
    for (unsigned i = 0; i < count; ++i) result = (result << 8) | b[offset + i];
    return result;
}
Bytes slice(const Bytes& b, std::size_t offset, std::size_t size) {
    span(b, offset, size);
    return Bytes(b.begin() + offset, b.begin() + offset + size);
}
std::string text(const Bytes& b, std::size_t offset, std::size_t size) {
    span(b, offset, size);
    return std::string(b.begin() + offset, b.begin() + offset + size);
}
void safe_name(const std::string& name, bool flat = false) {
    require(!name.empty() && name.size() <= 255 && name.front() != '/', "invalid_resource_name");
    std::string part;
    for (unsigned char c : name) {
        require(c >= 33 && c <= 126 && c != '\\' && c != ':', "invalid_resource_name");
        if (c == '/') {
            require(!flat && !part.empty() && part != "." && part != "..", "invalid_resource_name");
            part.clear();
        } else part += static_cast<char>(c);
    }
    require(part != "." && part != "..", "invalid_resource_name");
}
std::size_t number(const std::string& value) {
    require(!value.empty() && value.size() <= 10, "invalid_descriptor_number");
    std::uint64_t result = 0;
    for (unsigned char c : value) {
        require(c >= '0' && c <= '9', "invalid_descriptor_number");
        result = result * 10 + c - '0';
    }
    require(result <= std::numeric_limits<std::uint32_t>::max(), "invalid_descriptor_number");
    return static_cast<std::size_t>(result);
}
std::string trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r");
    if (first == std::string::npos) return {};
    return value.substr(first, value.find_last_not_of(" \t\r") - first + 1);
}
} // namespace

std::uint32_t crc32(const Bytes& data) {
    std::uint32_t crc = 0xffffffffU;
    for (auto byte : data) {
        crc ^= byte;
        for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320U : 0U);
    }
    return crc ^ 0xffffffffU;
}

Bytes read_local_file(const std::filesystem::path& path, std::size_t limit) {
    const auto size = std::filesystem::file_size(path);
    require(size <= limit, "input_file_limit");
    std::ifstream input(path, std::ios::binary);
    require(bool(input), "input_open_failed");
    Bytes bytes(static_cast<std::size_t>(size));
    if (!bytes.empty()) input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    require(bool(input) && input.peek() == std::char_traits<char>::eof(), "input_changed_or_unreadable");
    return bytes;
}

std::vector<Resource> read_zip(const Bytes& bytes, const ImportLimits& limits) {
    require(bytes.size() <= limits.archive_bytes && bytes.size() >= 22, "zip_size_limit_or_truncated");
    // EOCD must end at the end of the supplied archive, including its comment.
    std::size_t end = bytes.size();
    const auto lower = bytes.size() > 65557 ? bytes.size() - 65557 : 0;
    for (std::size_t pos = bytes.size() - 22;; --pos) {
        if (le(bytes, pos, 4) == 0x06054b50 && le(bytes, pos + 20, 2) == bytes.size() - pos - 22) {
            end = pos; break;
        }
        if (pos == lower) break;
    }
    require(end != bytes.size(), "zip_end_missing");
    require(le(bytes, end + 4, 2) == 0 && le(bytes, end + 6, 2) == 0, "zip_multidisk_unsupported");
    const auto count = le(bytes, end + 10, 2);
    require(count > 0 && count <= limits.entries && count != 65535
        && count == le(bytes, end + 8, 2), "zip_entry_limit_or_zip64");
    const std::size_t central_size = le(bytes, end + 12, 4), central = le(bytes, end + 16, 4);
    require(central <= end && central_size == end - central, "zip_central_bounds");
    struct Entry { Resource resource; std::size_t compressed, local, start; std::uint32_t crc; unsigned method, flags; };
    std::vector<Entry> entries;
    std::set<std::string> names;
    std::vector<std::pair<std::size_t, std::size_t>> ranges;
    std::size_t pos = central, expanded = 0;
    for (std::size_t i = 0; i < count; ++i) {
        span(bytes, pos, 46);
        require(pos <= end && 46 <= end - pos && le(bytes, pos, 4) == 0x02014b50, "zip_central_record");
        Entry entry{};
        entry.flags = le(bytes, pos + 8, 2); entry.method = le(bytes, pos + 10, 2);
        require((entry.flags & ~0x800U) == 0 && (entry.method == 0 || entry.method == 8), "zip_flags_or_method_unsupported");
        require(le(bytes, pos + 34, 2) == 0, "zip_multidisk_unsupported");
        entry.crc = le(bytes, pos + 16, 4); entry.compressed = le(bytes, pos + 20, 4);
        entry.resource.declared_size = le(bytes, pos + 24, 4); entry.local = le(bytes, pos + 42, 4);
        const std::size_t name_size = le(bytes, pos + 28, 2), extra = le(bytes, pos + 30, 2), comment = le(bytes, pos + 32, 2);
        const auto length = 46 + name_size + extra + comment;
        require(length <= end - pos, "zip_central_record");
        entry.resource.name = text(bytes, pos + 46, name_size); safe_name(entry.resource.name);
        require(names.insert(entry.resource.name).second, "duplicate_resource_name");
        require(entry.resource.declared_size <= limits.resource_bytes && expanded <= limits.expanded_bytes
            && entry.resource.declared_size <= limits.expanded_bytes - expanded, "expanded_byte_limit");
        expanded += entry.resource.declared_size;
        require(entry.local <= central && 30 <= central - entry.local && le(bytes, entry.local, 4) == 0x04034b50, "zip_local_bounds");
        const auto local_name = le(bytes, entry.local + 26, 2), local_extra = le(bytes, entry.local + 28, 2);
        const std::size_t header = 30 + local_name + local_extra;
        require(header <= central - entry.local && entry.compressed <= central - entry.local - header, "zip_data_bounds");
        require(le(bytes, entry.local + 6, 2) == entry.flags && le(bytes, entry.local + 8, 2) == entry.method
            && le(bytes, entry.local + 14, 4) == entry.crc && le(bytes, entry.local + 18, 4) == entry.compressed
            && le(bytes, entry.local + 22, 4) == entry.resource.declared_size
            && text(bytes, entry.local + 30, local_name) == entry.resource.name, "zip_local_central_mismatch");
        entry.start = entry.local + header;
        ranges.emplace_back(entry.local, entry.start + entry.compressed);
        entries.push_back(std::move(entry)); pos += length;
    }
    require(pos == end, "zip_central_count_mismatch");
    std::sort(ranges.begin(), ranges.end());
    for (std::size_t i = 1; i < ranges.size(); ++i) require(ranges[i].first >= ranges[i - 1].second, "zip_overlapping_entries");
    std::vector<Resource> result;
    for (auto& entry : entries) {
        auto& resource = entry.resource;
        if (entry.method == 0) {
            require(entry.compressed == resource.declared_size, "zip_stored_size_mismatch");
            resource.data = slice(bytes, entry.start, entry.compressed);
        } else resource.data = inflate_raw(bytes.data() + entry.start, entry.compressed, resource.declared_size);
        require(crc32(resource.data) == entry.crc, "zip_crc_mismatch");
        result.push_back(std::move(resource));
    }
    return result;
}

Descriptor read_jam(const Bytes& bytes) {
    require(!bytes.empty() && bytes.size() <= 65536 && std::find(bytes.begin(), bytes.end(), 0) == bytes.end(), "descriptor_size_or_nul");
    std::istringstream input(std::string(bytes.begin(), bytes.end()));
    std::map<std::string, std::string> fields;
    std::string line;
    while (std::getline(input, line)) {
        auto equal = line.find('=');
        if (equal == std::string::npos) { require(trim(line).empty(), "descriptor_malformed_line"); continue; }
        require(fields.emplace(trim(line.substr(0, equal)), trim(line.substr(equal + 1))).second, "descriptor_duplicate_field");
    }
    // Non-ASCII title/icon fields stay uninterpreted CP932 bytes. No URLs followed.
    Descriptor result;
    result.version = fields["AppVer"];
    require(result.version == "1.7.0" && fields["AppClass"] == "FFL" && fields["AppParam"] == "008 0", "descriptor_profile_unsupported");
    result.jar_bytes = number(fields["AppSize"]); result.scratchpad_bytes = number(fields["SPsize"]);
    require(fields["DrawArea"] == "240x320" && result.scratchpad_bytes == 800000, "descriptor_profile_unsupported");
    result.width = 240; result.height = 320;
    return result;
}

Scratchpad read_scratchpad(const Bytes& bytes, const ImportLimits& limits) {
    constexpr std::size_t header = 64, directory = header + 16804, root = directory + 9;
    // a dump has the phone's 800,000 bytes; a chapter rebuilt from Android may be larger (FFOracle, ffd.bridge) and then runs only here
    require(bytes.size() >= header + 800000 && bytes.size() <= scratchpad_limit, "scratchpad_profile_size");
    require(bytes.size() <= limits.archive_bytes, "scratchpad_byte_limit");
    const std::size_t stored_size = be(bytes, directory, 4), declared_size = be(bytes, directory + 4, 4);
    const auto flags = bytes[directory + 8];
    require(flags <= 1 && declared_size > 0 && declared_size <= 65536 && declared_size <= limits.resource_bytes, "directory_profile_or_size");
    span(bytes, root, stored_size);
    Bytes index;
    if (flags == 1) {
        auto nested = limits;
        nested.entries = 1;
        nested.resource_bytes = nested.expanded_bytes = declared_size;
        auto files = read_zip(slice(bytes, root, stored_size), nested);
        require(files.size() == 1 && files[0].name == "0", "directory_zip_members");
        index = std::move(files[0].data);
    } else index = slice(bytes, root, stored_size);
    require(index.size() == declared_size, "directory_size_mismatch");
    const std::size_t count = be(index, 0, 2), region = root + stored_size;
    require(count > 0 && count <= limits.entries && count <= (index.size() - 2) / 13, "directory_entry_limit");
    struct Entry { std::size_t name, offset, size; unsigned flags; };
    std::vector<Entry> entries;
    std::size_t expanded = 0;
    for (std::size_t i = 0; i < count; ++i) {
        const auto at = 2 + i * 13;
        Entry entry{be(index, at, 4), be(index, at + 4, 4), be(index, at + 8, 4), index[at + 12]};
        require(entry.flags <= 1 && entry.name >= 2 + count * 13 && entry.name < index.size()
            && entry.offset <= bytes.size() - region, "resource_directory_bounds");
        require(entry.size <= limits.resource_bytes && expanded <= limits.expanded_bytes
            && entry.size <= limits.expanded_bytes - expanded, "expanded_byte_limit");
        expanded += entry.size;
        if (!entries.empty()) require(entry.name > entries.back().name && entry.offset >= entries.back().offset, "resource_directory_order");
        else require(entry.offset == 0, "resource_directory_first_offset");
        entries.push_back(entry);
    }
    Scratchpad result{bytes[header + 6], bytes[header + 11], {}, bytes[header + 8]};
    std::set<std::string> names;
    for (std::size_t i = 0; i < count; ++i) {
        const auto& entry = entries[i];
        auto name_end = i + 1 < count ? entries[i + 1].name : index.size();
        auto name = text(index, entry.name, name_end - entry.name);
        while (!name.empty() && name.back() == '\0') name.pop_back();
        safe_name(name, true); require(names.insert(name).second, "duplicate_resource_name");
        const auto next = i + 1 < count ? entries[i + 1].offset : bytes.size() - region;
        Resource resource{name, entry.size, {}, true, {}};
        try {
            if (entry.flags == 1) {
                auto nested = limits;
                nested.entries = 1;
                nested.resource_bytes = nested.expanded_bytes = entry.size;
                auto decoded = read_zip(slice(bytes, region + entry.offset, next - entry.offset), nested);
                require(decoded.size() == 1 && decoded[0].name == "0" && decoded[0].data.size() == entry.size, "resource_zip_members_or_size");
                resource.data = std::move(decoded[0].data);
            } else {
                require(entry.size <= next - entry.offset, "resource_raw_size");
                resource.data = slice(bytes, region + entry.offset, entry.size);
            }
        } catch (const std::runtime_error& error) { resource.valid = false; resource.error = error.what(); }
        result.resources.push_back(std::move(resource));
    }
    return result;
}

ImportReport inspect_mobile(const std::filesystem::path& jar, const std::filesystem::path& jam,
    const std::vector<std::filesystem::path>& scratchpads, const ImportLimits& limits) {
    require(!scratchpads.empty() && scratchpads.size() <= 64, "scratchpad_count_limit");
    ImportReport report;
    report.descriptor = read_jam(read_local_file(jam, 65536));
    const auto jar_bytes = read_local_file(jar, limits.archive_bytes);
    require(jar_bytes.size() == report.descriptor.jar_bytes, "jar_descriptor_size_mismatch");
    auto members = read_zip(jar_bytes, limits);
    report.jar_entries = members.size();
    bool main_class = false;
    for (const auto& member : members) {
        const auto& name = member.name;
        if (name.size() >= 6 && name.substr(name.size() - 6) == ".class") {
            const auto& data = member.data;
            require(data.size() >= 8 && be(data, 0, 4) == 0xcafebabeU && be(data, 6, 2) == 46, "class_profile_unsupported");
            ++report.classes; main_class = main_class || name == "FFL.class";
        }
    }
    require(main_class, "application_class_missing");
    std::size_t retained = 0;
    for (const auto& path : scratchpads) {
        auto remaining = limits;
        remaining.expanded_bytes -= retained;
        auto sp = read_scratchpad(read_local_file(path, scratchpad_limit), remaining);
        for (const auto& resource : sp.resources) retained += resource.data.size();
        for (const auto& resource : sp.resources) report.resources_valid &= resource.valid;
        report.scratchpads.emplace_back(path.filename().u8string(), std::move(sp));
    }
    return report;
}

ImportResult NativeMobileImporter::inspect(const MobileImportRequest& request) {
    ImportResult result;
    result.provenance.contract = "doja/import/container-v1";
    result.provenance.source_revision = "FFOracle b913dbefd22cb44987d5195b772adb431a9007ab";
    result.provenance.limitations = "Container validation only; no gameplay or version conversion";
    try {
        std::vector<std::filesystem::path> paths;
        for (const auto& item : std::filesystem::directory_iterator(std::filesystem::u8path(request.scratchpad_directory))) {
            if (item.path().extension() == ".sp" && item.is_regular_file()) {
                require(paths.size() < 64, "scratchpad_count_limit"); paths.push_back(item.path());
            }
        }
        std::sort(paths.begin(), paths.end());
        const auto report = inspect_mobile(std::filesystem::u8path(request.jar), std::filesystem::u8path(request.jam), paths);
        result.provenance.evidence = Evidence::MobileAsset;
        result.supported = report.resources_valid;
        result.diagnostic = report.resources_valid ? "containers_valid_gameplay_not_verified" : "invalid_resources_detected";
    } catch (const std::exception&) { result.diagnostic = "input_validation_failed"; }
    return result;
}
} // namespace trainman::doja
