/**
 * @file MeshPrimitives.cpp
 * @brief Implementation of KanVerse::Renderer::Mesh::MeshPrimitives.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Renderer/Mesh/MeshPrimitives.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace KanVerse::Renderer::Mesh {

namespace {

[[nodiscard]] Math::AABB compute_aabb(const std::vector<Vertex>& vertices) noexcept {
  if (vertices.empty()) {
    return Math::AABB{};
  }

  Math::Vec3 min_pt{
    std::numeric_limits<float>::max(),
    std::numeric_limits<float>::max(),
    std::numeric_limits<float>::max()
  };
  Math::Vec3 max_pt{
    std::numeric_limits<float>::lowest(),
    std::numeric_limits<float>::lowest(),
    std::numeric_limits<float>::lowest()
  };

  for (const Vertex& v : vertices) {
    min_pt.x = std::min(min_pt.x, v.position.x);
    min_pt.y = std::min(min_pt.y, v.position.y);
    min_pt.z = std::min(min_pt.z, v.position.z);

    max_pt.x = std::max(max_pt.x, v.position.x);
    max_pt.y = std::max(max_pt.y, v.position.y);
    max_pt.z = std::max(max_pt.z, v.position.z);
  }

  return Math::AABB{min_pt, max_pt};
}

[[nodiscard]] Math::Vec3 orthogonalize_tangent(const Math::Vec3& tangent,
                                               const Math::Vec3& normal) noexcept {
  const Math::Vec3 n = normal.normalized();
  const Math::Vec3 t = tangent - (n * Math::Vec3::dot(n, tangent));
  if (t.length_squared() <= Math::EPSILON) {
    const Math::Vec3 fallback = (std::abs(n.y) < 0.99f)
      ? Math::Vec3::up()
      : Math::Vec3::right();
    return Math::Vec3::cross(fallback, n).normalized();
  }
  return t.normalized();
}

} // namespace

MeshData MeshPrimitives::create_cube(float size) {
  const float h = size * 0.5f;
  MeshData data;
  data.vertices.reserve(24);
  data.indices.reserve(36);

  auto add_face = [&](const Math::Vec3& p0,
                      const Math::Vec3& p1,
                      const Math::Vec3& p2,
                      const Math::Vec3& p3,
                      const Math::Vec3& normal,
                      const Math::Vec3& tangent) {
    const std::uint32_t base = static_cast<std::uint32_t>(data.vertices.size());
    const Math::Vec3 ortho_t = orthogonalize_tangent(tangent, normal);
    data.vertices.push_back(Vertex{p0, normal, Math::Vec2{0.0f, 1.0f}, {}, ortho_t});
    data.vertices.push_back(Vertex{p1, normal, Math::Vec2{1.0f, 1.0f}, {}, ortho_t});
    data.vertices.push_back(Vertex{p2, normal, Math::Vec2{1.0f, 0.0f}, {}, ortho_t});
    data.vertices.push_back(Vertex{p3, normal, Math::Vec2{0.0f, 0.0f}, {}, ortho_t});

    data.indices.push_back(base + 0U);
    data.indices.push_back(base + 1U);
    data.indices.push_back(base + 2U);
    data.indices.push_back(base + 0U);
    data.indices.push_back(base + 2U);
    data.indices.push_back(base + 3U);
  };

  // Front (+Z)
  add_face({-h, -h,  h}, { h, -h,  h}, { h,  h,  h}, {-h,  h,  h},
           {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f});
  // Back (-Z)
  add_face({ h, -h, -h}, {-h, -h, -h}, {-h,  h, -h}, { h,  h, -h},
           {0.0f, 0.0f, -1.0f}, {-1.0f, 0.0f, 0.0f});
  // Left (-X)
  add_face({-h, -h, -h}, {-h, -h,  h}, {-h,  h,  h}, {-h,  h, -h},
           {-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f});
  // Right (+X)
  add_face({ h, -h,  h}, { h, -h, -h}, { h,  h, -h}, { h,  h,  h},
           {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f});
  // Top (+Y)
  add_face({-h,  h,  h}, { h,  h,  h}, { h,  h, -h}, {-h,  h, -h},
           {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f});
  // Bottom (-Y)
  add_face({-h, -h, -h}, { h, -h, -h}, { h, -h,  h}, {-h, -h,  h},
           {0.0f, -1.0f, 0.0f}, {1.0f, 0.0f, 0.0f});

  data.aabb = compute_aabb(data.vertices);
  return data;
}

MeshData MeshPrimitives::create_sphere(float radius,
                                       std::uint32_t segments,
                                       std::uint32_t rings) {
  const std::uint32_t segs = std::max(3U, segments);
  const std::uint32_t rngs = std::max(2U, rings);

  MeshData data;
  data.vertices.reserve(static_cast<std::size_t>(segs + 1U) * (rngs + 1U));
  data.indices.reserve(static_cast<std::size_t>(segs) * rngs * 6U);

  for (std::uint32_t r = 0; r <= rngs; ++r) {
    const float v = static_cast<float>(r) / static_cast<float>(rngs);
    const float phi = v * Math::PI;
    const float sin_phi = std::sin(phi);
    const float cos_phi = std::cos(phi);

    for (std::uint32_t s = 0; s <= segs; ++s) {
      const float u = static_cast<float>(s) / static_cast<float>(segs);
      const float theta = u * Math::TWO_PI;
      const float sin_theta = std::sin(theta);
      const float cos_theta = std::cos(theta);

      const Math::Vec3 normal{
        sin_phi * cos_theta,
        cos_phi,
        sin_phi * sin_theta
      };
      const Math::Vec3 raw_tangent{-sin_theta, 0.0f, cos_theta};

      data.vertices.push_back(Vertex{
        normal * radius,
        normal.normalized(),
        Math::Vec2{u, v},
        {},
        orthogonalize_tangent(raw_tangent, normal)
      });
    }
  }

  const std::uint32_t stride = segs + 1U;
  for (std::uint32_t r = 0; r < rngs; ++r) {
    for (std::uint32_t s = 0; s < segs; ++s) {
      const std::uint32_t i0 = (r * stride) + s;
      const std::uint32_t i1 = i0 + 1U;
      const std::uint32_t i2 = i0 + stride;
      const std::uint32_t i3 = i2 + 1U;

      data.indices.push_back(i0);
      data.indices.push_back(i1);
      data.indices.push_back(i2);

      data.indices.push_back(i1);
      data.indices.push_back(i3);
      data.indices.push_back(i2);
    }
  }

  data.aabb = compute_aabb(data.vertices);
  return data;
}

MeshData MeshPrimitives::create_plane(float width,
                                      float depth,
                                      std::uint32_t subdivisions_x,
                                      std::uint32_t subdivisions_z) {
  const std::uint32_t div_x = std::max(1U, subdivisions_x);
  const std::uint32_t div_z = std::max(1U, subdivisions_z);

  MeshData data;
  data.vertices.reserve(static_cast<std::size_t>(div_x + 1U) * (div_z + 1U));
  data.indices.reserve(static_cast<std::size_t>(div_x) * div_z * 6U);

  const float half_w = width * 0.5f;
  const float half_d = depth * 0.5f;

  for (std::uint32_t z = 0; z <= div_z; ++z) {
    const float tz = static_cast<float>(z) / static_cast<float>(div_z);
    const float pos_z = -half_d + (tz * depth);

    for (std::uint32_t x = 0; x <= div_x; ++x) {
      const float tx = static_cast<float>(x) / static_cast<float>(div_x);
      const float pos_x = -half_w + (tx * width);

      data.vertices.push_back(Vertex{
        Math::Vec3{pos_x, 0.0f, pos_z},
        Math::Vec3::up(),
        Math::Vec2{tx, tz},
        {},
        Math::Vec3::right()
      });
    }
  }

  const std::uint32_t stride = div_x + 1U;
  for (std::uint32_t z = 0; z < div_z; ++z) {
    for (std::uint32_t x = 0; x < div_x; ++x) {
      const std::uint32_t i0 = (z * stride) + x;
      const std::uint32_t i1 = i0 + 1U;
      const std::uint32_t i2 = i0 + stride;
      const std::uint32_t i3 = i2 + 1U;

      // Counter-clockwise when viewed from +Y
      data.indices.push_back(i0);
      data.indices.push_back(i2);
      data.indices.push_back(i1);

      data.indices.push_back(i1);
      data.indices.push_back(i2);
      data.indices.push_back(i3);
    }
  }

  data.aabb = compute_aabb(data.vertices);
  return data;
}

MeshData MeshPrimitives::create_cylinder(float radius,
                                         float height,
                                         std::uint32_t segments) {
  const std::uint32_t segs = std::max(3U, segments);
  const float half_h = height * 0.5f;

  MeshData data;
  data.vertices.reserve(static_cast<std::size_t>((segs + 1U) * 2U) + (segs * 2U) + 2U);
  data.indices.reserve(static_cast<std::size_t>(segs) * 12U);

  // Side wall
  const std::uint32_t side_base = static_cast<std::uint32_t>(data.vertices.size());
  for (std::uint32_t y_step = 0; y_step < 2U; ++y_step) {
    const float y = (y_step == 0U) ? -half_h : half_h;
    const float v = (y_step == 0U) ? 1.0f : 0.0f;

    for (std::uint32_t s = 0; s <= segs; ++s) {
      const float u = static_cast<float>(s) / static_cast<float>(segs);
      const float theta = u * Math::TWO_PI;
      const float cos_t = std::cos(theta);
      const float sin_t = std::sin(theta);

      const Math::Vec3 normal{cos_t, 0.0f, sin_t};
      const Math::Vec3 tangent{-sin_t, 0.0f, cos_t};

      data.vertices.push_back(Vertex{
        Math::Vec3{radius * cos_t, y, radius * sin_t},
        normal,
        Math::Vec2{u, v},
        {},
        orthogonalize_tangent(tangent, normal)
      });
    }
  }

  const std::uint32_t stride = segs + 1U;
  for (std::uint32_t s = 0; s < segs; ++s) {
    const std::uint32_t b0 = side_base + s;
    const std::uint32_t b1 = b0 + 1U;
    const std::uint32_t t0 = b0 + stride;
    const std::uint32_t t1 = b1 + stride;

    data.indices.push_back(b0);
    data.indices.push_back(t0);
    data.indices.push_back(b1);

    data.indices.push_back(b1);
    data.indices.push_back(t0);
    data.indices.push_back(t1);
  }

  // Top cap (+Y)
  const std::uint32_t top_center_idx = static_cast<std::uint32_t>(data.vertices.size());
  data.vertices.push_back(Vertex{
    Math::Vec3{0.0f, half_h, 0.0f},
    Math::Vec3::up(),
    Math::Vec2{0.5f, 0.5f},
    {},
    Math::Vec3::right()
  });

  for (std::uint32_t s = 0; s <= segs; ++s) {
    const float theta = (static_cast<float>(s) / static_cast<float>(segs)) * Math::TWO_PI;
    const float cos_t = std::cos(theta);
    const float sin_t = std::sin(theta);
    data.vertices.push_back(Vertex{
      Math::Vec3{radius * cos_t, half_h, radius * sin_t},
      Math::Vec3::up(),
      Math::Vec2{0.5f + 0.5f * cos_t, 0.5f + 0.5f * sin_t},
      {},
      Math::Vec3::right()
    });
  }
  for (std::uint32_t s = 0; s < segs; ++s) {
    data.indices.push_back(top_center_idx);
    data.indices.push_back(top_center_idx + 1U + s + 1U);
    data.indices.push_back(top_center_idx + 1U + s);
  }

  // Bottom cap (-Y)
  const std::uint32_t bot_center_idx = static_cast<std::uint32_t>(data.vertices.size());
  data.vertices.push_back(Vertex{
    Math::Vec3{0.0f, -half_h, 0.0f},
    Math::Vec3::down(),
    Math::Vec2{0.5f, 0.5f},
    {},
    Math::Vec3::right()
  });

  for (std::uint32_t s = 0; s <= segs; ++s) {
    const float theta = (static_cast<float>(s) / static_cast<float>(segs)) * Math::TWO_PI;
    const float cos_t = std::cos(theta);
    const float sin_t = std::sin(theta);
    data.vertices.push_back(Vertex{
      Math::Vec3{radius * cos_t, -half_h, radius * sin_t},
      Math::Vec3::down(),
      Math::Vec2{0.5f + 0.5f * cos_t, 0.5f + 0.5f * sin_t},
      {},
      Math::Vec3::right()
    });
  }
  for (std::uint32_t s = 0; s < segs; ++s) {
    data.indices.push_back(bot_center_idx);
    data.indices.push_back(bot_center_idx + 1U + s);
    data.indices.push_back(bot_center_idx + 1U + s + 1U);
  }

  data.aabb = compute_aabb(data.vertices);
  return data;
}

MeshData MeshPrimitives::create_torus(float major_radius,
                                      float minor_radius,
                                      std::uint32_t segments,
                                      std::uint32_t rings) {
  const std::uint32_t segs = std::max(3U, segments);
  const std::uint32_t rngs = std::max(3U, rings);

  MeshData data;
  data.vertices.reserve(static_cast<std::size_t>(segs + 1U) * (rngs + 1U));
  data.indices.reserve(static_cast<std::size_t>(segs) * rngs * 6U);

  for (std::uint32_t s = 0; s <= segs; ++s) {
    const float u = static_cast<float>(s) / static_cast<float>(segs);
    const float theta = u * Math::TWO_PI;
    const float cos_t = std::cos(theta);
    const float sin_t = std::sin(theta);

    const Math::Vec3 ring_center{major_radius * cos_t, 0.0f, major_radius * sin_t};
    const Math::Vec3 tangent{-sin_t, 0.0f, cos_t};

    for (std::uint32_t r = 0; r <= rngs; ++r) {
      const float v = static_cast<float>(r) / static_cast<float>(rngs);
      const float phi = v * Math::TWO_PI;
      const float cos_p = std::cos(phi);
      const float sin_p = std::sin(phi);

      const Math::Vec3 normal{
        cos_p * cos_t,
        sin_p,
        cos_p * sin_t
      };
      const Math::Vec3 pos = ring_center + (normal * minor_radius);

      data.vertices.push_back(Vertex{
        pos,
        normal.normalized(),
        Math::Vec2{u, v},
        {},
        orthogonalize_tangent(tangent, normal)
      });
    }
  }

  const std::uint32_t stride = rngs + 1U;
  for (std::uint32_t s = 0; s < segs; ++s) {
    for (std::uint32_t r = 0; r < rngs; ++r) {
      const std::uint32_t i0 = (s * stride) + r;
      const std::uint32_t i1 = i0 + 1U;
      const std::uint32_t i2 = i0 + stride;
      const std::uint32_t i3 = i2 + 1U;

      data.indices.push_back(i0);
      data.indices.push_back(i2);
      data.indices.push_back(i1);

      data.indices.push_back(i1);
      data.indices.push_back(i2);
      data.indices.push_back(i3);
    }
  }

  data.aabb = compute_aabb(data.vertices);
  return data;
}

} // namespace KanVerse::Renderer::Mesh
