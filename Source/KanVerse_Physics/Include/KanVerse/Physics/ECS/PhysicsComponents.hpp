/**
 * @file PhysicsComponents.hpp
 * @brief ECS RigidBody3DComponent, ColliderComponent, and inertia tensor helpers.
 *
 * Defines BodyType, RigidBody3DComponent, ColliderComponent,
 * compute_box_inertia(), and compute_sphere_inertia() under KanVerse::Physics.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Physics/CollisionShapes.hpp>

#include <algorithm>
#include <cstdint>

namespace KanVerse::Physics {

/**
 * @enum BodyType
 * @brief Simulation classification controlling integration and mass response.
 */
enum class BodyType : std::uint8_t {
  Static = 0,
  Dynamic,
  Kinematic
};

/**
 * @brief Computes diagonal local-space inertia tensor for a solid cuboid.
 *
 * @param mass Body mass in kilograms (> 0).
 * @param half_extents Box half-sizes along X, Y, Z in meters.
 * @return Principal moments of inertia (Ix, Iy, Iz).
 */
[[nodiscard]] constexpr Math::Vec3 compute_box_inertia(
  float mass,
  const Math::Vec3& half_extents) noexcept {
  if (mass <= 0.0f) {
    return Math::Vec3::zero();
  }
  const float fx = 2.0f * half_extents.x;
  const float fy = 2.0f * half_extents.y;
  const float fz = 2.0f * half_extents.z;
  const float k = mass / 12.0f;
  return Math::Vec3{
    k * ((fy * fy) + (fz * fz)),
    k * ((fx * fx) + (fz * fz)),
    k * ((fx * fx) + (fy * fy))
  };
}

/**
 * @brief Computes diagonal local-space inertia tensor for a solid sphere.
 *
 * @param mass Body mass in kilograms (> 0).
 * @param radius Sphere radius in meters.
 * @return Principal moments of inertia (Ix, Iy, Iz).
 */
[[nodiscard]] constexpr Math::Vec3 compute_sphere_inertia(
  float mass,
  float radius) noexcept {
  if (mass <= 0.0f || radius <= 0.0f) {
    return Math::Vec3::zero();
  }
  const float i = 0.4f * mass * radius * radius;
  return Math::Vec3{i, i, i};
}

/**
 * @struct RigidBody3DComponent
 * @brief 3D rigid body dynamics properties, velocities, and force accumulators.
 */
struct RigidBody3DComponent {
  /// Simulation behavior (Static, Dynamic, Kinematic).
  BodyType type{BodyType::Dynamic};

  /// Total mass in kilograms (ignored for Static/Kinematic).
  float mass{1.0f};

  /// Cached inverse mass (0.0f for Static/Kinematic).
  float inv_mass{1.0f};

  /// Principal moments of inertia in body-local space.
  Math::Vec3 local_inertia{1.0f, 1.0f, 1.0f};

  /// Cached inverse local inertia (0.0f components for locked/static axes).
  Math::Vec3 inv_local_inertia{1.0f, 1.0f, 1.0f};

  /// World-space linear velocity in meters per second.
  Math::Vec3 linear_velocity{Math::Vec3::zero()};

  /// World-space angular velocity in radians per second.
  Math::Vec3 angular_velocity{Math::Vec3::zero()};

  /// Accumulated net force in Newtons for the next fixed step.
  Math::Vec3 force_accumulator{Math::Vec3::zero()};

  /// Accumulated net torque in Newton-meters for the next fixed step.
  Math::Vec3 torque_accumulator{Math::Vec3::zero()};

  /// Linear velocity damping factor per second in [0, 1].
  float linear_damping{0.05f};

  /// Angular velocity damping factor per second in [0, 1].
  float angular_damping{0.05f};

  /// Coefficient of restitution (bounciness) in [0, 1].
  float restitution{0.2f};

  /// Coulomb surface friction coefficient (>= 0).
  float friction{0.5f};

  /// Enables world gravity integration when true (Dynamic bodies only).
  bool use_gravity{true};

  /// Sleep flag skipping integration when at rest.
  bool is_sleeping{false};

  /**
   * @brief Sets mass and updates inv_mass (clamped to 0 for Static/Kinematic).
   *
   * @param in_mass Mass in kilograms.
   */
  void set_mass(float in_mass) noexcept {
    mass = std::max(0.0f, in_mass);
    if (type != BodyType::Dynamic || mass <= Math::EPSILON) {
      inv_mass = 0.0f;
    } else {
      inv_mass = 1.0f / mass;
    }
  }

  /**
   * @brief Sets local inertia tensor and updates inv_local_inertia.
   *
   * @param inertia Principal moments of inertia (Ix, Iy, Iz).
   */
  void set_local_inertia(const Math::Vec3& inertia) noexcept {
    local_inertia = inertia;
    if (type != BodyType::Dynamic) {
      inv_local_inertia = Math::Vec3::zero();
      return;
    }
    inv_local_inertia = Math::Vec3{
      (inertia.x > Math::EPSILON) ? (1.0f / inertia.x) : 0.0f,
      (inertia.y > Math::EPSILON) ? (1.0f / inertia.y) : 0.0f,
      (inertia.z > Math::EPSILON) ? (1.0f / inertia.z) : 0.0f
    };
  }

  /**
   * @brief Accumulates a world-space force applied at the center of mass.
   *
   * @param force Force vector in Newtons.
   */
  void apply_force(const Math::Vec3& force) noexcept {
    if (type != BodyType::Dynamic) {
      return;
    }
    is_sleeping = false;
    force_accumulator += force;
  }

  /**
   * @brief Accumulates a world-space force and resulting torque at `world_point`.
   *
   * @param force Force vector in Newtons.
   * @param world_point Point of application in world space.
   * @param center_of_mass Body center of mass in world space.
   */
  void apply_force_at_point(const Math::Vec3& force,
                            const Math::Vec3& world_point,
                            const Math::Vec3& center_of_mass) noexcept {
    if (type != BodyType::Dynamic) {
      return;
    }
    is_sleeping = false;
    force_accumulator += force;
    torque_accumulator += Math::Vec3::cross(world_point - center_of_mass, force);
  }

  /**
   * @brief Accumulates a world-space torque.
   *
   * @param torque Torque vector in Newton-meters.
   */
  void apply_torque(const Math::Vec3& torque) noexcept {
    if (type != BodyType::Dynamic) {
      return;
    }
    is_sleeping = false;
    torque_accumulator += torque;
  }

  /**
   * @brief Immediately applies a linear velocity impulse (j * inv_mass).
   *
   * @param impulse Linear impulse vector in Newton-seconds.
   */
  void apply_impulse(const Math::Vec3& impulse) noexcept {
    if (type != BodyType::Dynamic) {
      return;
    }
    is_sleeping = false;
    linear_velocity += impulse * inv_mass;
  }
};

/**
 * @struct ColliderComponent
 * @brief Attaches a collision shape, layer mask, and trigger flag to an entity.
 */
struct ColliderComponent {
  /// Collision shape descriptor (Box, Sphere, Plane, Mesh).
  ColliderShape shape{};

  /// Local-space collider offset relative to the entity's TransformComponent.
  Math::Vec3 offset{Math::Vec3::zero()};

  /// Bitmask collision layer filter.
  std::uint32_t layer{0xFFFFFFFFU};

  /// When true, generates overlap events without physical impulse resolution.
  bool is_trigger{false};
};

} // namespace KanVerse::Physics
