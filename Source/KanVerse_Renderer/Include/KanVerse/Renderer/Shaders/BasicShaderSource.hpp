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

/// Embedded MSL source string for forward Blinn-Phong lighting with 3x3 PCF shadows.
inline constexpr std::string_view k_forward_lighting_shader_source = R"metal(
#include <metal_stdlib>
using namespace metal;

struct Vertex {
  float3 position;
  float3 normal;
  float2 uv;
  float3 tangent;
};

struct ObjectUniforms {
  float4x4 mvp;
  float4x4 model;
  float4 color;
};

struct DirectionalLightData {
  float4 direction;
  float4 color;
  float intensity;
  float padding_[3];
};

struct PointLightData {
  float4 position;
  float4 color;
  float intensity;
  float radius;
  float falloff;
  float padding_;
};

struct LightingUniforms {
  DirectionalLightData dir_light;
  PointLightData point_lights[32];
  float4x4 light_view_proj;
  float4 camera_position;
  uint point_light_count;
  uint debug_mode;
  float padding_[2];
};

struct RasterizerData {
  float4 position [[position]];
  float3 world_pos;
  float3 world_normal;
  float2 uv;
  float4 color;
};

vertex RasterizerData forward_vertex_main(uint vertexID [[vertex_id]],
                                          constant Vertex* vertices [[buffer(0)]],
                                          constant ObjectUniforms& obj [[buffer(1)]]) {
  const Vertex v = vertices[vertexID];
  const float4 world_p = obj.model * float4(v.position, 1.0);

  RasterizerData out;
  out.position = obj.mvp * float4(v.position, 1.0);
  out.world_pos = world_p.xyz;
  out.world_normal = normalize((obj.model * float4(v.normal, 0.0)).xyz);
  out.uv = v.uv;
  out.color = obj.color;
  return out;
}

static float compute_shadow_factor(float3 world_pos,
                                   float3 normal,
                                   float3 light_dir_to_sun,
                                   float4x4 light_view_proj,
                                   depth2d<float> shadow_map,
                                   sampler shadow_samp) {
  const float4 light_clip = light_view_proj * float4(world_pos, 1.0);
  if (light_clip.w <= 0.0001) {
    return 1.0;
  }

  const float3 ndc = light_clip.xyz / light_clip.w;
  const float2 shadow_uv = float2(ndc.x * 0.5 + 0.5, 0.5 - ndc.y * 0.5);
  const float current_depth = ndc.z;

  if (shadow_uv.x < 0.0 || shadow_uv.x > 1.0 ||
      shadow_uv.y < 0.0 || shadow_uv.y > 1.0 ||
      current_depth < 0.0 || current_depth > 1.0) {
    return 1.0;
  }

  const float ndotl = max(dot(normal, light_dir_to_sun), 0.0);
  const float bias = max(0.005 * (1.0 - ndotl), 0.001);
  const float2 texel_size = 1.0 / float2(shadow_map.get_width(), shadow_map.get_height());

  float shadow_sum = 0.0;
  for (int y = -1; y <= 1; ++y) {
    for (int x = -1; x <= 1; ++x) {
      const float2 offset = float2(float(x), float(y)) * texel_size;
      shadow_sum += shadow_map.sample_compare(
        shadow_samp,
        shadow_uv + offset,
        current_depth - bias);
    }
  }
  return shadow_sum / 9.0;
}

fragment float4 forward_fragment_main(RasterizerData in [[stage_in]],
                                      constant LightingUniforms& lights [[buffer(2)]],
                                      texture2d<float> albedo_tex [[texture(0)]],
                                      sampler albedo_samp [[sampler(0)]],
                                      depth2d<float> shadow_map [[texture(1)]],
                                      sampler shadow_samp [[sampler(1)]]) {
  const float4 tex_color = albedo_tex.sample(albedo_samp, in.uv);
  const float3 albedo = tex_color.rgb * in.color.rgb;
  const float alpha = tex_color.a * in.color.a;
  const float3 n = normalize(in.world_normal);

  if (lights.debug_mode == 1u) {
    return float4(n * 0.5 + 0.5, 1.0);
  }

  if (lights.debug_mode == 2u) {
    return float4(albedo, alpha);
  }

  if (lights.debug_mode == 3u) {
    const float4 lc = lights.light_view_proj * float4(in.world_pos, 1.0);
    const float3 ndc = lc.xyz / max(lc.w, 0.0001);
    const float2 suv = float2(ndc.x * 0.5 + 0.5, 0.5 - ndc.y * 0.5);
    const float d = shadow_map.sample(shadow_samp, clamp(suv, 0.0, 1.0));
    return float4(float3(d), 1.0);
  }

  const float3 view_dir = normalize(lights.camera_position.xyz - in.world_pos);
  const float3 sun_dir = normalize(-lights.dir_light.direction.xyz);
  const float sun_ndotl = max(dot(n, sun_dir), 0.0);
  const float3 sun_half = normalize(sun_dir + view_dir);
  const float sun_spec = pow(max(dot(n, sun_half), 0.0), 32.0);

  const float shadow = compute_shadow_factor(
    in.world_pos,
    n,
    sun_dir,
    lights.light_view_proj,
    shadow_map,
    shadow_samp);

  const float3 ambient = albedo * 0.16;
  float3 total_light = ambient +
    shadow * lights.dir_light.color.rgb * lights.dir_light.intensity *
    (albedo * sun_ndotl + float3(0.35) * sun_spec);

  const uint count = min(lights.point_light_count, 32u);
  for (uint i = 0u; i < count; ++i) {
    const PointLightData pl = lights.point_lights[i];
    const float3 to_light = pl.position.xyz - in.world_pos;
    const float dist = length(to_light);
    if (dist >= pl.radius || dist <= 0.0001) {
      continue;
    }

    const float3 l_dir = to_light / dist;
    const float ratio = dist / max(pl.radius, 0.001);
    const float smooth_cutoff = clamp(1.0 - ratio * ratio, 0.0, 1.0);
    const float attenuation = (smooth_cutoff * smooth_cutoff) /
      (1.0 + pl.falloff * dist * dist);

    const float p_ndotl = max(dot(n, l_dir), 0.0);
    const float3 p_half = normalize(l_dir + view_dir);
    const float p_spec = pow(max(dot(n, p_half), 0.0), 32.0);

    total_light += pl.color.rgb * pl.intensity * attenuation *
      (albedo * p_ndotl + float3(0.35) * p_spec);
  }

  return float4(total_light, alpha);
}
)metal";

} // namespace KanVerse::Renderer::Shaders
