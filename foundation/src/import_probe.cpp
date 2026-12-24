#include "trainman/mobile_import.hpp"
#include <iostream>

namespace {
void quoted(const std::string& value) {
    static constexpr char hex[] = "0123456789abcdef";
    std::cout << '"';
    for (unsigned char c : value) {
        if (c == '"' || c == '\\') std::cout << '\\' << static_cast<char>(c);
        else if (c < 32) std::cout << "\\u00" << hex[c >> 4] << hex[c & 15];
        else std::cout << static_cast<char>(c);
    }
    std::cout << '"';
}
void resources(const std::vector<trainman::doja::Resource>& files) {
    std::cout << '[';
    bool first = true;
    for (const auto& file : files) {
        if (!first) std::cout << ',';
        first = false;
        std::cout << "{\"name\":"; quoted(file.name);
        std::cout << ",\"declared_size\":" << file.declared_size << ",\"decoded_size\":" << file.data.size()
                  << ",\"valid\":" << (file.valid ? "true" : "false") << ",\"crc32\":";
        if (file.valid) std::cout << trainman::doja::crc32(file.data); else std::cout << "null";
        std::cout << ",\"error\":"; quoted(file.error); std::cout << '}';
    }
    std::cout << ']';
}
void scratchpad(const trainman::doja::Scratchpad& sp) {
    std::cout << "{\"app_data_version\":" << unsigned(sp.app_data_version)
              << ",\"sync_flag\":" << unsigned(sp.sync_flag) << ",\"resources\":";
    resources(sp.resources); std::cout << '}';
}
int run(const std::vector<std::filesystem::path>& args) {
    using namespace trainman::doja;
    try {
        if (args.size() == 3 && args[1] == "--zip") {
            resources(read_zip(read_local_file(args[2], ImportLimits{}.archive_bytes)));
        } else if (args.size() == 3 && args[1] == "--sp") {
            scratchpad(read_scratchpad(read_local_file(args[2], scratchpad_limit)));
        } else if (args.size() >= 5 && args[1] == "--inputs") {
            const auto report = inspect_mobile(args[2], args[3], {args.begin() + 4, args.end()});
            std::cout << "{\"jar_entries\":" << report.jar_entries << ",\"classes\":" << report.classes
                      << ",\"resources_valid\":" << (report.resources_valid ? "true" : "false")
                      << ",\"scratchpads\":[";
            for (std::size_t i = 0; i < report.scratchpads.size(); ++i) {
                if (i) std::cout << ',';
                std::cout << "{\"file\":"; quoted(report.scratchpads[i].first);
                std::cout << ",\"container\":"; scratchpad(report.scratchpads[i].second); std::cout << '}';
            }
            std::cout << "]}";
        } else { std::cerr << "Use --zip FILE, --sp FILE, or --inputs JAR JAM SP...\n"; return 2; }
        std::cout << '\n';
        // Partial SP recovery is reported per resource, not represented as a
        // fatal parser failure. Callers must inspect resources_valid/valid.
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Import rejected: " << error.what() << '\n';
        return 1;
    }
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    std::vector<std::filesystem::path> args;
    for (int i = 0; i < argc; ++i) args.emplace_back(argv[i]);
    return run(args);
}
#else
int main(int argc, char** argv) {
    std::vector<std::filesystem::path> args;
    for (int i = 0; i < argc; ++i) args.push_back(std::filesystem::u8path(argv[i]));
    return run(args);
}
#endif
