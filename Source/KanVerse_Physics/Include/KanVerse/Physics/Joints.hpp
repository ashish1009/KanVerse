/**
 * @file Joints.hpp
 * @brief Rigid body joint constraint definitions (Distance, Revolute, SpringDamper).
 *
 * Defines JointType and JointConstraint under KanVerse::Physics for
 * connecting pairs of physics bodies with distance rods, hinges, or springs.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Vec3.hpp>

#include <cstdint>

namespace KanVerse::Physics {

/**
 * @enum JointType
 * @brief Supported multi-body mechanical joint classifications.
 */
enum class JointType : std::uint8_t {
  Distance = 0,
  Revolute,
  SpringDamper
};

/**
 * @struct JointConstraint
 * @brief Constraint descriptor linking two bodies via local anchor points and axes.
 */
struct JointConstraint {
  /// Unique joint identifier.
  std::uint64_t joint_id{0U};

  /// First constrained body identifier.
  std::uint64_t body_a{0U};

  /// Second constrained body identifier.
  std::uint64_t body_b{0U};

  /// Mechanical joint type.
  JointType type{JointType::Distance};

  /// Anchor point in body A's local space.
  Math::Vec3 local_anchor_a{Math::Vec3::zero()};

  /// Anchor point in body B's local space.
  Math::Vec3 local_anchor_b{Math::Vec3::zero()};

  /// Hinge axis in body A's local space (used by Revolute joints).
  Math::Vec3 local_axis_a{Math::Vec3::up()};

  /// Target anchor separation in meters (used by Distance and SpringDamper).
  float rest_length{1.0f};

  /// Spring stiffness coefficient k in N/m (used by SpringDamper).
  float stiffness{50.0f};

  /// Damping coefficient c in N*s/m (used by SpringDamper).
  float damping{5.0f};

  /// Enables angular limits on Revolute joints when true.
  bool enable_limits{false};

  /// Minimum Revolute angle in radians (default -90 deg).
  float lower_limit{-1.5707963f};

  /// Maximum Revolute angle in radians (default +90 deg).
  float upper_limit{1.5707963f};

  /// Cached normal/distance impulse for warm starting.
  float accumulated_impulse{0.0f};
};

} // namespace KanVerse::Physics
