#include "trainman/launch.hpp"
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#elif !defined(TRAINMAN_DEVICE)
#include <cstdlib>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace trainman {
std::string quote_argument(const std::string& s) {
    if (!s.empty() && s.find_first_of(" \t\"") == std::string::npos) return s;
    std::string out = "\"";
    std::size_t slashes = 0;
    for (const char c : s) {
        if (c == '\\') { ++slashes; continue; }
        out.append(c == '"' ? 2 * slashes + 1 : slashes, '\\');              // backslashes count double before a quotation mark only
        slashes = 0;
        out += c;
    }
    out.append(2 * slashes, '\\');
    return out + '"';
}
#if defined(TRAINMAN_DEVICE)
bool start_program(const std::filesystem::path&, const std::vector<std::string>&) { return false; }
#elif defined(_WIN32)
bool start_program(const std::filesystem::path& program, const std::vector<std::string>& arguments) {
    std::wstring line = std::filesystem::u8path(quote_argument(program.u8string())).wstring();
    for (const auto& a : arguments) {
        const std::string q = quote_argument(a);
        const int n = MultiByteToWideChar(CP_UTF8, 0, q.data(), int(q.size()), nullptr, 0);
        std::wstring w(std::size_t(n), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, q.data(), int(q.size()), w.data(), n);
        line += L' ' + w;
    }
    STARTUPINFOW start{};
    start.cb = sizeof start;
    PROCESS_INFORMATION made{};
    if (!CreateProcessW(program.wstring().c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &start, &made)) return false;
    CloseHandle(made.hThread);
    CloseHandle(made.hProcess);
    return true;
}
#else
bool start_program(const std::filesystem::path& program, const std::vector<std::string>& arguments) {
    if (access(program.c_str(), X_OK) != 0) return false;
    std::vector<char*> argv{const_cast<char*>(program.c_str())};
    for (const auto& a : arguments) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);
    const pid_t child = fork();
    if (child < 0) return false;
    if (child == 0) {                                                        // twice, so that nobody has to wait for it
        if (fork() == 0) { execv(argv[0], argv.data()); _exit(127); }
        _exit(0);
    }
    int status = 0;
    waitpid(child, &status, 0);
    return true;
}
#endif
}  // namespace trainman
