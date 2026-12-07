#if defined(__ANDROID__)
#include <android/asset_manager.h>
#include <android_native_app_glue.h>
#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <unistd.h>
#include <vector>

#include "hle/IsoFs.h"

extern "C" android_app* GetAndroidApp();

namespace {
class ApkDisc final : public hle::IsoSource {
public:
    ApkDisc(int fd, off64_t start, off64_t length) : fd_(fd), start_(start), size_(length) {}
    ~ApkDisc() override { close(fd_); }

    bool readAt(hle::u64 offset, void* destination, size_t size) const override {
        if (offset > size_ || size > size_ - offset)
            return false;
        auto* next = static_cast<char*>(destination);
        while (size) {
            const auto count = pread64(fd_, next, size, start_ + static_cast<off64_t>(offset));
            if (count < 0 && errno == EINTR)
                continue;
            if (count <= 0)
                return false;
            next += count;
            offset += count;
            size -= count;
        }
        return true;
    }

private:
    int fd_;
    off64_t start_;
    hle::u64 size_;
};
} // namespace

std::vector<uint8_t> drakanReadAndroidAsset(const char* name) {
    auto* assets = GetAndroidApp()->activity->assetManager;
    const std::unique_ptr<AAsset, decltype(&AAsset_close)> asset(AAssetManager_open(assets, name, AASSET_MODE_BUFFER),
                                                                 AAsset_close);
    if (!asset)
        return {};
    const auto* bytes = static_cast<const uint8_t*>(AAsset_getBuffer(asset.get()));
    return bytes ? std::vector<uint8_t>(bytes, bytes + AAsset_getLength(asset.get())) : std::vector<uint8_t>{};
}

bool drakanOpenAndroidDisc(hle::IsoFs& iso, std::string* error) {
    auto* assets = GetAndroidApp()->activity->assetManager;
    AAsset* disc = AAssetManager_open(assets, "game.iso", AASSET_MODE_RANDOM);
    off64_t start = 0, length = 0;
    const int fd = disc ? AAsset_openFileDescriptor64(disc, &start, &length) : -1;
    if (disc)
        AAsset_close(disc);
    if (fd < 0) {
        *error = "the APK must contain a stored game.iso asset";
        return false;
    }
    return iso.openSource(std::make_shared<ApkDisc>(fd, start, length), error);
}

void drakanConfigureAndroidData() {
    const auto* app = GetAndroidApp();
    const std::filesystem::path data = app->activity->internalDataPath;
    const auto cache = data / "cache";
    const auto card = data / "mc0";
    std::filesystem::create_directories(cache);
    std::filesystem::create_directories(card);
    std::filesystem::current_path(data);
    setenv("DRAKAN_INI", (data / "drakan.ini").c_str(), 1);
    setenv("DRAKAN_INPUT_INI", (data / "drakan_input.ini").c_str(), 1);
    setenv("DRAKAN_MEMCARD_DIR", card.c_str(), 1);
    setenv("DRAKAN_SKIP_INTRO_VIDEOS", "1", 0);
    setenv("DRAKAN_SKIP_MEMCARD_WARNING", "1", 0);
    setenv("DRAKAN_PAUSE_UNFOCUSED", "1", 0);
    if (const char* external = app->activity->externalDataPath; external && *external) {
        const auto textures = std::filesystem::path(external) / "textures";
        std::error_code error;
        if (std::filesystem::is_directory(textures, error))
            setenv("DRAKAN_ANDROID_TEXTURE_DIR", textures.c_str(), 1);
    }
    setenv("TMPDIR", cache.c_str(), 1);
    setenv("DRAKAN_ANDROID_DATA_DIR", data.c_str(), 1);
}
#endif
