#if defined(__ANDROID__)
#include <android_native_app_glue.h>
#include <cstdlib>
#include <filesystem>

extern "C" android_app* GetAndroidApp();

void drakanConfigureAndroidData() {
    const auto* app = GetAndroidApp();
    const std::filesystem::path data = app->activity->internalDataPath;
    const auto cache = data / "cache";
    const auto card = data / "mc0";
    std::filesystem::create_directories(cache);
    std::filesystem::create_directories(card);
    std::filesystem::current_path(data);
    setenv("DRAKAN_ANDROID_DATA_DIR", data.c_str(), 1);
    setenv("DRAKAN_ISO", (data / "game.iso").c_str(), 1);
    setenv("DRAKAN_INI", (data / "drakan.ini").c_str(), 1);
    setenv("DRAKAN_INPUT_INI", (data / "drakan_input.ini").c_str(), 1);
    setenv("DRAKAN_MEMCARD_DIR", card.c_str(), 1);
    setenv("DRAKAN_SKIP_INTRO_VIDEOS", "1", 0);
    setenv("DRAKAN_SKIP_MEMCARD_WARNING", "1", 0);
    setenv("DRAKAN_PAUSE_UNFOCUSED", "1", 0);
    setenv("TMPDIR", cache.c_str(), 1);
}
#endif
