/**
 * @file BasicShaderSource.hpp
 * @brief Embedded Metal Shading Language (MSL) source for basic 2D/3D rendering.
 *
 * Provides a compile-time string view containing vertex and fragment shaders
 * supporting 3D position and RGBA vertex color inputs for runtime compilation
 * via MetalPipeline.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <string_view>

namespace KanVerse::Renderer::Shaders {

/// Embedded MSL source string for the basic colored geometry pipeline.
inline constexpr std::string_view k_basic_shader_source = R"metal(
#include <metal_stdlib>
using namespace metal;

struct VertexInput {
  float3 position [[attribute(0)]];
  float4 color    [[attribute(1)]];
};

struct RasterizerData {
  float4 position [[position]];
  float4 color;
};

vertex RasterizerData vertex_main(uint vertexID [[vertex_id]],
                                  constant float3* positions [[buffer(0)]],
                                  constant float4* colors [[buffer(1)]]) {
  RasterizerData out;
  out.position = float4(positions[vertexID], 1.0);
  out.color = colors[vertexID];
  return out;
}

fragment float4 fragment_main(RasterizerData in [[stage_in]]) {
  return in.color;
}
)metal";

} // namespace KanVerse::Renderer::Shaders
