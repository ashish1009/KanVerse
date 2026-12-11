/**
 * @file PhysicsWorld.cpp
 * @brief Implementation of PhysicsWorld semi-implicit Euler dynamics and accumulator.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Physics/PhysicsWorld.hpp>

#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Physics/EPA.hpp>

#include <algorithm>
#include <cmath>

namespace KanVerse::Physics {

namespace {

[[nodiscard]] Math::Vec3 multiply_mat3_vec3(const Math::Mat4x4& m,
                                            const Math::Vec3& v) noexcept {
  return Math::Vec3{
    (m.m[0][0] * v.x) + (m.m[1][0] * v.y) + (m.m[2][0] * v.z),
    (m.m[0][1] * v.x) + (m.m[1][1] * v.y) + (m.m[2][1] * v.z),
    (m.m[0][2] * v.x) + (m.m[1][2] * v.y) + (m.m[2][2] * v.z)
  };
}

} // namespace

void PhysicsWorld::update_world_inertia(PhysicsBodyState& body) noexcept {
  if (body.type != BodyType::Dynamic) {
    body.inv_mass = 0.0f;
    body.inv_local_inertia = Math::Vec3::zero();
    body.inv_world_inertia = Math::Mat4x4::zero();
    return;
  }

  // I_world^-1 = R * diag(I_local^-1) * R^T
  const Math::Mat4x4 r = body.rotation.to_mat4();
  const Math::Vec3& il = body.inv_local_inertia;

  Math::Mat4x4 scaled_r = Math::Mat4x4::zero();
  scaled_r.columns[0] = r.columns[0] * il.x;
  scaled_r.columns[1] = r.columns[1] * il.y;
  scaled_r.columns[2] = r.columns[2] * il.z;
  scaled_r.columns[3].w = 1.0f;

  body.inv_world_inertia = scaled_r * r.transposed();
}

void PhysicsWorld::add_or_update_body(const PhysicsBodyState& body) {
  PhysicsBodyState copy = body;
  copy.rotation = copy.rotation.normalized();
  update_world_inertia(copy);
  m_bodies[copy.body_id] = copy;

  m_broadphase.insert_or_update(BroadphaseProxy{
    copy.body_id,
    compute_world_aabb(copy.shape, copy.position, copy.rotation, copy.scale),
    copy.type == BodyType::Static,
    copy.layer
  });
}

void PhysicsWorld::remove_body(std::uint64_t body_id) {
  m_bodies.erase(body_id);
  m_broadphase.remove(body_id);

  std::erase_if(m_manifolds, [body_id](const ContactManifold& m) {
    return m.body_a == body_id || m.body_b == body_id;
  });
}

void PhysicsWorld::clear() noexcept {
  m_bodies.clear();
  m_broadphase.clear();
  m_candidate_pairs.clear();
  m_manifolds.clear();
  m_joints.clear();
  m_trigger_tracker.clear();
  m_trigger_events.clear();
  m_accumulator = 0.0f;
  m_interpolation_alpha = 0.0f;
}

void PhysicsWorld::set_trigger_callback(TriggerCallback callback) {
  m_trigger_tracker.set_callback(std::move(callback));
}

void PhysicsWorld::add_joint(const JointConstraint& joint) {
  for (JointConstraint& existing : m_joints) {
    if (existing.joint_id == joint.joint_id) {
      existing = joint;
      return;
    }
  }
  m_joints.push_back(joint);
}

void PhysicsWorld::remove_joint(std::uint64_t joint_id) {
  std::erase_if(m_joints, [joint_id](const JointConstraint& j) {
    return j.joint_id == joint_id;
  });
}

void PhysicsWorld::clear_joints() noexcept {
  m_joints.clear();
}

int PhysicsWorld::step(float delta_time) {
  const float clamped_dt = std::clamp(delta_time, 0.0f, 0.25f);
  m_accumulator += clamped_dt;

  int substeps = 0;
  while (m_accumulator >= k_fixed_dt && substeps < k_max_substeps) {
    fixed_step(k_fixed_dt);
    m_accumulator -= k_fixed_dt;
    ++substeps;
  }

  if (substeps == k_max_substeps && m_accumulator > k_fixed_dt) {
    m_accumulator = std::fmod(m_accumulator, k_fixed_dt);
  }

  m_interpolation_alpha = std::clamp(m_accumulator / k_fixed_dt, 0.0f, 1.0f);
  return substeps;
}

void PhysicsWorld::fixed_step(float dt) {
  if (dt <= 0.0f) {
    return;
  }

  // 1. Snapshot previous poses & integrate forces -> velocities (Semi-Implicit Euler).
  m_trigger_tracker.begin_step();
  for (auto& [id, body] : m_bodies) {
    body.prev_position = body.position;
    body.prev_rotation = body.rotation;

    if (body.type != BodyType::Dynamic || body.is_sleeping) {
      continue;
    }

    update_world_inertia(body);

    const Math::Vec3 gravity_accel = body.use_gravity ? m_gravity : Math::Vec3::zero();
    const Math::Vec3 linear_accel = gravity_accel + (body.force_accumulator * body.inv_mass);
    const Math::Vec3 angular_accel =
      multiply_mat3_vec3(body.inv_world_inertia, body.torque_accumulator);

    body.linear_velocity += linear_accel * dt;
    body.angular_velocity += angular_accel * dt;

    const float lin_damp = std::max(0.0f, 1.0f - (body.linear_damping * dt));
    const float ang_damp = std::max(0.0f, 1.0f - (body.angular_damping * dt));
    body.linear_velocity *= lin_damp;
    body.angular_velocity *= ang_damp;
  }

  // 2. Broadphase update and candidate pair generation.
  for (const auto& [id, body] : m_bodies) {
    m_broadphase.insert_or_update(BroadphaseProxy{
      id,
      compute_world_aabb(body.shape, body.position, body.rotation, body.scale),
      body.type == BodyType::Static,
      body.layer
    });
  }
  m_broadphase.compute_pairs(m_candidate_pairs);

  // 3. Refresh existing persistent manifolds and prune separated pairs.
  for (std::size_t i = m_manifolds.size(); i > 0U; --i) {
    ContactManifold& m = m_manifolds[i - 1U];
    const auto it_a = m_bodies.find(m.body_a);
    const auto it_b = m_bodies.find(m.body_b);
    if (it_a == m_bodies.end() || it_b == m_bodies.end()) {
      m_manifolds[i - 1U] = std::move(m_manifolds.back());
      m_manifolds.pop_back();
      continue;
    }

    const TransformState ta{it_a->second.position, it_a->second.rotation, it_a->second.scale};
    const TransformState tb{it_b->second.position, it_b->second.rotation, it_b->second.scale};
    m.refresh_contacts(ta, tb);
    if (m.count == 0U) {
      m_manifolds[i - 1U] = std::move(m_manifolds.back());
      m_manifolds.pop_back();
    }
  }

  // 4. Narrowphase GJK + EPA on candidate pairs.
  for (const BroadphasePair& pair : m_candidate_pairs) {
    const auto it_a = m_bodies.find(pair.a);
    const auto it_b = m_bodies.find(pair.b);
    if (it_a == m_bodies.end() || it_b == m_bodies.end()) {
      continue;
    }
    const PhysicsBodyState& body_a = it_a->second;
    const PhysicsBodyState& body_b = it_b->second;
    const TransformState ta{body_a.position, body_a.rotation, body_a.scale};
    const TransformState tb{body_b.position, body_b.rotation, body_b.scale};

    if (body_a.is_trigger || body_b.is_trigger) {
      ContactManifold trigger_test{};
      if (collide_convex(
            pair.a, body_a.shape, ta,
            pair.b, body_b.shape, tb,
            trigger_test)) {
        const std::uint64_t trigger_id = body_a.is_trigger ? pair.a : pair.b;
        const std::uint64_t other_id = body_a.is_trigger ? pair.b : pair.a;
        m_trigger_tracker.record_overlap(trigger_id, other_id);
      }
      continue;
    }

    ContactManifold* target_manifold = nullptr;
    for (ContactManifold& existing : m_manifolds) {
      if (existing.body_a == pair.a && existing.body_b == pair.b) {
        target_manifold = &existing;
        break;
      }
    }

    if (target_manifold != nullptr) {
      (void)collide_convex(
        pair.a, body_a.shape, ta,
        pair.b, body_b.shape, tb,
        *target_manifold);
    } else {
      ContactManifold fresh{};
      if (collide_convex(
            pair.a, body_a.shape, ta,
            pair.b, body_b.shape, tb,
            fresh)) {
        m_manifolds.push_back(fresh);
      }
    }
  }

  // 5. Solve contact & joint constraints via Sequential Impulse.
  m_solver.solve(m_bodies, m_manifolds, m_joints, dt);

  // 6. Continuous Collision Detection (TOI) & position/rotation integration.
  for (auto& [id, body] : m_bodies) {
    if (body.type == BodyType::Static || body.is_sleeping) {
      body.force_accumulator = Math::Vec3::zero();
      body.torque_accumulator = Math::Vec3::zero();
      continue;
    }

    bool ccd_resolved = false;
    if (should_use_ccd(body, dt)) {
      TOIResult earliest{};
      const PhysicsBodyState* earliest_target = nullptr;

      for (const auto& [other_id, other] : m_bodies) {
        if (other_id == id || other.is_trigger || (body.layer & other.layer) == 0U) {
          continue;
        }
        const TOIResult candidate = compute_toi_swept_sphere(body, other, dt);
        if (candidate.hit && (!earliest.hit || candidate.toi < earliest.toi)) {
          earliest = candidate;
          earliest_target = &other;
        }
      }

      if (earliest.hit && earliest_target != nullptr) {
        resolve_ccd_step(body, *earliest_target, earliest, dt);
        ccd_resolved = true;
      }
    }

    if (!ccd_resolved) {
      body.position += body.linear_velocity * dt;
    }

    const Math::Quat omega_quat{body.angular_velocity, 0.0f};
    const Math::Quat dq = (omega_quat * body.rotation) * (0.5f * dt);
    body.rotation = (body.rotation + dq).normalized();

    body.force_accumulator = Math::Vec3::zero();
    body.torque_accumulator = Math::Vec3::zero();
  }

  // 7. Dispatch TriggerVolume Enter/Stay/Exit events.
  m_trigger_tracker.finalize_and_dispatch(m_trigger_events);
}

bool PhysicsWorld::get_interpolated_transform(std::uint64_t body_id,
                                              Math::Vec3& out_pos,
                                              Math::Quat& out_rot) const noexcept {
  const auto it = m_bodies.find(body_id);
  if (it == m_bodies.end()) {
    return false;
  }

  const PhysicsBodyState& body = it->second;
  out_pos = Math::Vec3::lerp(body.prev_position, body.position, m_interpolation_alpha);
  out_rot = Math::Quat::slerp(body.prev_rotation, body.rotation, m_interpolation_alpha);
  return true;
}

PhysicsBodyState* PhysicsWorld::get_body(std::uint64_t body_id) noexcept {
  const auto it = m_bodies.find(body_id);
  return (it != m_bodies.end()) ? &it->second : nullptr;
}

const PhysicsBodyState* PhysicsWorld::get_body(std::uint64_t body_id) const noexcept {
  const auto it = m_bodies.find(body_id);
  return (it != m_bodies.end()) ? &it->second : nullptr;
}

} // namespace KanVerse::Physics
