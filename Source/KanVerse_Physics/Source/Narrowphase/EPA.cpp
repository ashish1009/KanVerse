/**
 * @file EPA.cpp
 * @brief Implementation of EPA penetration solver and convex narrowphase dispatcher.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Physics/EPA.hpp>

#include <KanVerse/Math/MathCommon.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

namespace KanVerse::Physics {

namespace {

struct PolytopeFace {
  std::uint32_t i0{0U};
  std::uint32_t i1{0U};
  std::uint32_t i2{0U};
  Math::Vec3 normal{Math::Vec3::up()};
  float distance{0.0f};
};

[[nodiscard]] bool is_finite_vec3(const Math::Vec3& v) noexcept {
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

[[nodiscard]] bool make_face(const std::vector<SimplexPoint>& vertices,
                             std::uint32_t i0,
                             std::uint32_t i1,
                             std::uint32_t i2,
                             PolytopeFace& out_face) noexcept {
  const Math::Vec3& a = vertices[i0].point;
  const Math::Vec3& b = vertices[i1].point;
  const Math::Vec3& c = vertices[i2].point;

  Math::Vec3 normal = Math::Vec3::cross(b - a, c - a);
  const float len_sq = normal.length_squared();
  if (!is_finite_vec3(normal) || len_sq < 1e-8f) {
    return false;
  }

  normal = normal * (1.0f / std::sqrt(len_sq));
  float distance = Math::Vec3::dot(normal, a);
  if (!std::isfinite(distance)) {
    return false;
  }

  if (distance < 0.0f) {
    normal = -normal;
    distance = -distance;
    std::swap(i1, i2);
  }

  out_face = PolytopeFace{i0, i1, i2, normal, distance};
  return true;
}

[[nodiscard]] Math::Vec3 compute_barycentric(const Math::Vec3& p,
                                             const Math::Vec3& a,
                                             const Math::Vec3& b,
                                             const Math::Vec3& c) noexcept {
  const Math::Vec3 v0 = b - a;
  const Math::Vec3 v1 = c - a;
  const Math::Vec3 v2 = p - a;

  const float d00 = Math::Vec3::dot(v0, v0);
  const float d01 = Math::Vec3::dot(v0, v1);
  const float d11 = Math::Vec3::dot(v1, v1);
  const float d20 = Math::Vec3::dot(v2, v0);
  const float d21 = Math::Vec3::dot(v2, v1);

  const float denom = (d00 * d11) - (d01 * d01);
  if (std::fabs(denom) <= Math::EPSILON) {
    return Math::Vec3{1.0f / 3.0f, 1.0f / 3.0f, 1.0f / 3.0f};
  }

  const float inv_denom = 1.0f / denom;
  const float v = ((d11 * d20) - (d01 * d21)) * inv_denom;
  const float w = ((d00 * d21) - (d01 * d20)) * inv_denom;
  const float u = 1.0f - v - w;
  return Math::Vec3{u, v, w};
}

void add_horizon_edge(std::vector<std::pair<std::uint32_t, std::uint32_t>>& edges,
                      std::uint32_t a,
                      std::uint32_t b) {
  const auto reverse_it = std::find_if(
    edges.begin(),
    edges.end(),
    [a, b](const auto& e) { return e.first == b && e.second == a; });

  if (reverse_it != edges.end()) {
    edges.erase(reverse_it);
  } else {
    edges.emplace_back(a, b);
  }
}

void ensure_tetrahedron(const ColliderShape& shape_a,
                        const TransformState& transform_a,
                        const ColliderShape& shape_b,
                        const TransformState& transform_b,
                        std::vector<SimplexPoint>& vertices) {
  const std::array<Math::Vec3, 6U> axes{{
    Math::Vec3::right(),
    Math::Vec3::left(),
    Math::Vec3::up(),
    Math::Vec3::down(),
    Math::Vec3::back(),
    Math::Vec3::forward()
  }};

  for (const Math::Vec3& dir : axes) {
    if (vertices.size() >= 4U) {
      break;
    }
    const SimplexPoint candidate = compute_minkowski_support(
      shape_a,
      transform_a,
      shape_b,
      transform_b,
      dir);
    const bool duplicate = std::any_of(
      vertices.begin(),
      vertices.end(),
      [&candidate](const SimplexPoint& existing) {
        return (existing.point - candidate.point).length_squared() <= 1e-6f;
      });
    if (!duplicate) {
      vertices.push_back(candidate);
    }
  }
}

void record_contact(std::uint64_t body_a_id,
                    const TransformState& transform_a,
                    std::uint64_t body_b_id,
                    const TransformState& transform_b,
                    const Math::Vec3& world_a,
                    const Math::Vec3& world_b,
                    const Math::Vec3& normal,
                    float penetration,
                    ContactManifold& out_manifold) noexcept {
  out_manifold.body_a = body_a_id;
  out_manifold.body_b = body_b_id;

  ContactPoint cp{};
  cp.world_point_a = world_a;
  cp.world_point_b = world_b;
  cp.local_point_a = transform_a.rotation.conjugate().rotate_vector(world_a - transform_a.position);
  cp.local_point_b = transform_b.rotation.conjugate().rotate_vector(world_b - transform_b.position);
  cp.normal = normal;
  cp.penetration = penetration;
  out_manifold.add_or_update_point(cp);
}

[[nodiscard]] bool collide_sphere_sphere(std::uint64_t body_a_id,
                                         const SphereShape& sphere_a,
                                         const TransformState& transform_a,
                                         std::uint64_t body_b_id,
                                         const SphereShape& sphere_b,
                                         const TransformState& transform_b,
                                         ContactManifold& out_manifold) noexcept {
  const float scale_a = std::max(
    std::fabs(transform_a.scale.x),
    std::max(std::fabs(transform_a.scale.y), std::fabs(transform_a.scale.z)));
  const float scale_b = std::max(
    std::fabs(transform_b.scale.x),
    std::max(std::fabs(transform_b.scale.y), std::fabs(transform_b.scale.z)));
  const float ra = sphere_a.radius * scale_a;
  const float rb = sphere_b.radius * scale_b;

  const Math::Vec3 center_a =
    transform_a.position + transform_a.rotation.rotate_vector(Math::Vec3{
      sphere_a.local_offset.x * transform_a.scale.x,
      sphere_a.local_offset.y * transform_a.scale.y,
      sphere_a.local_offset.z * transform_a.scale.z
    });
  const Math::Vec3 center_b =
    transform_b.position + transform_b.rotation.rotate_vector(Math::Vec3{
      sphere_b.local_offset.x * transform_b.scale.x,
      sphere_b.local_offset.y * transform_b.scale.y,
      sphere_b.local_offset.z * transform_b.scale.z
    });

  const Math::Vec3 delta = center_b - center_a;
  const float dist_sq = delta.length_squared();
  const float radius_sum = ra + rb;
  if (dist_sq > (radius_sum * radius_sum)) {
    return false;
  }

  const float dist = std::sqrt(dist_sq);
  const Math::Vec3 normal = (dist > Math::EPSILON) ? (delta / dist) : Math::Vec3::up();
  const float penetration = radius_sum - dist;
  const Math::Vec3 world_a = center_a + (normal * ra);
  const Math::Vec3 world_b = center_b - (normal * rb);

  record_contact(
    body_a_id, transform_a,
    body_b_id, transform_b,
    world_a, world_b,
    normal, penetration,
    out_manifold);
  return true;
}

[[nodiscard]] bool collide_sphere_plane(std::uint64_t body_a_id,
                                        const SphereShape& sphere,
                                        const TransformState& transform_sphere,
                                        std::uint64_t body_b_id,
                                        const PlaneShape& plane,
                                        const TransformState& transform_plane,
                                        bool flip_normal,
                                        ContactManifold& out_manifold) noexcept {
  const float scale_s = std::max(
    std::fabs(transform_sphere.scale.x),
    std::max(std::fabs(transform_sphere.scale.y), std::fabs(transform_sphere.scale.z)));
  const float r = sphere.radius * scale_s;

  const Math::Vec3 center =
    transform_sphere.position + transform_sphere.rotation.rotate_vector(Math::Vec3{
      sphere.local_offset.x * transform_sphere.scale.x,
      sphere.local_offset.y * transform_sphere.scale.y,
      sphere.local_offset.z * transform_sphere.scale.z
    });

  const Math::Vec3 plane_n = transform_plane.rotation.rotate_vector(plane.normal).normalized();
  const Math::Vec3 plane_origin = transform_plane.position - (plane_n * plane.distance);
  const float signed_dist = Math::Vec3::dot(center - plane_origin, plane_n);
  if (signed_dist > r) {
    return false;
  }

  const float penetration = r - signed_dist;
  const Math::Vec3 world_sphere_pt = center - (plane_n * r);
  const Math::Vec3 world_plane_pt = center - (plane_n * signed_dist);
  const Math::Vec3 normal_a_to_b = flip_normal ? plane_n : -plane_n;

  if (!flip_normal) {
    record_contact(
      body_a_id, transform_sphere,
      body_b_id, transform_plane,
      world_sphere_pt, world_plane_pt,
      normal_a_to_b, penetration,
      out_manifold);
  } else {
    record_contact(
      body_b_id, transform_plane,
      body_a_id, transform_sphere,
      world_plane_pt, world_sphere_pt,
      normal_a_to_b, penetration,
      out_manifold);
  }
  return true;
}

} // namespace

EPAResult epa_penetration(
  const ColliderShape& shape_a,
  const TransformState& transform_a,
  const ColliderShape& shape_b,
  const TransformState& transform_b,
  const Simplex& initial_simplex,
  std::uint32_t max_iterations) {
  EPAResult result{};
  if (initial_simplex.count == 0U) {
    return result;
  }

  constexpr std::uint32_t k_hard_max_iterations = 64U;
  constexpr std::size_t k_max_faces = 256U;
  const std::uint32_t clamped_iters = std::min(max_iterations, k_hard_max_iterations);

  std::vector<SimplexPoint> vertices;
  vertices.reserve(initial_simplex.count + clamped_iters);
  for (std::uint32_t i = 0U; i < initial_simplex.count; ++i) {
    if (!is_finite_vec3(initial_simplex.points[i].point)) {
      return result;
    }
    vertices.push_back(initial_simplex.points[i]);
  }
  if (vertices.size() < 4U) {
    ensure_tetrahedron(shape_a, transform_a, shape_b, transform_b, vertices);
  }
  if (vertices.size() < 4U) {
    return result;
  }

  std::vector<PolytopeFace> faces;
  faces.reserve(k_max_faces);
  const std::array<std::array<std::uint32_t, 3U>, 4U> init_indices{{
    {{0U, 1U, 2U}},
    {{0U, 2U, 3U}},
    {{0U, 3U, 1U}},
    {{1U, 3U, 2U}}
  }};
  for (const auto& tri : init_indices) {
    PolytopeFace f{};
    if (make_face(vertices, tri[0], tri[1], tri[2], f)) {
      faces.push_back(f);
    }
  }
  if (faces.empty()) {
    return result;
  }

  constexpr float k_convergence_eps = 1e-4f;
  constexpr float k_dup_vertex_eps_sq = 1e-8f;

  auto build_result_from_face = [&vertices](const PolytopeFace& face) noexcept -> EPAResult {
    EPAResult res{};
    if (!is_finite_vec3(face.normal) ||
        face.normal.length_squared() < 1e-8f ||
        !std::isfinite(face.distance)) {
      return res;
    }
    const Math::Vec3 projected = face.normal * face.distance;
    const Math::Vec3 bary = compute_barycentric(
      projected,
      vertices[face.i0].point,
      vertices[face.i1].point,
      vertices[face.i2].point);
    if (!is_finite_vec3(bary)) {
      return res;
    }
    res.valid = true;
    res.normal = face.normal;
    res.depth = std::max(0.0f, face.distance);
    res.contact_a =
      (vertices[face.i0].point_a * bary.x) +
      (vertices[face.i1].point_a * bary.y) +
      (vertices[face.i2].point_a * bary.z);
    res.contact_b =
      (vertices[face.i0].point_b * bary.x) +
      (vertices[face.i1].point_b * bary.y) +
      (vertices[face.i2].point_b * bary.z);
    return res;
  };

  for (std::uint32_t iter = 0U; iter < clamped_iters; ++iter) {
    if (faces.empty() || faces.size() >= k_max_faces) {
      break;
    }

    std::size_t min_face_idx = 0U;
    float min_distance = faces[0].distance;
    for (std::size_t i = 1U; i < faces.size(); ++i) {
      if (faces[i].distance < min_distance) {
        min_distance = faces[i].distance;
        min_face_idx = i;
      }
    }

    const PolytopeFace closest = faces[min_face_idx];
    if (!is_finite_vec3(closest.normal) || closest.normal.length_squared() < 1e-8f) {
      return result;
    }

    const SimplexPoint support = compute_minkowski_support(
      shape_a,
      transform_a,
      shape_b,
      transform_b,
      closest.normal);
    if (!is_finite_vec3(support.point)) {
      return result;
    }

    const bool duplicate_vertex = std::any_of(
      vertices.begin(),
      vertices.end(),
      [&support, k_dup_vertex_eps_sq](const SimplexPoint& existing) {
        return (existing.point - support.point).length_squared() < k_dup_vertex_eps_sq;
      });

    const float support_dist = Math::Vec3::dot(support.point, closest.normal);
    if (duplicate_vertex ||
        !std::isfinite(support_dist) ||
        (support_dist - closest.distance) < k_convergence_eps ||
        (iter + 1U) == clamped_iters) {
      return build_result_from_face(closest);
    }

    std::vector<std::pair<std::uint32_t, std::uint32_t>> horizon_edges;
    for (std::size_t i = faces.size(); i > 0U; --i) {
      const std::size_t idx = i - 1U;
      const PolytopeFace& f = faces[idx];
      const Math::Vec3& v0 = vertices[f.i0].point;
      if (Math::Vec3::dot(f.normal, support.point - v0) > 0.0f) {
        add_horizon_edge(horizon_edges, f.i0, f.i1);
        add_horizon_edge(horizon_edges, f.i1, f.i2);
        add_horizon_edge(horizon_edges, f.i2, f.i0);
        faces[idx] = faces.back();
        faces.pop_back();
      }
    }

    if (horizon_edges.empty() || (faces.size() + horizon_edges.size()) > k_max_faces) {
      return build_result_from_face(closest);
    }

    const std::uint32_t new_idx = static_cast<std::uint32_t>(vertices.size());
    vertices.push_back(support);
    for (const auto& [ea, eb] : horizon_edges) {
      PolytopeFace new_face{};
      if (make_face(vertices, ea, eb, new_idx, new_face)) {
        faces.push_back(new_face);
      }
    }
  }

  if (!faces.empty()) {
    std::size_t best_idx = 0U;
    for (std::size_t i = 1U; i < faces.size(); ++i) {
      if (faces[i].distance < faces[best_idx].distance) {
        best_idx = i;
      }
    }
    return build_result_from_face(faces[best_idx]);
  }

  return result;
}

bool collide_convex(
  std::uint64_t body_a_id,
  const ColliderShape& shape_a,
  const TransformState& transform_a,
  std::uint64_t body_b_id,
  const ColliderShape& shape_b,
  const TransformState& transform_b,
  ContactManifold& out_manifold) {
  if (shape_a.type == ColliderType::Sphere && shape_b.type == ColliderType::Sphere) {
    return collide_sphere_sphere(
      body_a_id, shape_a.sphere, transform_a,
      body_b_id, shape_b.sphere, transform_b,
      out_manifold);
  }

  if (shape_a.type == ColliderType::Sphere && shape_b.type == ColliderType::Plane) {
    return collide_sphere_plane(
      body_a_id, shape_a.sphere, transform_a,
      body_b_id, shape_b.plane, transform_b,
      false, out_manifold);
  }

  if (shape_a.type == ColliderType::Plane && shape_b.type == ColliderType::Sphere) {
    return collide_sphere_plane(
      body_b_id, shape_b.sphere, transform_b,
      body_a_id, shape_a.plane, transform_a,
      true, out_manifold);
  }

  Simplex simplex{};
  if (!gjk_intersect(shape_a, transform_a, shape_b, transform_b, simplex)) {
    return false;
  }

  const EPAResult epa = epa_penetration(
    shape_a, transform_a,
    shape_b, transform_b,
    simplex);
  if (!epa.valid ||
      !std::isfinite(epa.depth) ||
      !is_finite_vec3(epa.normal) ||
      epa.normal.length_squared() < 1e-8f) {
    return false;
  }

  record_contact(
    body_a_id, transform_a,
    body_b_id, transform_b,
    epa.contact_a, epa.contact_b,
    epa.normal, epa.depth,
    out_manifold);
  return true;
}

} // namespace KanVerse::Physics
