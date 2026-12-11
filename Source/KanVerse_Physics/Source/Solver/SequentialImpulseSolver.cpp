/**
 * @file SequentialImpulseSolver.cpp
 * @brief Implementation of SequentialImpulseSolver for contacts and joints.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Physics/SequentialImpulseSolver.hpp>

#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Physics/PhysicsWorld.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace KanVerse::Physics {

namespace {

std::vector<std::array<float, ContactManifold::k_max_contacts>> g_restitution_biases;

[[nodiscard]] Math::Vec3 mul_mat3_vec3(const Math::Mat4x4& m,
                                         const Math::Vec3& v) noexcept {
  return Math::Vec3{
    (m.m[0][0] * v.x) + (m.m[1][0] * v.y) + (m.m[2][0] * v.z),
    (m.m[0][1] * v.x) + (m.m[1][1] * v.y) + (m.m[2][1] * v.z),
    (m.m[0][2] * v.x) + (m.m[1][2] * v.y) + (m.m[2][2] * v.z)
  };
}

void build_orthonormal_basis(const Math::Vec3& normal,
                             Math::Vec3& out_t0,
                             Math::Vec3& out_t1) noexcept {
  const Math::Vec3 ref =
    (std::fabs(normal.x) < 0.57735f) ? Math::Vec3::right() : Math::Vec3::up();
  out_t0 = Math::Vec3::cross(normal, ref).normalized();
  out_t1 = Math::Vec3::cross(normal, out_t0).normalized();
}

void apply_impulse_pair(PhysicsBodyState& a,
                        PhysicsBodyState& b,
                        const Math::Vec3& r_a,
                        const Math::Vec3& r_b,
                        const Math::Vec3& impulse) noexcept {
  if (a.type == BodyType::Dynamic && !a.is_sleeping) {
    a.linear_velocity -= impulse * a.inv_mass;
    a.angular_velocity -= mul_mat3_vec3(a.inv_world_inertia, Math::Vec3::cross(r_a, impulse));
  }
  if (b.type == BodyType::Dynamic && !b.is_sleeping) {
    b.linear_velocity += impulse * b.inv_mass;
    b.angular_velocity += mul_mat3_vec3(b.inv_world_inertia, Math::Vec3::cross(r_b, impulse));
  }
}

[[nodiscard]] float compute_effective_mass(const PhysicsBodyState& a,
                                           const PhysicsBodyState& b,
                                           const Math::Vec3& r_a,
                                           const Math::Vec3& r_b,
                                           const Math::Vec3& dir) noexcept {
  const float inv_mass_sum = a.inv_mass + b.inv_mass;
  const Math::Vec3 ra_cross_d = Math::Vec3::cross(r_a, dir);
  const Math::Vec3 rb_cross_d = Math::Vec3::cross(r_b, dir);

  const float ang_a = Math::Vec3::dot(
    Math::Vec3::cross(mul_mat3_vec3(a.inv_world_inertia, ra_cross_d), r_a),
    dir);
  const float ang_b = Math::Vec3::dot(
    Math::Vec3::cross(mul_mat3_vec3(b.inv_world_inertia, rb_cross_d), r_b),
    dir);

  const float denom = inv_mass_sum + ang_a + ang_b;
  return (denom > Math::EPSILON) ? (1.0f / denom) : 0.0f;
}

} // namespace

void SequentialImpulseSolver::solve(
  std::unordered_map<std::uint64_t, PhysicsBodyState>& bodies,
  std::vector<ContactManifold>& manifolds,
  std::vector<JointConstraint>& joints,
  float dt) const {
  if (dt <= 0.0f) {
    return;
  }

  g_restitution_biases.resize(manifolds.size());
  constexpr float k_rest_velocity_threshold = 0.5f;

  for (std::size_t mi = 0U; mi < manifolds.size(); ++mi) {
    g_restitution_biases[mi].fill(0.0f);
    ContactManifold& manifold = manifolds[mi];
    const auto it_a = bodies.find(manifold.body_a);
    const auto it_b = bodies.find(manifold.body_b);
    if (it_a == bodies.end() || it_b == bodies.end()) {
      continue;
    }

    const PhysicsBodyState& a = it_a->second;
    const PhysicsBodyState& b = it_b->second;
    const float restitution = std::max(a.restitution, b.restitution);

    for (std::uint32_t ci = 0U; ci < manifold.count; ++ci) {
      ContactPoint& cp = manifold.points[ci];
      const Math::Vec3 r_a = cp.world_point_a - a.position;
      const Math::Vec3 r_b = cp.world_point_b - b.position;
      const Math::Vec3 v_a = a.linear_velocity + Math::Vec3::cross(a.angular_velocity, r_a);
      const Math::Vec3 v_b = b.linear_velocity + Math::Vec3::cross(b.angular_velocity, r_b);
      const float vn = Math::Vec3::dot(v_b - v_a, cp.normal);

      if (vn < -k_rest_velocity_threshold && restitution > 0.0f) {
        g_restitution_biases[mi][ci] = -restitution * vn;
        cp.normal_impulse = 0.0f;
      }
    }
  }

  warm_start(bodies, manifolds);

  for (int iter = 0; iter < m_settings.velocity_iterations; ++iter) {
    solve_joints(bodies, joints, dt);
    solve_contacts(bodies, manifolds, dt);
  }

  positional_correction(bodies, manifolds);
}

void SequentialImpulseSolver::warm_start(
  std::unordered_map<std::uint64_t, PhysicsBodyState>& bodies,
  const std::vector<ContactManifold>& manifolds) const {
  for (const ContactManifold& manifold : manifolds) {
    const auto it_a = bodies.find(manifold.body_a);
    const auto it_b = bodies.find(manifold.body_b);
    if (it_a == bodies.end() || it_b == bodies.end()) {
      continue;
    }

    PhysicsBodyState& a = it_a->second;
    PhysicsBodyState& b = it_b->second;
    if (a.inv_mass + b.inv_mass <= 0.0f) {
      continue;
    }

    for (std::uint32_t i = 0U; i < manifold.count; ++i) {
      const ContactPoint& cp = manifold.points[i];
      Math::Vec3 t0{};
      Math::Vec3 t1{};
      build_orthonormal_basis(cp.normal, t0, t1);

      const Math::Vec3 r_a = cp.world_point_a - a.position;
      const Math::Vec3 r_b = cp.world_point_b - b.position;
      const Math::Vec3 total_impulse =
        (cp.normal * cp.normal_impulse) +
        (t0 * cp.tangent_impulse[0]) +
        (t1 * cp.tangent_impulse[1]);

      apply_impulse_pair(a, b, r_a, r_b, total_impulse);
    }
  }
}

void SequentialImpulseSolver::solve_contacts(
  std::unordered_map<std::uint64_t, PhysicsBodyState>& bodies,
  std::vector<ContactManifold>& manifolds,
  float dt) const {
  const float inv_dt = 1.0f / dt;

  for (std::size_t mi = 0U; mi < manifolds.size(); ++mi) {
    ContactManifold& manifold = manifolds[mi];
    const auto it_a = bodies.find(manifold.body_a);
    const auto it_b = bodies.find(manifold.body_b);
    if (it_a == bodies.end() || it_b == bodies.end()) {
      continue;
    }

    PhysicsBodyState& a = it_a->second;
    PhysicsBodyState& b = it_b->second;
    if (a.inv_mass + b.inv_mass <= 0.0f) {
      continue;
    }

    const float friction = std::sqrt(std::max(0.0f, a.friction * b.friction));

    for (std::uint32_t i = 0U; i < manifold.count; ++i) {
      ContactPoint& cp = manifold.points[i];
      const Math::Vec3 r_a = cp.world_point_a - a.position;
      const Math::Vec3 r_b = cp.world_point_b - b.position;

      // 1. Normal impulse with Baumgarte stabilization + precomputed restitution bias.
      {
        const Math::Vec3 v_a = a.linear_velocity + Math::Vec3::cross(a.angular_velocity, r_a);
        const Math::Vec3 v_b = b.linear_velocity + Math::Vec3::cross(b.angular_velocity, r_b);
        const Math::Vec3 v_rel = v_b - v_a;
        const float v_n = Math::Vec3::dot(v_rel, cp.normal);

        const float baumgarte =
          (m_settings.baumgarte_beta * inv_dt) *
          std::max(0.0f, cp.penetration - m_settings.penetration_slop);
        const float bounce =
          (mi < g_restitution_biases.size()) ? g_restitution_biases[mi][i] : 0.0f;
        const float target_vel = std::max(baumgarte, bounce);

        const float eff_mass = compute_effective_mass(a, b, r_a, r_b, cp.normal);
        const float delta_lambda = (-v_n + target_vel) * eff_mass;

        const float old_impulse = cp.normal_impulse;
        cp.normal_impulse = std::max(0.0f, old_impulse + delta_lambda);
        const float applied = cp.normal_impulse - old_impulse;

        apply_impulse_pair(a, b, r_a, r_b, cp.normal * applied);
      }

      // 2. Coulomb friction impulses along two orthonormal tangents.
      Math::Vec3 t0{};
      Math::Vec3 t1{};
      build_orthonormal_basis(cp.normal, t0, t1);
      const Math::Vec3 tangents[2]{t0, t1};
      const float max_friction = friction * cp.normal_impulse;

      for (std::size_t ti = 0U; ti < 2U; ++ti) {
        const Math::Vec3 v_a = a.linear_velocity + Math::Vec3::cross(a.angular_velocity, r_a);
        const Math::Vec3 v_b = b.linear_velocity + Math::Vec3::cross(b.angular_velocity, r_b);
        const float v_t = Math::Vec3::dot(v_b - v_a, tangents[ti]);

        const float eff_mass_t = compute_effective_mass(a, b, r_a, r_b, tangents[ti]);
        const float delta_lambda_t = -v_t * eff_mass_t;

        const float old_tan = cp.tangent_impulse[ti];
        cp.tangent_impulse[ti] = std::clamp(old_tan + delta_lambda_t, -max_friction, max_friction);
        const float applied_t = cp.tangent_impulse[ti] - old_tan;

        apply_impulse_pair(a, b, r_a, r_b, tangents[ti] * applied_t);
      }
    }
  }
}

void SequentialImpulseSolver::solve_joints(
  std::unordered_map<std::uint64_t, PhysicsBodyState>& bodies,
  std::vector<JointConstraint>& joints,
  float dt) const {
  const float inv_dt = 1.0f / dt;

  for (JointConstraint& joint : joints) {
    const auto it_a = bodies.find(joint.body_a);
    const auto it_b = bodies.find(joint.body_b);
    if (it_a == bodies.end() || it_b == bodies.end()) {
      continue;
    }

    PhysicsBodyState& a = it_a->second;
    PhysicsBodyState& b = it_b->second;
    if (a.inv_mass + b.inv_mass <= 0.0f) {
      continue;
    }

    const Math::Vec3 r_a = a.rotation.rotate_vector(joint.local_anchor_a);
    const Math::Vec3 r_b = b.rotation.rotate_vector(joint.local_anchor_b);
    const Math::Vec3 world_a = a.position + r_a;
    const Math::Vec3 world_b = b.position + r_b;

    const Math::Vec3 v_a = a.linear_velocity + Math::Vec3::cross(a.angular_velocity, r_a);
    const Math::Vec3 v_b = b.linear_velocity + Math::Vec3::cross(b.angular_velocity, r_b);
    const Math::Vec3 v_rel = v_b - v_a;

    switch (joint.type) {
      case JointType::Distance: {
        const Math::Vec3 delta = world_b - world_a;
        const float len = delta.length();
        const Math::Vec3 dir = (len > Math::EPSILON) ? (delta / len) : Math::Vec3::up();
        const float error = len - joint.rest_length;
        const float bias = (m_settings.baumgarte_beta * inv_dt) * error;
        const float eff_mass = compute_effective_mass(a, b, r_a, r_b, dir);
        const float lambda = -(Math::Vec3::dot(v_rel, dir) + bias) * eff_mass;
        apply_impulse_pair(a, b, r_a, r_b, dir * lambda);
        break;
      }

      case JointType::SpringDamper: {
        const Math::Vec3 delta = world_b - world_a;
        const float len = delta.length();
        const Math::Vec3 dir = (len > Math::EPSILON) ? (delta / len) : Math::Vec3::up();
        const float stretch = len - joint.rest_length;
        const float rel_speed = Math::Vec3::dot(v_rel, dir);
        const float spring_force = (-joint.stiffness * stretch) - (joint.damping * rel_speed);
        // Split impulse across iterations cleanly using dt / velocity_iterations.
        const float sub_dt = dt / static_cast<float>(std::max(1, m_settings.velocity_iterations));
        apply_impulse_pair(a, b, r_a, r_b, dir * (spring_force * sub_dt));
        break;
      }

      case JointType::Revolute: {
        // 1. Point-to-point positional constraint along world X, Y, Z.
        const Math::Vec3 pos_error = world_b - world_a;
        const Math::Vec3 axes[3]{
          Math::Vec3::right(),
          Math::Vec3::up(),
          Math::Vec3::back()
        };
        for (const Math::Vec3& axis : axes) {
          const Math::Vec3 cur_va = a.linear_velocity + Math::Vec3::cross(a.angular_velocity, r_a);
          const Math::Vec3 cur_vb = b.linear_velocity + Math::Vec3::cross(b.angular_velocity, r_b);
          const float vel_err = Math::Vec3::dot(cur_vb - cur_va, axis);
          const float bias =
            (m_settings.baumgarte_beta * inv_dt) * Math::Vec3::dot(pos_error, axis);
          const float eff_mass = compute_effective_mass(a, b, r_a, r_b, axis);
          const float lambda = -(vel_err + bias) * eff_mass;
          apply_impulse_pair(a, b, r_a, r_b, axis * lambda);
        }

        // 2. Angular hinge alignment perpendicular to hinge axis.
        const Math::Vec3 hinge_axis = a.rotation.rotate_vector(joint.local_axis_a).normalized();
        Math::Vec3 perp_u{};
        Math::Vec3 perp_v{};
        build_orthonormal_basis(hinge_axis, perp_u, perp_v);
        const Math::Vec3 ang_axes[2]{perp_u, perp_v};

        for (const Math::Vec3& ang_axis : ang_axes) {
          const float rel_w = Math::Vec3::dot(b.angular_velocity - a.angular_velocity, ang_axis);
          const float eff_ang_a = Math::Vec3::dot(mul_mat3_vec3(a.inv_world_inertia, ang_axis), ang_axis);
          const float eff_ang_b = Math::Vec3::dot(mul_mat3_vec3(b.inv_world_inertia, ang_axis), ang_axis);
          const float denom = eff_ang_a + eff_ang_b;
          if (denom > Math::EPSILON) {
            const float ang_lambda = -rel_w / denom;
            if (a.type == BodyType::Dynamic && !a.is_sleeping) {
              a.angular_velocity -= mul_mat3_vec3(a.inv_world_inertia, ang_axis * ang_lambda);
            }
            if (b.type == BodyType::Dynamic && !b.is_sleeping) {
              b.angular_velocity += mul_mat3_vec3(b.inv_world_inertia, ang_axis * ang_lambda);
            }
          }
        }
        break;
      }
    }
  }
}

void SequentialImpulseSolver::positional_correction(
  std::unordered_map<std::uint64_t, PhysicsBodyState>& bodies,
  const std::vector<ContactManifold>& manifolds) const {
  for (const ContactManifold& manifold : manifolds) {
    const auto it_a = bodies.find(manifold.body_a);
    const auto it_b = bodies.find(manifold.body_b);
    if (it_a == bodies.end() || it_b == bodies.end()) {
      continue;
    }

    PhysicsBodyState& a = it_a->second;
    PhysicsBodyState& b = it_b->second;
    const float inv_mass_sum = a.inv_mass + b.inv_mass;
    if (inv_mass_sum <= 0.0f) {
      continue;
    }

    float max_pen = 0.0f;
    Math::Vec3 best_normal{Math::Vec3::up()};
    for (std::uint32_t i = 0U; i < manifold.count; ++i) {
      if (manifold.points[i].penetration > max_pen) {
        max_pen = manifold.points[i].penetration;
        best_normal = manifold.points[i].normal;
      }
    }

    const float excess = std::max(0.0f, max_pen - m_settings.penetration_slop);
    if (excess <= 0.0f) {
      continue;
    }

    const Math::Vec3 correction =
      best_normal * ((excess / inv_mass_sum) * m_settings.position_correction_percent);
    if (a.type == BodyType::Dynamic && !a.is_sleeping) {
      a.position -= correction * a.inv_mass;
    }
    if (b.type == BodyType::Dynamic && !b.is_sleeping) {
      b.position += correction * b.inv_mass;
    }
  }
}

} // namespace KanVerse::Physics
