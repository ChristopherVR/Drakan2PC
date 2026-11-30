#include "drakan_config.h"

#include <cassert>

namespace {
// Model a configuration read from another translation unit before main().
const bool deepLogging = drakan_cfg::deepLoggingEnabled();
} // namespace

int main() {
    assert(deepLogging);
    drakan_cfg::load();
    assert(drakan_cfg::getBool("general", "deep_logging", nullptr, false));
}
