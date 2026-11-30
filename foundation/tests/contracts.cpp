#include "trainman/foundation.hpp"
#include <limits>
int main() {
    using namespace trainman;
    Configuration config;
    if (config.language != Language::Japanese || config.campaign != Campaign::Episodic
        || permits(config, Evidence::AndroidFallback)) return 1;
    config.android_restoration = true;
    if (!permits(config, Evidence::AndroidFallback)) return 2;
    MemoryBudget budget(16);
    if (!budget.reserve(16) || budget.reserve(1) || budget.reserve(std::numeric_limits<std::size_t>::max())) return 3;
    budget.release(16);
    try { budget.release(1); return 4; } catch (const std::invalid_argument&) {}
    if (budget.used() != 0 || !budget.reserve(8)) return 5;
}
