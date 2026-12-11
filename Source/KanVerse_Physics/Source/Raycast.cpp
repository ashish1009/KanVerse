/**
 * @file Raycast.cpp
 * @brief Implementation of analytical raycasts, SphereCast, and BoxCast queries.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Physics/Raycast.hpp>

#include <KanVerse/Math/MathCommon.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace KanVerse::Physics {

namespace {

[[nodiscard]] bool intersect_local_aabb(const Math::Vec3& origin,
                                        const Math::Vec3& dir,
                                        float max_distance,
                                        const Math::Vec3& bmin,
                                        const Math::Vec3& bmax,
                                        float& out_t,
                                        Math::Vec3& out_normal) noexcept {
  float t_min = 0.0f;
  float t_max = max_distance;
  Math::Vec3 hit_normal{Math::Vec3::up()};

  const std::array<float, 3> orig_arr{origin.x, origin.y, origin.z};
  const std::array<float, 3> dir_arr{dir.x, dir.y, dir.z};
  const std::array<float, 3> min_arr{bmin.x, bmin.y, bmin.z};
  const std::array<float, 3> max_arr{bmax.x, bmax.y, bmax.z};

  for (std::size_t axis = 0; axis < 3U; ++axis) {
    const float o = orig_arr[axis];
    const float d = dir_arr[axis];
    if (std::fabs(d) <= Math::EPSILON) {
      if (o < min_arr[axis] || o > max_arr[axis]) {
        return false;
      }
      continue;
    }

    const float inv_d = 1.0f / d;
    float t0 = (min_arr[axis] - o) * inv_d;
    float t1 = (max_arr[axis] - o) * inv_d;
    float sign = -1.0f;
    if (t0 > t1) {
      std::swap(t0, t1);
      sign = 1.0f;
    }

    if (t0 > t_min) {
      t_min = t0;
      hit_normal = Math::Vec3::zero();
      if (axis == 0U) {
        hit_normal.x = sign;
      } else if (axis == 1U) {
        hit_normal.y = sign;
      } else {
        hit_normal.z = sign;
      }
    }
    t_max = std::min(t_max, t1);
    if (t_min > t_max) {
      return false;
    }
  }

  if (t_min < 0.0f || t_min > max_distance) {
    return false;
  }

  out_t = t_min;
  out_normal = hit_normal;
  return true;
}

[[nodiscard]] bool intersect_triangle_mt(const Math::Vec3& origin,
                                         const Math::Vec3& dir,
                                         const Math::Vec3& v0,
                                         const Math::Vec3& v1,
                                         const Math::Vec3& v2,
                                         float& out_t) noexcept {
  constexpr float k_tri_eps = 1e-6f;
  const Math::Vec3 edge1 = v1 - v0;
  const Math::Vec3 edge2 = v2 - v0;
  const Math::Vec3 pvec = Math::Vec3::cross(dir, edge2);
  const float det = Math::Vec3::dot(edge1, pvec);
  if (std::fabs(det) < k_tri_eps) {
    return false;
  }

  const float inv_det = 1.0f / det;
  const Math::Vec3 tvec = origin - v0;
  const float u = Math::Vec3::dot(tvec, pvec) * inv_det;
  if (u < 0.0f || u > 1.0f) {
    return false;
  }

  const Math::Vec3 qvec = Math::Vec3::cross(tvec, edge1);
  const float v = Math::Vec3::dot(dir, qvec) * inv_det;
  if (v < 0.0f || (u + v) > 1.0f) {
    return false;
  }

  const float t = Math::Vec3::dot(edge2, qvec) * inv_det;
  if (t < 0.0f) {
    return false;
  }

  out_t = t;
  return true;
}

[[nodiscard]] bool raycast_shape_transform(const PhysicsRay& ray,
                                           const ShapeTransform& st,
                                           RaycastHit& out_hit) noexcept {
  switch (st.shape.type) {
    case ColliderType::Box:
      return raycast_box(ray, st.shape.box, st.position, st.rotation, st.scale, out_hit);
    case ColliderType::Sphere:
      return raycast_sphere(ray, st.shape.sphere, st.position, st.rotation, st.scale, out_hit);
    case ColliderType::Plane:
      return raycast_plane(ray, st.shape.plane, st.position, st.rotation, out_hit);
    case ColliderType::Mesh:
      return raycast_mesh(ray, st.shape.mesh, st.position, st.rotation, st.scale, out_hit);
  }
  return false;
}

[[nodiscard]] bool sweep_inflated_shape(const PhysicsRay& ray,
                                        float inflate_radius,
                                        const ShapeTransform& st,
                                        RaycastHit& out_hit) noexcept {
  ShapeTransform inflated = st;
  switch (st.shape.type) {
    case ColliderType::Box:
      inflated.shape.box.half_extents =
        st.shape.box.half_extents + Math::Vec3{inflate_radius, inflate_radius, inflate_radius};
      break;
    case ColliderType::Sphere:
      inflated.shape.sphere.radius = st.shape.sphere.radius + inflate_radius;
      break;
    case ColliderType::Plane:
      inflated.shape.plane.distance = st.shape.plane.distance - inflate_radius;
      break;
    case ColliderType::Mesh: {
      const AABB expanded = st.shape.mesh.local_aabb.expanded(inflate_radius);
      inflated.shape.type = ColliderType::Box;
      inflated.shape.box.half_extents = expanded.get_extents();
      inflated.shape.box.local_offset = expanded.get_center();
      break;
    }
  }
  return raycast_shape_transform(ray, inflated, out_hit);
}

} // namespace

bool raycast_box(const PhysicsRay& ray,
                 const BoxShape& box,
                 const Math::Vec3& position,
                 const Math::Quat& rotation,
                 const Math::Vec3& scale,
                 RaycastHit& out_hit) noexcept {
  const Math::Vec3 world_dir = ray.direction.normalized();
  if (world_dir.length_squared() <= Math::EPSILON) {
    return false;
  }

  const Math::Quat inv_rot = rotation.conjugate();
  const Math::Vec3 box_center =
    position + rotation.rotate_vector(Math::Vec3{
      box.local_offset.x * scale.x,
      box.local_offset.y * scale.y,
      box.local_offset.z * scale.z
    });

  const Math::Vec3 local_origin = inv_rot.rotate_vector(ray.origin - box_center);
  const Math::Vec3 local_dir = inv_rot.rotate_vector(world_dir);
  const Math::Vec3 he{
    std::fabs(box.half_extents.x * scale.x),
    std::fabs(box.half_extents.y * scale.y),
    std::fabs(box.half_extents.z * scale.z)
  };

  float t = 0.0f;
  Math::Vec3 local_normal{};
  if (!intersect_local_aabb(local_origin, local_dir, ray.max_distance, -he, he, t, local_normal)) {
    return false;
  }

  out_hit.distance = t;
  out_hit.point = ray.origin + (world_dir * t);
  out_hit.normal = rotation.rotate_vector(local_normal).normalized();
  return true;
}

bool raycast_sphere(const PhysicsRay& ray,
                    const SphereShape& sphere,
                    const Math::Vec3& position,
                    const Math::Quat& rotation,
                    const Math::Vec3& scale,
                    RaycastHit& out_hit) noexcept {
  const Math::Vec3 world_dir = ray.direction.normalized();
  if (world_dir.length_squared() <= Math::EPSILON) {
    return false;
  }

  const float max_s = std::max(
    std::fabs(scale.x),
    std::max(std::fabs(scale.y), std::fabs(scale.z)));
  const float r = sphere.radius * max_s;
  const Math::Vec3 center =
    position + rotation.rotate_vector(Math::Vec3{
      sphere.local_offset.x * scale.x,
      sphere.local_offset.y * scale.y,
      sphere.local_offset.z * scale.z
    });

  const Math::Vec3 oc = ray.origin - center;
  const float b = Math::Vec3::dot(oc, world_dir);
  const float c = Math::Vec3::dot(oc, oc) - (r * r);
  const float discriminant = (b * b) - c;
  if (discriminant < 0.0f) {
    return false;
  }

  const float sqrt_d = std::sqrt(discriminant);
  float t = -b - sqrt_d;
  if (t < 0.0f) {
    t = -b + sqrt_d;
    if (t < 0.0f) {
      return false;
    }
  }
  if (t > ray.max_distance) {
    return false;
  }

  out_hit.distance = t;
  out_hit.point = ray.origin + (world_dir * t);
  out_hit.normal = (out_hit.point - center).normalized();
  return true;
}

bool raycast_plane(const PhysicsRay& ray,
                   const PlaneShape& plane,
                   const Math::Vec3& position,
                   const Math::Quat& rotation,
                   RaycastHit& out_hit) noexcept {
  const Math::Vec3 world_dir = ray.direction.normalized();
  const Math::Vec3 world_n = rotation.rotate_vector(plane.normal).normalized();
  const float denom = Math::Vec3::dot(world_dir, world_n);
  if (std::fabs(denom) <= Math::EPSILON) {
    return false;
  }

  const Math::Vec3 plane_origin = position - (world_n * plane.distance);
  const float t = Math::Vec3::dot(plane_origin - ray.origin, world_n) / denom;
  if (t < 0.0f || t > ray.max_distance) {
    return false;
  }

  out_hit.distance = t;
  out_hit.point = ray.origin + (world_dir * t);
  out_hit.normal = (denom < 0.0f) ? world_n : -world_n;
  return true;
}

bool raycast_mesh(const PhysicsRay& ray,
                  const MeshShape& mesh,
                  const Math::Vec3& position,
                  const Math::Quat& rotation,
                  const Math::Vec3& scale,
                  RaycastHit& out_hit) noexcept {
  if (mesh.vertices.empty() || mesh.indices.size() < 3U) {
    return false;
  }

  const Math::Vec3 world_dir = ray.direction.normalized();
  if (world_dir.length_squared() <= Math::EPSILON) {
    return false;
  }

  const Math::Quat inv_rot = rotation.conjugate();
  const Math::Vec3 local_origin_unscaled = inv_rot.rotate_vector(ray.origin - position);
  const Math::Vec3 local_dir_unscaled = inv_rot.rotate_vector(world_dir);

  const float inv_sx = (std::fabs(scale.x) > Math::EPSILON) ? (1.0f / scale.x) : 1.0f;
  const float inv_sy = (std::fabs(scale.y) > Math::EPSILON) ? (1.0f / scale.y) : 1.0f;
  const float inv_sz = (std::fabs(scale.z) > Math::EPSILON) ? (1.0f / scale.z) : 1.0f;

  const Math::Vec3 local_origin{
    local_origin_unscaled.x * inv_sx,
    local_origin_unscaled.y * inv_sy,
    local_origin_unscaled.z * inv_sz
  };
  const Math::Vec3 local_dir{
    local_dir_unscaled.x * inv_sx,
    local_dir_unscaled.y * inv_sy,
    local_dir_unscaled.z * inv_sz
  };

  float aabb_t = 0.0f;
  Math::Vec3 aabb_n{};
  if (!intersect_local_aabb(
        local_origin,
        local_dir,
        ray.max_distance,
        mesh.local_aabb.min,
        mesh.local_aabb.max,
        aabb_t,
        aabb_n)) {
    return false;
  }

  float best_t = ray.max_distance;
  bool hit = false;
  Math::Vec3 best_local_normal{Math::Vec3::up()};

  const std::size_t tri_limit = (mesh.indices.size() / 3U) * 3U;
  for (std::size_t i = 0; i < tri_limit; i += 3U) {
    const std::uint32_t i0 = mesh.indices[i];
    const std::uint32_t i1 = mesh.indices[i + 1U];
    const std::uint32_t i2 = mesh.indices[i + 2U];
    if (i0 >= mesh.vertices.size() || i1 >= mesh.vertices.size() || i2 >= mesh.vertices.size()) {
      continue;
    }

    float t = 0.0f;
    if (intersect_triangle_mt(
          local_origin,
          local_dir,
          mesh.vertices[i0],
          mesh.vertices[i1],
          mesh.vertices[i2],
          t) &&
        t <= best_t) {
      best_t = t;
      hit = true;
      best_local_normal = Math::Vec3::cross(
        mesh.vertices[i1] - mesh.vertices[i0],
        mesh.vertices[i2] - mesh.vertices[i0]).normalized();
    }
  }

  if (!hit) {
    return false;
  }

  out_hit.distance = best_t;
  out_hit.point = ray.origin + (world_dir * best_t);
  out_hit.normal = rotation.rotate_vector(best_local_normal).normalized();
  return true;
}

bool raycast(const PhysicsRay& ray,
             const Broadphase& broadphase,
             const ShapeLookupFn& shapes,
             RaycastHit& out_hit,
             std::uint32_t layer_mask) {
  if (!shapes) {
    return false;
  }

  const Math::Vec3 dir = ray.direction.normalized();
  if (dir.length_squared() <= Math::EPSILON) {
    return false;
  }

  float best_t = ray.max_distance;
  bool found = false;

  for (const BroadphaseProxy& proxy : broadphase.get_proxies()) {
    if ((proxy.layer & layer_mask) == 0U) {
      continue;
    }
    float aabb_t = 0.0f;
    Math::Vec3 aabb_n{};
    if (!intersect_local_aabb(
          ray.origin,
          dir,
          best_t,
          proxy.world_aabb.min,
          proxy.world_aabb.max,
          aabb_t,
          aabb_n)) {
      continue;
    }

    if (const auto st = shapes(proxy.body_id)) {
      RaycastHit candidate{};
      PhysicsRay bounded_ray{ray.origin, dir, best_t};
      if (raycast_shape_transform(bounded_ray, *st, candidate) && candidate.distance <= best_t) {
        best_t = candidate.distance;
        candidate.body_id = proxy.body_id;
        out_hit = candidate;
        found = true;
      }
    }
  }

  return found;
}

void raycast_all(const PhysicsRay& ray,
                 const Broadphase& broadphase,
                 const ShapeLookupFn& shapes,
                 std::vector<RaycastHit>& out_hits,
                 std::uint32_t layer_mask) {
  out_hits.clear();
  if (!shapes) {
    return;
  }

  const Math::Vec3 dir = ray.direction.normalized();
  if (dir.length_squared() <= Math::EPSILON) {
    return;
  }

  const PhysicsRay norm_ray{ray.origin, dir, ray.max_distance};

  for (const BroadphaseProxy& proxy : broadphase.get_proxies()) {
    if ((proxy.layer & layer_mask) == 0U) {
      continue;
    }
    float aabb_t = 0.0f;
    Math::Vec3 aabb_n{};
    if (!intersect_local_aabb(
          norm_ray.origin,
          norm_ray.direction,
          norm_ray.max_distance,
          proxy.world_aabb.min,
          proxy.world_aabb.max,
          aabb_t,
          aabb_n)) {
      continue;
    }

    if (const auto st = shapes(proxy.body_id)) {
      RaycastHit candidate{};
      if (raycast_shape_transform(norm_ray, *st, candidate)) {
        candidate.body_id = proxy.body_id;
        out_hits.push_back(candidate);
      }
    }
  }

  std::sort(
    out_hits.begin(),
    out_hits.end(),
    [](const RaycastHit& a, const RaycastHit& b) {
      return a.distance < b.distance;
    });
}

bool sphere_cast(const PhysicsRay& ray,
                 float radius,
                 const Broadphase& broadphase,
                 const ShapeLookupFn& shapes,
                 RaycastHit& out_hit,
                 std::uint32_t layer_mask) {
  if (!shapes || radius < 0.0f) {
    return false;
  }

  const Math::Vec3 dir = ray.direction.normalized();
  if (dir.length_squared() <= Math::EPSILON) {
    return false;
  }

  float best_t = ray.max_distance;
  bool found = false;

  for (const BroadphaseProxy& proxy : broadphase.get_proxies()) {
    if ((proxy.layer & layer_mask) == 0U) {
      continue;
    }
    const AABB inflated_aabb = proxy.world_aabb.expanded(radius);
    float aabb_t = 0.0f;
    Math::Vec3 aabb_n{};
    if (!intersect_local_aabb(
          ray.origin,
          dir,
          best_t,
          inflated_aabb.min,
          inflated_aabb.max,
          aabb_t,
          aabb_n)) {
      continue;
    }

    if (const auto st = shapes(proxy.body_id)) {
      RaycastHit candidate{};
      PhysicsRay bounded_ray{ray.origin, dir, best_t};
      if (sweep_inflated_shape(bounded_ray, radius, *st, candidate) &&
          candidate.distance <= best_t) {
        best_t = candidate.distance;
        candidate.body_id = proxy.body_id;
        out_hit = candidate;
        found = true;
      }
    }
  }

  return found;
}

bool box_cast(const PhysicsRay& ray,
              const Math::Vec3& half_extents,
              const Math::Quat& orientation,
              const Broadphase& broadphase,
              const ShapeLookupFn& shapes,
              RaycastHit& out_hit,
              std::uint32_t layer_mask) {
  (void)orientation;
  const float effective_radius = half_extents.length();
  return sphere_cast(ray, effective_radius, broadphase, shapes, out_hit, layer_mask);
}

} // namespace KanVerse::Physics
