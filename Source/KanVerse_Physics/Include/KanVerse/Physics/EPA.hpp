/**
 * @file EPA.hpp
 * @brief Expanding Polytope Algorithm (EPA) and convex narrowphase dispatcher.
 *
 * Defines EPAResult, epa_penetration(), and collide_convex() under
 * KanVerse::Physics for exact contact normals, penetration depths, witness
 * points, and persistent ContactManifold updates.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Physics/CollisionShapes.hpp>
#include <KanVerse/Physics/ContactManifold.hpp>
#include <KanVerse/Physics/GJK.hpp>

#include <cstdint>

namespace KanVerse::Physics {

/**
 * @struct EPAResult
 * @brief Penetration depth, contact normal, and witness points produced by EPA.
 */
struct EPAResult {
  /// True if EPA converged to a valid minimum translation vector.
  bool valid{false};

  /// Unit contact normal pointing from body A toward body B.
  Math::Vec3 normal{Math::Vec3::up()};

  /// Positive penetration depth along `normal` in meters.
  float depth{0.0f};

  /// World-space contact witness point on body A.
  Math::Vec3 contact_a{Math::Vec3::zero()};

  /// World-space contact witness point on body B.
  Math::Vec3 contact_b{Math::Vec3::zero()};
};

/**
 * @brief Computes exact penetration depth, normal, and witness points via EPA.
 *
 * @param shape_a ColliderShape of body A.
 * @param transform_a World transform of body A.
 * @param shape_b ColliderShape of body B.
 * @param transform_b World transform of body B.
 * @param initial_simplex Terminating Simplex returned by gjk_intersect().
 * @param max_iterations Expansion iteration cap (default 64).
 * @return EPAResult containing validity, unit normal, depth, and witness points.
 */
[[nodiscard]] EPAResult epa_penetration(
  const ColliderShape& shape_a,
  const TransformState& transform_a,
  const ColliderShape& shape_b,
  const TransformState& transform_b,
  const Simplex& initial_simplex,
  std::uint32_t max_iterations = 64U);

/**
 * @brief Runs narrowphase collision detection and updates a persistent ContactManifold.
 *
 * Uses analytical fast paths for Sphere-Sphere and Sphere-Plane pairs, and
 * falls back to GJK + EPA for general convex pairs.
 *
 * @param body_a_id Identifier of body A.
 * @param shape_a ColliderShape of body A.
 * @param transform_a World transform of body A.
 * @param body_b_id Identifier of body B.
 * @param shape_b ColliderShape of body B.
 * @param transform_b World transform of body B.
 * @param out_manifold Persistent ContactManifold updated in place on contact.
 * @return true if the two shapes are colliding, false otherwise.
 */
[[nodiscard]] bool collide_convex(
  std::uint64_t body_a_id,
  const ColliderShape& shape_a,
  const TransformState& transform_a,
  std::uint64_t body_b_id,
  const ColliderShape& shape_b,
  const TransformState& transform_b,
  ContactManifold& out_manifold);

} // namespace KanVerse::Physics
