/**
 * @file InfiniteGrid.metal
 * @brief Anti-aliased procedural XZ infinite grid shader with XYZ axis highlights.
 */

#include <metal_stdlib>
using namespace metal;

struct GridUniforms {
  float4x4 view_proj;
  float4x4 inv_view_proj;
  float4 camera_pos;
};

struct GridVertexOut {
  float4 position [[position]];
  float3 near_point;
  float3 far_point;
};

struct GridFragOut {
  float4 color [[color(0)]];
  float depth [[depth(any)]];
};

static float3 unproject_point(float x, float y, float z, float4x4 inv_vp) {
  const float4 unprojected = inv_vp * float4(x, y, z, 1.0);
  return unprojected.xyz / unprojected.w;
}

vertex GridVertexOut grid_vertex_main(uint vertexID [[vertex_id]],
                                      constant GridUniforms& uniforms [[buffer(1)]]) {
  constexpr float2 ndc_positions[3] = {
    float2(-1.0, -1.0),
    float2( 3.0, -1.0),
    float2(-1.0,  3.0)
  };

  const float2 p = ndc_positions[vertexID];
  GridVertexOut out;
  out.position = float4(p, 0.0, 1.0);
  out.near_point = unproject_point(p.x, p.y, 0.0, uniforms.inv_view_proj);
  out.far_point = unproject_point(p.x, p.y, 1.0, uniforms.inv_view_proj);
  return out;
}

static float4 evaluate_grid(float3 world_pos, float scale, bool draw_axes) {
  const float2 coord = world_pos.xz * scale;
  const float2 derivative = fwidth(coord);
  const float2 grid = abs(fract(coord - 0.5) - 0.5) / max(derivative, float2(0.0001));
  const float line = min(grid.x, grid.y);
  const float alpha = 1.0 - min(line, 1.0);

  float3 color = float3(0.24, 0.25, 0.28);

  if (draw_axes) {
    const float min_x = min(derivative.x, 1.0);
    const float min_z = min(derivative.y, 1.0);
    if (abs(world_pos.x) < (0.045 / scale) * max(min_x, 0.35)) {
      color = float3(0.26, 0.50, 0.92); // Z axis (blue)
    }
    if (abs(world_pos.z) < (0.045 / scale) * max(min_z, 0.35)) {
      color = float3(0.86, 0.26, 0.28); // X axis (red)
    }
  }

  return float4(color, alpha);
}

fragment GridFragOut grid_fragment_main(GridVertexOut in [[stage_in]],
                                        constant GridUniforms& uniforms [[buffer(1)]]) {
  const float denom = in.far_point.y - in.near_point.y;
  if (abs(denom) < 1e-5) {
    discard_fragment();
  }

  const float t = -in.near_point.y / denom;
  if (t <= 0.0) {
    discard_fragment();
  }

  const float3 world_pos = in.near_point + t * (in.far_point - in.near_point);
  const float4 clip_pos = uniforms.view_proj * float4(world_pos, 1.0);
  const float frag_depth = clip_pos.z / clip_pos.w;
  if (frag_depth < 0.0 || frag_depth > 1.0) {
    discard_fragment();
  }

  const float4 minor_grid = evaluate_grid(world_pos, 1.0, true);
  const float4 major_grid = evaluate_grid(world_pos, 0.1, false);
  float4 combined = float4(
    mix(minor_grid.rgb, major_grid.rgb, major_grid.a * 0.65),
    max(minor_grid.a * 0.45, major_grid.a * 0.75));

  const float dist = length(world_pos - uniforms.camera_pos.xyz);
  const float fade = clamp(1.0 - (dist / 65.0), 0.0, 1.0);
  combined.a *= (fade * fade);

  if (combined.a <= 0.005) {
    discard_fragment();
  }

  GridFragOut out;
  out.color = combined;
  out.depth = frag_depth;
  return out;
}
