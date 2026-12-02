#pragma once

#include "trainman/mobile_import.hpp"
#include <string_view>

namespace trainman::checkpoint {

inline constexpr std::size_t max_payload = 64 * 1024;

// The caller owns the payload schema and supplies a stable identity for it.
// Loading rejects mismatched identities and damaged or unsupported files.
doja::Bytes load(const std::filesystem::path&, std::string_view identity);

// Publish a complete checkpoint in one filesystem operation. The parent must
// exist. An existing checkpoint must belong to this identity.
void save(const std::filesystem::path&, std::string_view identity, const doja::Bytes&);

} // namespace trainman::checkpoint
