#include "gsr/gsr.h"

// The release build has no disc-derived objects. Link the same ARM64 GS and wgpu-native archives independently.
int main() {
    gsr::Config config;
    config.api = gsr::Config::Api::WebGpu;
    config.gpuApi = gsr::Config::GpuApi::Vulkan;
    return gsr::Renderer::create(config) ? 0 : 1;
}
