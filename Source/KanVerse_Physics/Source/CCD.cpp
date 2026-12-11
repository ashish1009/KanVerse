/**
 * @file CCD.cpp
 * @brief Implementation of Time-of-Impact Continuous Collision Detection.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Physics/CCD.hpp>

#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Physics/CollisionShapes.hpp>
#include <KanVerse/Physics/PhysicsWorld.hpp>
#include <KanVerse/Physics/Raycast.hpp>

#include <algorithm>
#include <cmath>

namespace KanVerse::Physics {

namespace {

[[nodiscard]] float compute_min_bounding_radius(const PhysicsBodyState& body) noexcept {
  const Math::Vec3 abs_scale{
    std::fabs(body.scale.x),
    std::fabs(body.scale.y),
    std::fabs(body.scale.z)
  };

  switch (body.shape.type) {
    case ColliderType::Sphere: {
      const float max_s = std::max(abs_scale.x, std::max(abs_scale.y, abs_scale.z));
      return std::max(0.01f, body.shape.sphere.radius * max_s);
    }
    case ColliderType::Box: {
      const float hx = body.shape.box.half_extents.x * abs_scale.x;
      const float hy = body.shape.box.half_extents.y * abs_scale.y;
      const float hz = body.shape.box.half_extents.z * abs_scale.z;
      return std::max(0.01f, std::min(hx, std::min(hy, hz)));
    }
    case ColliderType::Mesh: {
      const Math::Vec3 ext = body.shape.mesh.local_aabb.get_extents();
      const float ex = ext.x * abs_scale.x;
      const float ey = ext.y * abs_scale.y;
      const float ez = ext.z * abs_scale.z;
      return std::max(0.01f, std::min(ex, std::min(ey, ez)));
    }
    case ColliderType::Plane:
      return 0.05f;
  }
  return 0.05f;
}

} // namespace

bool should_use_ccd(const PhysicsBodyState& body,
                    float dt,
                    float min_speed_threshold) noexcept {
  if (body.type != BodyType::Dynamic || !body.enable_ccd || body.is_sleeping || dt <= 0.0f) {
    return false;
  }

  const float speed_sq = body.linear_velocity.length_squared();
  if (speed_sq >= (min_speed_threshold * min_speed_threshold)) {
    return true;
  }

  const float min_radius = compute_min_bounding_radius(body);
  const float disp_sq = speed_sq * (dt * dt);
  return disp_sq >= (0.25f * min_radius * min_radius);
}

TOIResult compute_toi_swept_sphere(const PhysicsBodyState& moving,
                                   const PhysicsBodyState& target,
                                   float dt) noexcept {
  TOIResult result{};
  if (dt <= 0.0f || target.is_trigger || moving.body_id == target.body_id) {
    return result;
  }

  const Math::Vec3 displacement = moving.linear_velocity * dt;
  const float disp_len = displacement.length();
  if (disp_len <= Math::EPSILON) {
    return result;
  }

  const float moving_radius = compute_min_bounding_radius(moving);
  const PhysicsRay ray{moving.position, displacement / disp_len, disp_len};

  ColliderShape inflated = target.shape;
  switch (target.shape.type) {
    case ColliderType::Box:
      inflated.box.half_extents =
        target.shape.box.half_extents + Math::Vec3{moving_radius, moving_radius, moving_radius};
      break;
    case ColliderType::Sphere:
      inflated.sphere.radius = target.shape.sphere.radius + moving_radius;
      break;
    case ColliderType::Plane:
      inflated.plane.distance = target.shape.plane.distance - moving_radius;
      break;
    case ColliderType::Mesh: {
      const AABB expanded = target.shape.mesh.local_aabb.expanded(moving_radius);
      inflated.type = ColliderType::Box;
      inflated.box.half_extents = expanded.get_extents();
      inflated.box.local_offset = expanded.get_center();
      break;
    }
  }

  RaycastHit hit{};
  bool did_hit = false;
  switch (inflated.type) {
    case ColliderType::Box:
      did_hit = raycast_box(
        ray, inflated.box, target.position, target.rotation, target.scale, hit);
      break;
    case ColliderType::Sphere:
      did_hit = raycast_sphere(
        ray, inflated.sphere, target.position, target.rotation, target.scale, hit);
      break;
    case ColliderType::Plane:
      did_hit = raycast_plane(
        ray, inflated.plane, target.position, target.rotation, hit);
      break;
    case ColliderType::Mesh:
      did_hit = raycast_mesh(
        ray, inflated.mesh, target.position, target.rotation, target.scale, hit);
      break;
  }

  if (!did_hit) {
    return result;
  }

  result.hit = true;
  result.toi = std::clamp(hit.distance / disp_len, 0.0f, 1.0f);
  result.point = hit.point;
  result.normal = hit.normal.normalized();
  return result;
}

void resolve_ccd_step(PhysicsBodyState& moving,
                      const PhysicsBodyState& target,
                      const TOIResult& toi,
                      float dt) noexcept {
  if (!toi.hit || dt <= 0.0f) {
    return;
  }

  constexpr float k_skin_margin = 0.002f;
  const Math::Vec3 impact_pos =
    moving.position + (moving.linear_velocity * (toi.toi * dt)) + (toi.normal * k_skin_margin);
  moving.position = impact_pos;

  const float vn = Math::Vec3::dot(moving.linear_velocity, toi.normal);
  if (vn < 0.0f) {
    const float restitution = std::max(moving.restitution, target.restitution);
    moving.linear_velocity -= toi.normal * ((1.0f + restitution) * vn);
  }
}

} // namespace KanVerse::Physics
