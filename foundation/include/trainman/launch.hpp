#pragma once
// Starts another program and does not wait for it.
#include <filesystem>
#include <string>
#include <vector>

namespace trainman {
// `arguments` in UTF-8, without the program's own name. False when it cannot be started.
bool start_program(const std::filesystem::path& program, const std::vector<std::string>& arguments);
// One argument as a Windows command line needs it (CommandLineToArgvW reads it back).
std::string quote_argument(const std::string&);
}  // namespace trainman
