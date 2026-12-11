/**
 * @file PhysicsWorld.hpp
 * @brief 3D RigidBody dynamics world with 1/60s fixed timestep accumulator.
 *
 * Defines PhysicsBodyState and PhysicsWorld under KanVerse::Physics,
 * implementing semi-implicit Euler integration, world inertia tensor updates,
 * Broadphase + Narrowphase manifold generation, substepping, and render
 * transform interpolation.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Mat4x4.hpp>
#include <KanVerse/Math/Quat.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Physics/Broadphase.hpp>
#include <KanVerse/Physics/CCD.hpp>
#include <KanVerse/Physics/CollisionShapes.hpp>
#include <KanVerse/Physics/ContactManifold.hpp>
#include <KanVerse/Physics/ECS/PhysicsComponents.hpp>
#include <KanVerse/Physics/Joints.hpp>
#include <KanVerse/Physics/SequentialImpulseSolver.hpp>
#include <KanVerse/Physics/TriggerVolume.hpp>

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace KanVerse::Physics {

/**
 * @struct PhysicsBodyState
 * @brief Simulation-side rigid body pose, velocity, inertia, and collider state.
 */
struct PhysicsBodyState {
  /// Unique body/entity identifier.
  std::uint64_t body_id{0U};

  /// Body simulation classification (Static, Dynamic, Kinematic).
  BodyType type{BodyType::Dynamic};

  /// Current world-space position in meters.
  Math::Vec3 position{Math::Vec3::zero()};

  /// Current world-space unit orientation quaternion.
  Math::Quat rotation{Math::Quat::identity()};

  /// World-space scale factors.
  Math::Vec3 scale{Math::Vec3::one()};

  /// Previous fixed-step position for render interpolation.
  Math::Vec3 prev_position{Math::Vec3::zero()};

  /// Previous fixed-step orientation for render interpolation.
  Math::Quat prev_rotation{Math::Quat::identity()};

  /// World-space linear velocity in m/s.
  Math::Vec3 linear_velocity{Math::Vec3::zero()};

  /// World-space angular velocity in rad/s.
  Math::Vec3 angular_velocity{Math::Vec3::zero()};

  /// Accumulated net force in Newtons.
  Math::Vec3 force_accumulator{Math::Vec3::zero()};

  /// Accumulated net torque in Newton-meters.
  Math::Vec3 torque_accumulator{Math::Vec3::zero()};

  /// Inverse mass (0 for Static/Kinematic).
  float inv_mass{1.0f};

  /// Inverse diagonal inertia in body-local space.
  Math::Vec3 inv_local_inertia{1.0f, 1.0f, 1.0f};

  /// Cached inverse inertia tensor in world space (upper 3x3).
  Math::Mat4x4 inv_world_inertia{Math::Mat4x4::zero()};

  /// Linear damping coefficient per second.
  float linear_damping{0.05f};

  /// Angular damping coefficient per second.
  float angular_damping{0.05f};

  /// Coefficient of restitution in [0, 1].
  float restitution{0.2f};

  /// Coulomb friction coefficient (>= 0).
  float friction{0.5f};

  /// Enables gravity acceleration for Dynamic bodies.
  bool use_gravity{true};

  /// Sleep state skipping integration when inactive.
  bool is_sleeping{false};

  /// Collision shape descriptor.
  ColliderShape shape{};

  /// Bitmask collision layer.
  std::uint32_t layer{0xFFFFFFFFU};

  /// Trigger flag disabling physical contact resolution.
  bool is_trigger{false};

  /// Enables Continuous Collision Detection (TOI) for fast-moving projectiles.
  bool enable_ccd{false};
};

/**
 * @class PhysicsWorld
 * @brief Deterministic 1/60s fixed-timestep 3D rigid body simulation world.
 */
class PhysicsWorld final {
public:
  /// Fixed physics simulation step duration (1/60s).
  static constexpr float k_fixed_dt{1.0f / 60.0f};

  /// Maximum substeps executed per variable frame to prevent spiral-of-death.
  static constexpr int k_max_substeps{4};

  /**
   * @brief Sets the world gravitational acceleration vector (default -9.81 Y).
   *
   * @param gravity Gravity vector in m/s^2.
   */
  void set_gravity(const Math::Vec3& gravity) noexcept {
    m_gravity = gravity;
  }

  /**
   * @brief Returns the active world gravity vector in m/s^2.
   */
  [[nodiscard]] const Math::Vec3& get_gravity() const noexcept {
    return m_gravity;
  }

  /**
   * @brief Inserts a new body or updates an existing body's simulation state.
   *
   * @param body PhysicsBodyState descriptor.
   */
  void add_or_update_body(const PhysicsBodyState& body);

  /**
   * @brief Removes a body and its associated broadphase proxy/manifolds.
   *
   * @param body_id Identifier of the body to remove.
   */
  void remove_body(std::uint64_t body_id);

  /**
   * @brief Clears all bodies, broadphase proxies, manifolds, and accumulator state.
   */
  void clear() noexcept;

  /**
   * @brief Adds or replaces a mechanical JointConstraint by joint_id.
   *
   * @param joint JointConstraint descriptor.
   */
  void add_joint(const JointConstraint& joint);

  /**
   * @brief Removes a JointConstraint by joint_id if present.
   *
   * @param joint_id Identifier of the joint to remove.
   */
  void remove_joint(std::uint64_t joint_id);

  /**
   * @brief Clears all registered JointConstraints.
   */
  void clear_joints() noexcept;

  /**
   * @brief Returns mutable access to the SequentialImpulseSolver.
   */
  [[nodiscard]] SequentialImpulseSolver& get_solver() noexcept {
    return m_solver;
  }

  /**
   * @brief Registers a callback invoked for TriggerEnter, Stay, and Exit events.
   *
   * @param callback TriggerCallback invoked after each fixed step.
   */
  void set_trigger_callback(TriggerCallback callback);

  /**
   * @brief Returns all TriggerEvents dispatched during the most recent fixed step.
   */
  [[nodiscard]] const std::vector<TriggerEvent>& get_trigger_events() const noexcept {
    return m_trigger_events;
  }

  /**
   * @brief Advances simulation using a fixed 1/60s accumulator with substepping.
   *
   * @param delta_time Variable frame delta time in seconds.
   * @return Number of fixed physics substeps executed this frame.
   */
  int step(float delta_time);

  /**
   * @brief Executes a single deterministic physics substep of duration `dt`.
   *
   * @param dt Fixed timestep duration in seconds.
   */
  void fixed_step(float dt);

  /**
   * @brief Computes the render-interpolated pose using m_interpolation_alpha.
   *
   * @param body_id Target body identifier.
   * @param out_pos Receives linearly interpolated world position.
   * @param out_rot Receives spherically interpolated world orientation.
   * @return true if `body_id` exists in the world, false otherwise.
   */
  [[nodiscard]] bool get_interpolated_transform(std::uint64_t body_id,
                                                Math::Vec3& out_pos,
                                                Math::Quat& out_rot) const noexcept;

  /**
   * @brief Returns a pointer to a body's state, or nullptr if not found.
   */
  [[nodiscard]] PhysicsBodyState* get_body(std::uint64_t body_id) noexcept;

  /**
   * @brief Returns a const pointer to a body's state, or nullptr if not found.
   */
  [[nodiscard]] const PhysicsBodyState* get_body(std::uint64_t body_id) const noexcept;

  /**
   * @brief Returns the current substep interpolation alpha in [0, 1).
   */
  [[nodiscard]] float get_interpolation_alpha() const noexcept {
    return m_interpolation_alpha;
  }

  /**
   * @brief Returns read-only access to the Broadphase accelerator.
   */
  [[nodiscard]] const Broadphase& get_broadphase() const noexcept {
    return m_broadphase;
  }

  /**
   * @brief Returns the active contact manifolds generated during the last step.
   */
  [[nodiscard]] const std::vector<ContactManifold>& get_manifolds() const noexcept {
    return m_manifolds;
  }

  /**
   * @brief Returns mutable access to active contact manifolds for constraint solvers.
   */
  [[nodiscard]] std::vector<ContactManifold>& get_manifolds() noexcept {
    return m_manifolds;
  }

  /**
   * @brief Returns the number of registered physics bodies.
   */
  [[nodiscard]] std::size_t get_body_count() const noexcept {
    return m_bodies.size();
  }

private:
  void update_world_inertia(PhysicsBodyState& body) noexcept;

  Math::Vec3 m_gravity{0.0f, -9.81f, 0.0f};
  float m_accumulator{0.0f};
  float m_interpolation_alpha{0.0f};

  std::unordered_map<std::uint64_t, PhysicsBodyState> m_bodies;
  Broadphase m_broadphase;
  std::vector<BroadphasePair> m_candidate_pairs;
  std::vector<ContactManifold> m_manifolds;
  std::vector<JointConstraint> m_joints;
  SequentialImpulseSolver m_solver;
  TriggerTracker m_trigger_tracker;
  std::vector<TriggerEvent> m_trigger_events;
};

} // namespace KanVerse::Physics
