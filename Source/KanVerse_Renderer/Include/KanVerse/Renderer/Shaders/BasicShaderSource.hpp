/**
 * @file BasicShaderSource.hpp
 * @brief Embedded Metal Shading Language (MSL) source for basic 2D/3D rendering.
 *
 * Provides a compile-time string view containing vertex and fragment shaders
 * decoding the interleaved Vertex struct (position + color) from buffer(0).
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

struct Vertex {
  float3 position;
  float4 color;
};

struct RasterizerData {
  float4 position [[position]];
  float4 color;
};

vertex RasterizerData vertex_main(uint vertexID [[vertex_id]],
                                  constant Vertex* vertices [[buffer(0)]]) {
  RasterizerData out;
  out.position = float4(vertices[vertexID].position, 1.0);
  out.color = vertices[vertexID].color;
  return out;
}

fragment float4 fragment_main(RasterizerData in [[stage_in]]) {
  return in.color;
}
)metal";

} // namespace KanVerse::Renderer::Shaders
