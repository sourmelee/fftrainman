#include "trainman/mobile_import.hpp"
#include "trainman/mfi_preview.hpp"
#include <iostream>

int run_checkpoint_demo(const std::filesystem::path&);

namespace {
int run(const std::vector<std::filesystem::path>& args) {
    if (args.size() == 3 && args[1] == "--checkpoint-demo")
        return run_checkpoint_demo(args[2]);
    if (args.size() == 4 && args[1] == "--render-mfi-preview") {
        try {
            const auto input = trainman::doja::read_local_file(args[2], 4 * 1024 * 1024);
            const auto preview = trainman::doja::render_mfi_preview(input);
            trainman::doja::write_mfi_preview_wav(args[3], preview);
            std::cout << "Wrote diagnostic tones (" << preview.samples.size() << " samples at "
                      << preview.sample_rate << " Hz). Note plan: " << preview.plan_stop_reason;
            if (preview.duration_capped)
                std::cout << ". Limited to 30 seconds";
            std::cout << ".\n";
            return 0;
        } catch (const std::exception& error) {
            std::cerr << "MFi preview failed: " << error.what() << '\n';
            return 1;
        }
    }
    if (args.size() == 5 && args[1] == "--inspect-mobile") {
        trainman::doja::NativeMobileImporter importer;
        const auto result = importer.inspect({args[2].u8string(), args[3].u8string(), args[4].u8string()});
        if (result.supported) {
            std::cout << "Mobile containers validated. No files were changed. Gameplay is not yet available.\n";
            return 0;
        }
        std::cerr << (result.diagnostic == "invalid_resources_detected"
            ? "One or more Mobile resources are damaged. No files were changed.\n"
            : "Mobile inputs could not be validated. No files were changed.\n");
        return 1;
    }
    if (args.size() != 1) {
        std::cerr << "Use --inspect-mobile JAR JAM SCRATCHPAD_DIRECTORY, --checkpoint-demo FILE.ftc, "
                     "or --render-mfi-preview INPUT.mld OUTPUT.wav\n";
        return 2;
    }
    std::cout << "FFTrainman " << trainman::version
              << "\nDoJa preservation foundation; no playable Mobile implementation.\n"
              << "Defaults: Japanese, episodic, Android restoration disabled.\n"
              << "Native seeded RNG verified separately; gameplay verification is pending.\n"
              << "Inspect local files: --inspect-mobile JAR JAM SCRATCHPAD_DIRECTORY\n"
              << "Try an original checkpoint demo: --checkpoint-demo FILE.ftc\n"
              << "Render MFi diagnostic tones: --render-mfi-preview INPUT.mld OUTPUT.wav\n";
    return 0;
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
