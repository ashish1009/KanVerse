/**
 * @file CCD.hpp
 * @brief Time-of-Impact (TOI) Continuous Collision Detection for fast projectiles.
 *
 * Defines TOIResult, should_use_ccd(), compute_toi_swept_sphere(), and
 * resolve_ccd_step() under KanVerse::Physics to prevent tunneling through
 * thin static or dynamic colliders.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Vec3.hpp>

namespace KanVerse::Physics {

struct PhysicsBodyState;

/**
 * @struct TOIResult
 * @brief Time-of-Impact query result over a single fixed timestep [0, 1].
 */
struct TOIResult {
  /// True if a swept impact occurred within [0, 1] of the timestep.
  bool hit{false};

  /// Normalized Time of Impact in [0.0f, 1.0f] along `velocity * dt`.
  float toi{1.0f};

  /// World-space surface impact point.
  Math::Vec3 point{Math::Vec3::zero()};

  /// Outward world-space surface normal at the impact point.
  Math::Vec3 normal{Math::Vec3::up()};
};

/**
 * @brief Determines whether a body's motion warrants a swept CCD check this step.
 *
 * @param body Candidate PhysicsBodyState.
 * @param dt Fixed timestep duration in seconds.
 * @param min_speed_threshold Minimum linear speed (m/s) triggering CCD (default 10.0f).
 * @return true if speed exceeds threshold or displacement exceeds 0.5 * min_radius.
 */
[[nodiscard]] bool should_use_ccd(const PhysicsBodyState& body,
                                  float dt,
                                  float min_speed_threshold = 10.0f) noexcept;

/**
 * @brief Computes the swept-sphere Time of Impact of `moving` against `target`.
 *
 * Inflates `target`'s collider shape by `moving`'s conservative bounding radius
 * and casts a bounded ray along `moving.linear_velocity * dt`.
 *
 * @param moving Fast-moving dynamic PhysicsBodyState.
 * @param target Candidate obstacle PhysicsBodyState.
 * @param dt Fixed timestep duration in seconds.
 * @return TOIResult with normalized `toi`, world `point`, and `normal`.
 */
[[nodiscard]] TOIResult compute_toi_swept_sphere(
  const PhysicsBodyState& moving,
  const PhysicsBodyState& target,
  float dt) noexcept;

/**
 * @brief Advances `moving` to the TOI impact instant and reflects normal velocity.
 *
 * Positions `moving` at `toi.toi * dt` with a small skin offset along `toi.normal`,
 * then applies restitution to the closing normal velocity so the body bounces or
 * stops cleanly without tunneling.
 *
 * @param moving Dynamic PhysicsBodyState updated in place.
 * @param target Impacted obstacle PhysicsBodyState.
 * @param toi Valid TOIResult returned by compute_toi_swept_sphere().
 * @param dt Fixed timestep duration in seconds.
 */
void resolve_ccd_step(PhysicsBodyState& moving,
                      const PhysicsBodyState& target,
                      const TOIResult& toi,
                      float dt) noexcept;

} // namespace KanVerse::Physics
