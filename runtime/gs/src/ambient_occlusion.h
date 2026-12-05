#pragma once
#include "gsr/gsr.h"
#include "gsr/scene_guide_camera.h"

#include <cmath>
#include <cstdio>

namespace gsr::ambient_occlusion {

struct Constants {
    uint32_t width, height, mode, pad;
    float centreX, centreY, focalX, focalY;
    float farDepth, nearSpan, padZ[2];
};

inline void noteApplied(AmbientOcclusion& previous, AmbientOcclusion mode, const Constants& k) {
    if (previous == mode)
        return;
    previous = mode;
    std::fprintf(stderr, "[ambient-occlusion] %s world pass %ux%u\n", mode == AmbientOcclusion::Ssao ? "SSAO" : "HBAO",
                 k.width, k.height);
}

inline bool setup(Constants& k, AmbientOcclusion mode, const SceneGuideCamera& camera, const float* xy, float zmax,
                  uint32_t width, uint32_t height, float jitterX, float jitterY) {
    if (!camera.frameWidth || !camera.frameHeight || !width || !height || zmax <= 0 ||
        (camera.flags & SceneGuideCamera::InfiniteFar) == 0)
        return false;
    const float sx = static_cast<float>(width) / (16.0f * camera.frameWidth);
    const float sy = static_cast<float>(height) / (16.0f * camera.frameHeight);
    k = {width,
         height,
         static_cast<uint32_t>(mode),
         0,
         (camera.viewportOffset[0] - xy[0]) * sx + jitterX,
         (camera.viewportOffset[1] - xy[1]) * sy + jitterY,
         std::fabs(camera.viewportScale[0] * camera.projectionScale[0] * sx),
         std::fabs(camera.viewportScale[1] * camera.projectionScale[1] * sy),
         16.0f * camera.viewportOffset[2] / zmax,
         16.0f * camera.viewportScale[2] * camera.nearPlane / zmax,
         {}};
    return std::isfinite(k.centreX) && std::isfinite(k.centreY) && std::isfinite(k.focalX) && std::isfinite(k.focalY) &&
           std::isfinite(k.farDepth) && std::isfinite(k.nearSpan) && k.focalX > 0 && k.focalY > 0 && k.nearSpan > 0;
}

// Estimate the surface tangent from the nearer depth derivative on each axis. SSAO averages nearby occluders;
// HBAO keeps the highest weighted horizon above the tangent on each ray. Both fade at discontinuities outside the
// world-space radius and leave pixels with no geometry untouched.
inline constexpr char hlsl[] = R"HLSL(
cbuffer Ao : register(b0) { uint4 dims; float4 camera; float4 zmap; };
Texture2D<float> Depth : register(t0);
static const float reach = 900.0;
float3 positionAt(int2 p) {
    p = clamp(p, int2(0,0), int2(dims.xy) - 1);
    float z = zmap.y / max(1e-8, Depth.Load(int3(p, 0)) - zmap.x);
    return float3((float2(p) + 0.5 - camera.xy) * z / camera.zw, z);
}
float4 main(float4 pixel : SV_Position) : SV_Target {
    int2 p = int2(pixel.xy);
    float3 center = positionAt(p);
    float2 radius = min(72.0, reach * camera.zw / center.z);
    if (min(radius.x, radius.y) < 2.0) return 0;
    float3 l = center - positionAt(p - int2(1,0));
    float3 r = positionAt(p + int2(1,0)) - center;
    float3 u = center - positionAt(p - int2(0,1));
    float3 d = positionAt(p + int2(0,1)) - center;
    float3 n = cross(abs(u.z) < abs(d.z) ? u : d, abs(l.z) < abs(r.z) ? l : r);
    if (dot(n,n) < 1e-12) return 0;
    n = normalize(n);
    int steps = dims.z == 2 ? 4 : 2;
    float occ = 0;
    [unroll] for (int i = 0; i < 8; ++i) {
        float angle = (i + 0.5) * 0.7853981634;
        float2 dir = float2(cos(angle), sin(angle));
        float horizon = 0;
        for (int j = 1; j <= steps; ++j) {
            int2 q = p + int2(round(dir * radius * (float(j) / steps)));
            if (any(q < 0) || any(q >= int2(dims.xy))) continue;
            float3 delta = positionAt(q) - center;
            float dist = length(delta);
            float sine = saturate((dot(n, delta) - 8.0) / max(1.0, dist));
            float weight = saturate(1.0 - dist / reach);
            float sampleOcclusion = sine * weight;
            if (dims.z == 2) horizon = max(horizon, sampleOcclusion);
            else horizon += sampleOcclusion / steps;
        }
        occ += horizon;
    }
    return float4(0, 0, 0, min(0.45, occ * (dims.z == 2 ? 0.23 : 0.30)));
}
)HLSL";

inline constexpr char wgsl[] = R"WGSL(
struct Ao { dims: vec4u, camera: vec4f, zmap: vec4f }
@group(0) @binding(0) var<uniform> ao: Ao;
@group(0) @binding(8) var Depth: texture_2d<f32>;
const reach = 900.0;
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f {
    let p = array(vec2f(-1.0, -1.0), vec2f(3.0, -1.0), vec2f(-1.0, 3.0));
    return vec4f(p[i], 0.0, 1.0);
}
fn positionAt(pixel: vec2i) -> vec3f {
    let p = clamp(pixel, vec2i(0), vec2i(ao.dims.xy) - 1);
    let z = ao.zmap.y / max(1e-8, textureLoad(Depth, p, 0).x - ao.zmap.x);
    return vec3f((vec2f(p) + 0.5 - ao.camera.xy) * z / ao.camera.zw, z);
}
@fragment fn fs(@builtin(position) pixel: vec4f) -> @location(0) vec4f {
    let p = vec2i(pixel.xy);
    let center = positionAt(p);
    let radius = min(vec2f(72.0), reach * ao.camera.zw / center.z);
    if (min(radius.x, radius.y) < 2.0) { return vec4f(0); }
    let l = center - positionAt(p - vec2i(1,0));
    let r = positionAt(p + vec2i(1,0)) - center;
    let u = center - positionAt(p - vec2i(0,1));
    let d = positionAt(p + vec2i(0,1)) - center;
    let normal = cross(select(d, u, abs(u.z) < abs(d.z)), select(r, l, abs(l.z) < abs(r.z)));
    if (dot(normal, normal) < 1e-12) { return vec4f(0); }
    let n = normalize(normal);
    let hbao = ao.dims.z == 2;
    let steps = select(2, 4, hbao);
    var occ = 0.0;
    for (var i = 0; i < 8; i++) {
        let angle = (f32(i) + 0.5) * 0.7853981634;
        let dir = vec2f(cos(angle), sin(angle));
        var horizon = 0.0;
        for (var j = 1; j <= steps; j++) {
            let q = p + vec2i(round(dir * radius * (f32(j) / f32(steps))));
            if (any(q < vec2i(0)) || any(q >= vec2i(ao.dims.xy))) { continue; }
            let delta = positionAt(q) - center;
            let dist = length(delta);
            let sine = saturate((dot(n, delta) - 8.0) / max(1.0, dist));
            let weight = saturate(1.0 - dist / reach);
            let sampleOcclusion = sine * weight;
            if (hbao) { horizon = max(horizon, sampleOcclusion); }
            else { horizon += sampleOcclusion / f32(steps); }
        }
        occ += horizon;
    }
    return vec4f(0, 0, 0, min(0.45, occ * select(0.30, 0.23, hbao)));
}
)WGSL";

} // namespace gsr::ambient_occlusion
