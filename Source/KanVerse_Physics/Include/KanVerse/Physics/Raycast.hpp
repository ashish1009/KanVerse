/**
 * @file Raycast.hpp
 * @brief Analytical ray/shape intersection and Raycast, RaycastAll, SphereCast, BoxCast queries.
 *
 * Defines PhysicsRay, RaycastHit, ShapeTransform, and spatial query functions
 * under KanVerse::Physics for Box, Sphere, Plane, and Mesh colliders.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Quat.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Physics/Broadphase.hpp>
#include <KanVerse/Physics/CollisionShapes.hpp>

#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

namespace KanVerse::Physics {

/**
 * @struct PhysicsRay
 * @brief Bounded 3D query ray defined by origin, unit direction, and max distance.
 */
struct PhysicsRay {
  /// World-space ray origin.
  Math::Vec3 origin{Math::Vec3::zero()};

  /// World-space ray direction (normalized internally if needed).
  Math::Vec3 direction{Math::Vec3::forward()};

  /// Maximum traversal distance in meters.
  float max_distance{1000.0f};
};

/**
 * @struct RaycastHit
 * @brief Closest or enumerated hit result from a spatial ray/shape cast.
 */
struct RaycastHit {
  /// Hit body identifier.
  std::uint64_t body_id{0U};

  /// Distance along the cast ray from origin to impact point.
  float distance{0.0f};

  /// World-space surface impact point.
  Math::Vec3 point{Math::Vec3::zero()};

  /// Outward world-space surface normal at the impact point.
  Math::Vec3 normal{Math::Vec3::up()};
};

/**
 * @struct ShapeTransform
 * @brief ColliderShape paired with its world-space transform for spatial queries.
 */
struct ShapeTransform {
  /// Collider shape descriptor.
  ColliderShape shape{};

  /// World-space position.
  Math::Vec3 position{Math::Vec3::zero()};

  /// World-space orientation quaternion.
  Math::Quat rotation{Math::Quat::identity()};

  /// World-space scale factors.
  Math::Vec3 scale{Math::Vec3::one()};
};

/// Callback resolving a body_id to its ShapeTransform for narrow-phase ray/cast tests.
using ShapeLookupFn = std::function<std::optional<ShapeTransform>(std::uint64_t)>;

/**
 * @brief Tests analytical ray intersection against an oriented BoxShape.
 */
[[nodiscard]] bool raycast_box(const PhysicsRay& ray,
                               const BoxShape& box,
                               const Math::Vec3& position,
                               const Math::Quat& rotation,
                               const Math::Vec3& scale,
                               RaycastHit& out_hit) noexcept;

/**
 * @brief Tests analytical ray intersection against a transformed SphereShape.
 */
[[nodiscard]] bool raycast_sphere(const PhysicsRay& ray,
                                  const SphereShape& sphere,
                                  const Math::Vec3& position,
                                  const Math::Quat& rotation,
                                  const Math::Vec3& scale,
                                  RaycastHit& out_hit) noexcept;

/**
 * @brief Tests analytical ray intersection against a PlaneShape.
 */
[[nodiscard]] bool raycast_plane(const PhysicsRay& ray,
                                 const PlaneShape& plane,
                                 const Math::Vec3& position,
                                 const Math::Quat& rotation,
                                 RaycastHit& out_hit) noexcept;

/**
 * @brief Tests ray intersection against a MeshShape using local AABB + Möller–Trumbore.
 */
[[nodiscard]] bool raycast_mesh(const PhysicsRay& ray,
                                const MeshShape& mesh,
                                const Math::Vec3& position,
                                const Math::Quat& rotation,
                                const Math::Vec3& scale,
                                RaycastHit& out_hit) noexcept;

/**
 * @brief Casts a ray through the broadphase and returns the closest hit.
 */
[[nodiscard]] bool raycast(const PhysicsRay& ray,
                           const Broadphase& broadphase,
                           const ShapeLookupFn& shapes,
                           RaycastHit& out_hit,
                           std::uint32_t layer_mask = 0xFFFFFFFFU);

/**
 * @brief Casts a ray through the broadphase and returns all hits sorted nearest-first.
 */
void raycast_all(const PhysicsRay& ray,
                 const Broadphase& broadphase,
                 const ShapeLookupFn& shapes,
                 std::vector<RaycastHit>& out_hits,
                 std::uint32_t layer_mask = 0xFFFFFFFFU);

/**
 * @brief Sweeps a sphere of `radius` along `ray` and returns the closest hit.
 */
[[nodiscard]] bool sphere_cast(const PhysicsRay& ray,
                               float radius,
                               const Broadphase& broadphase,
                               const ShapeLookupFn& shapes,
                               RaycastHit& out_hit,
                               std::uint32_t layer_mask = 0xFFFFFFFFU);

/**
 * @brief Sweeps an oriented box along `ray` and returns the closest hit.
 */
[[nodiscard]] bool box_cast(const PhysicsRay& ray,
                            const Math::Vec3& half_extents,
                            const Math::Quat& orientation,
                            const Broadphase& broadphase,
                            const ShapeLookupFn& shapes,
                            RaycastHit& out_hit,
                            std::uint32_t layer_mask = 0xFFFFFFFFU);

} // namespace KanVerse::Physics
