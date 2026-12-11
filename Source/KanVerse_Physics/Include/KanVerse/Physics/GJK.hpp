/**
 * @file GJK.hpp
 * @brief Gilbert–Johnson–Keerthi (GJK) convex intersection algorithm.
 *
 * Defines SimplexPoint, Simplex, compute_minkowski_support(), and
 * gjk_intersect() under KanVerse::Physics.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Physics/CollisionShapes.hpp>
#include <KanVerse/Physics/ContactManifold.hpp>

#include <array>
#include <cstdint>

namespace KanVerse::Physics {

/**
 * @struct SimplexPoint
 * @brief Minkowski difference support point paired with witness points on A and B.
 */
struct SimplexPoint {
  /// Minkowski difference point (point_a - point_b).
  Math::Vec3 point{Math::Vec3::zero()};

  /// Support witness point on body A in world space.
  Math::Vec3 point_a{Math::Vec3::zero()};

  /// Support witness point on body B in world space.
  Math::Vec3 point_b{Math::Vec3::zero()};
};

/**
 * @struct Simplex
 * @brief Up to 4-vertex GJK simplex passed to EPA on intersection.
 */
struct Simplex {
  /// Ordered simplex vertices (index 0 is most recently added).
  std::array<SimplexPoint, 4U> points{};

  /// Active vertex count in [0, 4].
  std::uint32_t count{0U};

  /**
   * @brief Prepends a new support point at index 0, shifting existing points back.
   *
   * @param pt Newly sampled SimplexPoint.
   */
  void push_front(const SimplexPoint& pt) noexcept {
    points = {pt, points[0], points[1], points[2]};
    if (count < 4U) {
      ++count;
    }
  }
};

/**
 * @brief Evaluates the Minkowski difference support S_A(d) - S_B(-d).
 *
 * @param shape_a ColliderShape of body A.
 * @param transform_a World transform of body A.
 * @param shape_b ColliderShape of body B.
 * @param transform_b World transform of body B.
 * @param direction Search direction in world space.
 * @return SimplexPoint containing Minkowski difference and A/B witness points.
 */
[[nodiscard]] SimplexPoint compute_minkowski_support(
  const ColliderShape& shape_a,
  const TransformState& transform_a,
  const ColliderShape& shape_b,
  const TransformState& transform_b,
  const Math::Vec3& direction) noexcept;

/**
 * @brief Tests whether two transformed convex shapes intersect using GJK.
 *
 * @param shape_a ColliderShape of body A.
 * @param transform_a World transform of body A.
 * @param shape_b ColliderShape of body B.
 * @param transform_b World transform of body B.
 * @param out_simplex Terminating simplex (4 vertices on intersection for EPA).
 * @param max_iterations Iteration cap preventing infinite loops (default 32).
 * @return true if the shapes intersect (origin enclosed), false otherwise.
 */
[[nodiscard]] bool gjk_intersect(
  const ColliderShape& shape_a,
  const TransformState& transform_a,
  const ColliderShape& shape_b,
  const TransformState& transform_b,
  Simplex& out_simplex,
  std::uint32_t max_iterations = 32U) noexcept;

} // namespace KanVerse::Physics
