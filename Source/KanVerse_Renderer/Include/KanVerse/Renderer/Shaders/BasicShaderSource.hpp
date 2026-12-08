/**
 * @file BasicShaderSource.hpp
 * @brief Embedded Metal Shading Language (MSL) source for textured 3D rendering.
 *
 * Provides a compile-time string view containing vertex and fragment shaders
 * decoding 64-byte PNTT Vertex structs from buffer(0), Uniforms (MVP + tint)
 * from buffer(1), and sampling texture(0) / sampler(0) in the fragment stage.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <string_view>

namespace KanVerse::Renderer::Shaders {

/// Embedded MSL source string for the textured 3D MVP geometry pipeline.
inline constexpr std::string_view k_basic_shader_source = R"metal(
#include <metal_stdlib>
using namespace metal;

struct Vertex {
  float3 position;
  float3 normal;
  float2 uv;
  float3 tangent;
};

struct Uniforms {
  float4x4 mvp;
  float4 color;
};

struct RasterizerData {
  float4 position [[position]];
  float3 normal;
  float2 uv;
  float4 color;
};

vertex RasterizerData vertex_main(uint vertexID [[vertex_id]],
                                  constant Vertex* vertices [[buffer(0)]],
                                  constant Uniforms& uniforms [[buffer(1)]]) {
  RasterizerData out;
  out.position = uniforms.mvp * float4(vertices[vertexID].position, 1.0);
  out.normal = vertices[vertexID].normal;
  out.uv = vertices[vertexID].uv;
  out.color = uniforms.color;
  return out;
}

fragment float4 fragment_main(RasterizerData in [[stage_in]],
                              texture2d<float> albedo_tex [[texture(0)]],
                              sampler albedo_samp [[sampler(0)]]) {
  const float4 tex_color = albedo_tex.sample(albedo_samp, in.uv);
  const float3 n = normalize(in.normal);
  const float3 light_dir = normalize(float3(0.4, 0.8, 0.5));
  const float ndotl = max(dot(n, light_dir), 0.25);
  return float4(tex_color.rgb * in.color.rgb * ndotl, tex_color.a * in.color.a);
}
)metal";

} // namespace KanVerse::Renderer::Shaders
