#include "trainman/checkpoint.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <fstream>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace trainman::checkpoint {
namespace {
constexpr std::string_view magic = "FTCPOINT";
constexpr std::uint32_t version = 1;
constexpr std::size_t header_size = 24;
constexpr std::size_t max_identity = 64;

void check_identity(std::string_view identity) {
    if (identity.empty() || identity.size() > max_identity ||
        !std::all_of(identity.begin(), identity.end(), [](char ch) {
            return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-' || ch == '.';
        })) {
        throw std::invalid_argument("Invalid checkpoint identity.");
    }
}

void append_word(doja::Bytes& bytes, std::uint32_t value) {
    for (unsigned shift = 0; shift < 32; shift += 8)
        bytes.push_back(static_cast<std::uint8_t>(value >> shift));
}

std::uint32_t word(const doja::Bytes& bytes, std::size_t offset) {
    std::uint32_t value = 0;
    for (unsigned shift = 0; shift < 32; shift += 8)
        value |= std::uint32_t(bytes[offset++]) << shift;
    return value;
}

std::filesystem::file_status destination_status(const std::filesystem::path& path) {
    auto status = std::filesystem::symlink_status(path);
    if (!std::filesystem::is_regular_file(status) && status.type() != std::filesystem::file_type::not_found)
        throw std::runtime_error("Checkpoint path must name a regular file.");
    return status;
}

class StagingFile {
public:
    explicit StagingFile(const std::filesystem::path& parent) {
        static std::atomic<unsigned long long> sequence{0};
        const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
        for (unsigned attempt = 0; attempt < 32; ++attempt) {
            auto candidate = parent / (".ftcheckpoint-" + std::to_string(timestamp) + "-" +
                                       std::to_string(sequence.fetch_add(1)));
            if (std::filesystem::create_directory(candidate)) {
                directory_ = std::move(candidate);
                return;
            }
        }
        throw std::runtime_error("Could not stage checkpoint in the destination folder.");
    }
    StagingFile(const StagingFile&) = delete;
    StagingFile& operator=(const StagingFile&) = delete;
    ~StagingFile() {
        std::error_code ignored;
        std::filesystem::remove(file(), ignored);
        std::filesystem::remove(directory_, ignored);
    }
    std::filesystem::path file() const { return directory_ / "checkpoint.tmp"; }
private:
    std::filesystem::path directory_;
};

void publish(const std::filesystem::path& staged, const std::filesystem::path& destination, bool replace) {
#ifdef _WIN32
    // Keep staging on the same volume and disallow a copy fallback.
    const DWORD flags = MOVEFILE_WRITE_THROUGH | (replace ? MOVEFILE_REPLACE_EXISTING : 0);
    if (!MoveFileExW(staged.c_str(), destination.c_str(), flags))
        throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "Could not publish checkpoint");
#else
    if (replace)
        std::filesystem::rename(staged, destination);
    else
        std::filesystem::create_hard_link(staged, destination);
#endif
}
} // namespace

doja::Bytes load(const std::filesystem::path& path, std::string_view identity) {
    check_identity(identity);
    destination_status(path);
    const auto bytes = doja::read_local_file(path, header_size + max_identity + max_payload);
    if (bytes.size() < header_size || !std::equal(magic.begin(), magic.end(), bytes.begin()))
        throw std::runtime_error("Unrecognized checkpoint file.");
    if (word(bytes, 8) != version)
        throw std::runtime_error("Unsupported checkpoint version.");
    const auto identity_size = word(bytes, 12);
    const auto payload_size = word(bytes, 16);
    if (!identity_size || identity_size > max_identity || payload_size > max_payload ||
        bytes.size() != header_size + identity_size + payload_size)
        throw std::runtime_error("Invalid checkpoint length.");
    const doja::Bytes content(bytes.begin() + header_size, bytes.end());
    if (doja::crc32(content) != word(bytes, 20))
        throw std::runtime_error("Checkpoint checksum failed.");
    if (identity.size() != identity_size || !std::equal(identity.begin(), identity.end(), content.begin()))
        throw std::runtime_error("Checkpoint belongs to another scenario.");
    return {content.begin() + identity_size, content.end()};
}

void save(const std::filesystem::path& path, std::string_view identity, const doja::Bytes& payload) {
    check_identity(identity);
    if (payload.size() > max_payload)
        throw std::invalid_argument("Checkpoint payload exceeds the size limit.");
    const bool replacing = std::filesystem::exists(destination_status(path));
    if (replacing)
        load(path, identity);

    doja::Bytes content(identity.begin(), identity.end());
    content.insert(content.end(), payload.begin(), payload.end());
    doja::Bytes bytes(magic.begin(), magic.end());
    append_word(bytes, version);
    append_word(bytes, static_cast<std::uint32_t>(identity.size()));
    append_word(bytes, static_cast<std::uint32_t>(payload.size()));
    append_word(bytes, doja::crc32(content));
    bytes.insert(bytes.end(), content.begin(), content.end());

    StagingFile staged(path.has_parent_path() ? path.parent_path() : std::filesystem::path("."));
    const auto temporary = staged.file();
    std::ofstream out(temporary, std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    out.close();
    if (!out)
        throw std::runtime_error("Could not write checkpoint.");
    publish(temporary, path, replacing);
}
} // namespace trainman::checkpoint
