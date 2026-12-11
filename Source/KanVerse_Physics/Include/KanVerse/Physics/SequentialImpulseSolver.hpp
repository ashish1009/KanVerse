/**
 * @file SequentialImpulseSolver.hpp
 * @brief Sequential Impulse (SI) contact & joint constraint solver.
 *
 * Defines SolverSettings and SequentialImpulseSolver under KanVerse::Physics
 * with warm-starting, Baumgarte stabilization, Coulomb friction, Distance /
 * Revolute / SpringDamper joints, and positional post-stabilization.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Physics/ContactManifold.hpp>
#include <KanVerse/Physics/Joints.hpp>

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace KanVerse::Physics {

struct PhysicsBodyState;

/**
 * @struct SolverSettings
 * @brief Tunable Sequential Impulse solver iteration and stabilization parameters.
 */
struct SolverSettings {
  /// Number of Sequential Impulse velocity solver iterations per fixed step.
  int velocity_iterations{10};

  /// Baumgarte positional error stabilization factor in [0, 1].
  float baumgarte_beta{0.2f};

  /// Allowed penetration slop in meters preventing resting stack jitter.
  float penetration_slop{0.005f};

  /// Minimum closing speed (m/s) required before restitution bounce is applied.
  float restitution_threshold{1.0f};

  /// Gentle post-solve positional projection factor for deep penetrations.
  float position_correction_percent{0.2f};
};

/**
 * @class SequentialImpulseSolver
 * @brief Projected Gauss-Seidel Sequential Impulse constraint solver.
 */
class SequentialImpulseSolver final {
public:
  /**
   * @brief Sets solver iteration and stabilization settings.
   */
  void set_settings(const SolverSettings& settings) noexcept {
    m_settings = settings;
  }

  /**
   * @brief Returns active solver settings.
   */
  [[nodiscard]] const SolverSettings& get_settings() const noexcept {
    return m_settings;
  }

  /**
   * @brief Solves all contact manifolds and joint constraints for one fixed step.
   *
   * @param bodies Map of body_id -> PhysicsBodyState modified in place.
   * @param manifolds Persistent ContactManifolds updated with cached impulses.
   * @param joints Active mechanical JointConstraints.
   * @param dt Fixed timestep duration in seconds.
   */
  void solve(std::unordered_map<std::uint64_t, PhysicsBodyState>& bodies,
             std::vector<ContactManifold>& manifolds,
             std::vector<JointConstraint>& joints,
             float dt) const;

private:
  void warm_start(std::unordered_map<std::uint64_t, PhysicsBodyState>& bodies,
                  const std::vector<ContactManifold>& manifolds) const;

  void solve_contacts(std::unordered_map<std::uint64_t, PhysicsBodyState>& bodies,
                      std::vector<ContactManifold>& manifolds,
                      float dt) const;

  void solve_joints(std::unordered_map<std::uint64_t, PhysicsBodyState>& bodies,
                    std::vector<JointConstraint>& joints,
                    float dt) const;

  void positional_correction(
    std::unordered_map<std::uint64_t, PhysicsBodyState>& bodies,
    const std::vector<ContactManifold>& manifolds) const;

  SolverSettings m_settings{};
};

} // namespace KanVerse::Physics
