#pragma once
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace trainman {
inline constexpr const char* version = "0.0.1";
enum class Evidence { MobileVerified, MobileStatic, MobileAsset, MobileReconstructed,
    SharedVerified, AndroidFallback, Hypothesis, Enhancement, Unknown };
enum class Language { Japanese, English };
enum class Campaign { Episodic, Continuous };
struct Configuration {
    Language language = Language::Japanese;
    Campaign campaign = Campaign::Episodic;
    bool android_restoration = false;
    bool enhanced_presentation = false;
};
struct Provenance {
    Evidence evidence = Evidence::Unknown;
    std::string source_revision;
    std::string contract;
    std::string limitations;
};
inline bool permits(const Configuration& config, Evidence evidence) {
    return evidence != Evidence::AndroidFallback || config.android_restoration;
}
// Account before allocation. No assumptions about the eventual console budget.
class MemoryBudget {
    std::size_t limit_, used_ = 0;
public:
    explicit MemoryBudget(std::size_t limit) : limit_(limit) {}
    bool reserve(std::size_t bytes) {
        if (bytes > limit_ - used_) return false;
        used_ += bytes;
        return true;
    }
    void release(std::size_t bytes) {
        if (bytes > used_) throw std::invalid_argument("budget underflow");
        used_ -= bytes;
    }
    std::size_t used() const { return used_; }
};
struct Frame {
    std::uint32_t width = 240, height = 320;
    std::vector<std::uint32_t> argb;
};
class Renderer {
public:
    virtual ~Renderer() = default;
    virtual void present(const Frame&) = 0;
};
struct MobileImportRequest {
    std::string jar, jam, scratchpad_directory;
};
struct ImportResult {
    bool supported = false;
    Provenance provenance;
    std::string diagnostic = "Mobile importer pending inventory; no game data loaded";
};
class MobileImporter {
public:
    virtual ~MobileImporter() = default;
    virtual ImportResult inspect(const MobileImportRequest&) = 0;
};
} // namespace trainman
