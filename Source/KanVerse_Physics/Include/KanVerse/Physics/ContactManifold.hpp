/**
 * @file ContactManifold.hpp
 * @brief 4-point persistent contact manifold with warm-start impulse caching.
 *
 * Defines TransformState, ContactPoint, and ContactManifold under
 * KanVerse::Physics for narrowphase collision reporting, feature matching,
 * 4-point area-maximizing manifold reduction, and inter-frame refresh.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Quat.hpp>
#include <KanVerse/Math/Vec3.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace KanVerse::Physics {

/**
 * @struct TransformState
 * @brief Lightweight world-space pose (position, rotation, scale) for a physics body.
 */
struct TransformState {
  /// World-space origin position in meters.
  Math::Vec3 position{Math::Vec3::zero()};

  /// World-space unit orientation quaternion.
  Math::Quat rotation{Math::Quat::identity()};

  /// World-space scale multipliers.
  Math::Vec3 scale{Math::Vec3::one()};
};

/**
 * @struct ContactPoint
 * @brief Single narrowphase contact sample with cached warm-start impulses.
 */
struct ContactPoint {
  /// Contact witness point on body A in world space.
  Math::Vec3 world_point_a{Math::Vec3::zero()};

  /// Contact witness point on body B in world space.
  Math::Vec3 world_point_b{Math::Vec3::zero()};

  /// Contact witness point in body A's local space.
  Math::Vec3 local_point_a{Math::Vec3::zero()};

  /// Contact witness point in body B's local space.
  Math::Vec3 local_point_b{Math::Vec3::zero()};

  /// Unit contact normal pointing from body A toward body B.
  Math::Vec3 normal{Math::Vec3::up()};

  /// Positive penetration depth along `normal` in meters.
  float penetration{0.0f};

  /// Cached normal impulse accumulated by the solver for warm starting.
  float normal_impulse{0.0f};

  /// Cached tangential friction impulses along the two tangent basis axes.
  float tangent_impulse[2]{0.0f, 0.0f};

  /// Optional topological feature identifier for cross-frame contact matching.
  std::uint64_t feature_id{0U};
};

/**
 * @struct ContactManifold
 * @brief Persistent 4-point contact manifold between a pair of colliding bodies.
 */
struct ContactManifold {
  /// Maximum number of retained contact points per body pair.
  static constexpr std::size_t k_max_contacts{4U};

  /// Identifier of the first body in the pair.
  std::uint64_t body_a{0U};

  /// Identifier of the second body in the pair.
  std::uint64_t body_b{0U};

  /// Fixed-capacity array of active contact points.
  std::array<ContactPoint, k_max_contacts> points{};

  /// Active number of valid entries in `points` ([0, 4]).
  std::uint32_t count{0U};

  /**
   * @brief Inserts or updates a contact point while preserving warm-start impulses.
   *
   * Matches existing contacts by `feature_id` (when non-zero) or local-space
   * proximity. When all 4 slots are full, retains the deepest contact and
   * selects the remaining 3 points to maximize the contact quad area.
   *
   * @param new_point Newly generated contact sample.
   */
  void add_or_update_point(const ContactPoint& new_point) noexcept {
    constexpr float k_match_threshold_sq = 0.02f * 0.02f;

    for (std::uint32_t i = 0; i < count; ++i) {
      ContactPoint& existing = points[i];
      const bool feature_match =
        (new_point.feature_id != 0U) && (existing.feature_id == new_point.feature_id);
      const float dist_a_sq = (existing.local_point_a - new_point.local_point_a).length_squared();
      const float dist_b_sq = (existing.local_point_b - new_point.local_point_b).length_squared();

      if (feature_match ||
          (dist_a_sq <= k_match_threshold_sq && dist_b_sq <= k_match_threshold_sq)) {
        const float cached_normal_imp = existing.normal_impulse;
        const float cached_tan0 = existing.tangent_impulse[0];
        const float cached_tan1 = existing.tangent_impulse[1];
        existing = new_point;
        existing.normal_impulse = cached_normal_imp;
        existing.tangent_impulse[0] = cached_tan0;
        existing.tangent_impulse[1] = cached_tan1;
        return;
      }
    }

    if (count < k_max_contacts) {
      points[count++] = new_point;
      return;
    }

    // 4-point reduction: keep the deepest contact and maximize the quad area.
    std::array<ContactPoint, k_max_contacts + 1U> candidates{
      points[0], points[1], points[2], points[3], new_point
    };

    std::size_t deepest_idx = 0U;
    float max_penetration = candidates[0].penetration;
    for (std::size_t i = 1U; i < candidates.size(); ++i) {
      if (candidates[i].penetration > max_penetration) {
        max_penetration = candidates[i].penetration;
        deepest_idx = i;
      }
    }

    const auto quad_area_sq = [&candidates](std::size_t skip_idx) noexcept -> float {
      std::array<Math::Vec3, 4U> q{};
      std::size_t qi = 0U;
      for (std::size_t i = 0U; i < candidates.size(); ++i) {
        if (i != skip_idx) {
          q[qi++] = candidates[i].local_point_a;
        }
      }
      const float a0 = Math::Vec3::cross(q[1] - q[0], q[2] - q[0]).length_squared();
      const float a1 = Math::Vec3::cross(q[2] - q[0], q[3] - q[0]).length_squared();
      const float a2 = Math::Vec3::cross(q[3] - q[1], q[0] - q[1]).length_squared();
      return std::max(a0, std::max(a1, a2));
    };

    std::size_t discard_idx = 0U;
    float best_area = -1.0f;
    for (std::size_t i = 0U; i < candidates.size(); ++i) {
      if (i == deepest_idx) {
        continue;
      }
      const float area = quad_area_sq(i);
      if (area > best_area) {
        best_area = area;
        discard_idx = i;
      }
    }

    std::uint32_t out_idx = 0U;
    for (std::size_t i = 0U; i < candidates.size(); ++i) {
      if (i != discard_idx) {
        points[out_idx++] = candidates[i];
      }
    }
    count = k_max_contacts;
  }

  /**
   * @brief Refreshes world-space witness points and prunes stale or separated contacts.
   *
   * @param a Current world transform of body A.
   * @param b Current world transform of body B.
   * @param breaking_threshold Maximum allowed separation/drift in meters.
   */
  void refresh_contacts(const TransformState& a,
                        const TransformState& b,
                        float breaking_threshold = 0.02f) noexcept {
    const float threshold_sq = breaking_threshold * breaking_threshold;
    std::uint32_t write_idx = 0U;

    for (std::uint32_t i = 0U; i < count; ++i) {
      ContactPoint cp = points[i];
      cp.world_point_a = a.position + a.rotation.rotate_vector(cp.local_point_a);
      cp.world_point_b = b.position + b.rotation.rotate_vector(cp.local_point_b);

      const Math::Vec3 delta = cp.world_point_a - cp.world_point_b;
      const float normal_sep = Math::Vec3::dot(delta, cp.normal);
      const Math::Vec3 tangent_drift = delta - (cp.normal * normal_sep);

      const bool still_penetrating = normal_sep >= -breaking_threshold;
      const bool within_tangent = tangent_drift.length_squared() <= threshold_sq;
      if (still_penetrating && within_tangent) {
        cp.penetration = std::max(0.0f, normal_sep);
        points[write_idx++] = cp;
      }
    }

    count = write_idx;
  }
};

} // namespace KanVerse::Physics
