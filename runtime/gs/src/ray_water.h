#pragma once
#include "nr_guides.h"
#include "ray_scene.h"
#include <functional>
#include <memory>
#include <span>
#include <string>

namespace gsr::surface {
// GSR_VERTEX_SURFACE=gpu (surface_gpu.h): frame triangles that a compute pass builds on the GPU into a buffer the ray
// pass shares, so their vertices never come back to the CPU. `write` runs on the D3D11 thread inside submit(), before
// the pass's inputs are produced: it fills `out` (an R32_UINT view of the shared `texture`, laid out as
// GpuSurfaceLayout{slots}) for this pass, with the pass's camera origin and texture count. False: the pass goes on
// without them.
struct GpuFrameTriangles {
    uint32_t slots = 0;
    std::function<bool(ID3D11UnorderedAccessView* out, ID3D11Texture2D* texture, Point origin, uint32_t textures)>
        write;
};

// DXR 1.1 rays intersect resident pre-cull terrain plus submitted object geometry.
// Object/alpha-tested coverage remains partial; water visibility comes from
// the current native water draws rather than unculling distant water into view.
//
// submit() validates its inputs and orders the D3D11 side of the frame (input copies, then a GPU wait for the ray
// result and the output copy) on the calling thread, the only thread that uses the D3D11 context. Packing, uploads
// and the D3D12 recording/submission run on an internal thread, in submission order; the D3D11 context waits for
// each result on the GPU, never on the CPU.
class RayWater {
public:
    RayWater(ID3D11Device*, ID3D11DeviceContext*);
    ~RayWater();
    bool ready() const;
    // Last completed pass (or failure). Asynchronous passes may still be running; finish() waits for them.
    std::string status() const;
    // Resident level geometry that each pass adds before its per-frame triangles. Positions must not change
    // without a new geometryVersion; any attribute change needs a new attributeVersion. Its acceleration
    // structures persist between frames. setStaticWorld copies the triangles when a version changes;
    // shareStaticWorld keeps the (immutable) vector alive while passes use it.
    void setStaticWorld(std::span<const Triangle> triangles, uint64_t geometryVersion, uint64_t attributeVersion);
    // topologyVersion changes when the resident mesh is replaced. Position-only updates keep the same topology.
    // `changed`: the triangle indices whose attributes may differ from the previous call's version (the same geometry),
    // so a pass repacks only those; null when unknown (every triangle is compared).
    void shareStaticWorld(std::shared_ptr<const std::vector<Triangle>> triangles, uint64_t geometryVersion,
                          uint64_t attributeVersion, uint64_t topologyVersion,
                          const std::vector<uint32_t>* changed = nullptr);
    // Asynchronous pass. Takes this frame's triangles out of `triangles` (left empty, with recycled capacity).
    // Returns false (and changes nothing) when the pass is bypassed or the renderer has faulted.
    bool submit(ID3D11Texture2D* color, ID3D11Texture2D* depth, ID3D11Texture2D* output,
                const nr::guides::FrameConstants&, std::vector<Triangle>& triangles, float seconds, bool reflections,
                std::span<const Texture> textures, std::shared_ptr<const SceneModels> models,
                const RayOptions& options = {}, const GpuFrameTriangles* gpu = nullptr);
    // Synchronous convenience form: copies the triangles and returns after the pass has been submitted.
    bool render(ID3D11Texture2D* color, ID3D11Texture2D* depth, ID3D11Texture2D* output,
                const nr::guides::FrameConstants&, std::span<const Triangle>, float seconds, bool reflections,
                std::span<const Texture> textures = {}, const SceneModels* models = nullptr,
                const RayOptions& options = {});
    // Waits until every submitted pass has been recorded and submitted to the GPU.
    void finish();

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
} // namespace gsr::surface
