/**
 * @file ViewportPicker.cpp
 * @brief Implementation of SelectionManager and ViewportPicker ray casting.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "ViewportPicker.hpp"

#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Math/Vec4.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace KanVerse::Kreator {

namespace {

[[nodiscard]] Math::AABB transform_aabb(const Math::AABB& local_aabb,
                                        const Math::Mat4x4& world_matrix) noexcept {
  const Math::Vec3& mn = local_aabb.min;
  const Math::Vec3& mx = local_aabb.max;
  const std::array<Math::Vec3, 8> corners{{
    Math::Vec3{mn.x, mn.y, mn.z},
    Math::Vec3{mx.x, mn.y, mn.z},
    Math::Vec3{mn.x, mx.y, mn.z},
    Math::Vec3{mx.x, mx.y, mn.z},
    Math::Vec3{mn.x, mn.y, mx.z},
    Math::Vec3{mx.x, mn.y, mx.z},
    Math::Vec3{mn.x, mx.y, mx.z},
    Math::Vec3{mx.x, mx.y, mx.z}
  }};

  constexpr float k_inf = std::numeric_limits<float>::max();
  Math::Vec3 world_min{k_inf, k_inf, k_inf};
  Math::Vec3 world_max{-k_inf, -k_inf, -k_inf};

  for (const Math::Vec3& corner : corners) {
    const Math::Vec3 p = world_matrix.transform_point(corner);
    world_min.x = std::min(world_min.x, p.x);
    world_min.y = std::min(world_min.y, p.y);
    world_min.z = std::min(world_min.z, p.z);
    world_max.x = std::max(world_max.x, p.x);
    world_max.y = std::max(world_max.y, p.y);
    world_max.z = std::max(world_max.z, p.z);
  }

  return Math::AABB{world_min, world_max};
}

} // namespace

void SelectionManager::select(ECS::Entity entity, bool multi_select) {
  if (!entity.is_valid()) {
    if (!multi_select) {
      clear_selection();
    }
    return;
  }

  if (!multi_select) {
    m_selected_entities.clear();
    m_selected_entities.push_back(entity);
    return;
  }

  const auto it = std::find_if(
    m_selected_entities.begin(),
    m_selected_entities.end(),
    [&entity](const ECS::Entity& existing) {
      return existing.get_id() == entity.get_id();
    });

  if (it != m_selected_entities.end()) {
    m_selected_entities.erase(it);
  } else {
    m_selected_entities.push_back(entity);
  }
}

bool SelectionManager::is_selected(ECS::EntityID id) const noexcept {
  return std::any_of(
    m_selected_entities.begin(),
    m_selected_entities.end(),
    [id](const ECS::Entity& entity) {
      return entity.is_valid() && entity.get_id() == id;
    });
}

bool SelectionManager::is_selected(ECS::Entity entity) const noexcept {
  return entity.is_valid() && is_selected(entity.get_id());
}

ECS::Entity SelectionManager::get_primary_selection() const noexcept {
  for (auto it = m_selected_entities.rbegin(); it != m_selected_entities.rend(); ++it) {
    if (it->is_valid()) {
      return *it;
    }
  }
  return ECS::Entity{};
}

void SelectionManager::clear_selection() noexcept {
  m_selected_entities.clear();
}

Ray ViewportPicker::screen_to_world_ray(
  const Math::Vec2& mouse_pos,
  const Math::Vec2& viewport_origin,
  const Math::Vec2& viewport_size,
  const Renderer::Camera::Camera& camera,
  const Math::Mat4x4& view_matrix) noexcept {
  return screen_to_world_ray(
    mouse_pos,
    viewport_origin,
    viewport_size,
    view_matrix,
    camera.get_projection());
}

Ray ViewportPicker::screen_to_world_ray(
  const Math::Vec2& mouse_pos,
  const Math::Vec2& viewport_origin,
  const Math::Vec2& viewport_size,
  const Math::Mat4x4& view_matrix,
  const Math::Mat4x4& projection_matrix) noexcept {
  const float safe_w = std::max(viewport_size.x, 1.0f);
  const float safe_h = std::max(viewport_size.y, 1.0f);

  const float u = (mouse_pos.x - viewport_origin.x) / safe_w;
  const float v = (mouse_pos.y - viewport_origin.y) / safe_h;
  const float ndc_x = (u * 2.0f) - 1.0f;
  const float ndc_y = 1.0f - (v * 2.0f);

  const Math::Mat4x4 inv_vp = (projection_matrix * view_matrix).inverse();

  // Metal clip space maps depth to [0, 1] (near = 0.0, far = 1.0).
  const Math::Vec4 near_clip{ndc_x, ndc_y, 0.0f, 1.0f};
  const Math::Vec4 far_clip{ndc_x, ndc_y, 1.0f, 1.0f};

  const Math::Vec4 near_world_h = inv_vp * near_clip;
  const Math::Vec4 far_world_h = inv_vp * far_clip;

  const float inv_near_w =
    (std::fabs(near_world_h.w) > Math::EPSILON) ? (1.0f / near_world_h.w) : 1.0f;
  const float inv_far_w =
    (std::fabs(far_world_h.w) > Math::EPSILON) ? (1.0f / far_world_h.w) : 1.0f;

  const Math::Vec3 near_world{
    near_world_h.x * inv_near_w,
    near_world_h.y * inv_near_w,
    near_world_h.z * inv_near_w
  };
  const Math::Vec3 far_world{
    far_world_h.x * inv_far_w,
    far_world_h.y * inv_far_w,
    far_world_h.z * inv_far_w
  };

  return Ray{near_world, (far_world - near_world).normalized()};
}

bool ViewportPicker::intersect_aabb(const Ray& ray,
                                    const Math::Vec3& min_bounds,
                                    const Math::Vec3& max_bounds,
                                    float& out_t) noexcept {
  float t_min = 0.0f;
  float t_max = std::numeric_limits<float>::max();

  const std::array<float, 3> origin_arr{ray.origin.x, ray.origin.y, ray.origin.z};
  const std::array<float, 3> dir_arr{ray.direction.x, ray.direction.y, ray.direction.z};
  const std::array<float, 3> min_arr{min_bounds.x, min_bounds.y, min_bounds.z};
  const std::array<float, 3> max_arr{max_bounds.x, max_bounds.y, max_bounds.z};

  for (std::size_t axis = 0; axis < 3U; ++axis) {
    const float origin_c = origin_arr[axis];
    const float dir_c = dir_arr[axis];
    const float min_c = min_arr[axis];
    const float max_c = max_arr[axis];

    if (std::fabs(dir_c) <= Math::EPSILON) {
      if (origin_c < min_c || origin_c > max_c) {
        return false;
      }
    } else {
      const float inv_d = 1.0f / dir_c;
      float t0 = (min_c - origin_c) * inv_d;
      float t1 = (max_c - origin_c) * inv_d;
      if (t0 > t1) {
        std::swap(t0, t1);
      }
      t_min = std::max(t_min, t0);
      t_max = std::min(t_max, t1);
      if (t_min > t_max) {
        return false;
      }
    }
  }

  out_t = t_min;
  return true;
}

bool ViewportPicker::intersect_triangle(const Ray& ray,
                                        const Math::Vec3& v0,
                                        const Math::Vec3& v1,
                                        const Math::Vec3& v2,
                                        float& out_t) noexcept {
  constexpr float k_tri_epsilon = 1e-6f;
  const Math::Vec3 edge1 = v1 - v0;
  const Math::Vec3 edge2 = v2 - v0;
  const Math::Vec3 pvec = Math::Vec3::cross(ray.direction, edge2);
  const float det = Math::Vec3::dot(edge1, pvec);

  if (std::fabs(det) < k_tri_epsilon) {
    return false;
  }

  const float inv_det = 1.0f / det;
  const Math::Vec3 tvec = ray.origin - v0;
  const float u = Math::Vec3::dot(tvec, pvec) * inv_det;
  if (u < 0.0f || u > 1.0f) {
    return false;
  }

  const Math::Vec3 qvec = Math::Vec3::cross(tvec, edge1);
  const float v = Math::Vec3::dot(ray.direction, qvec) * inv_det;
  if (v < 0.0f || (u + v) > 1.0f) {
    return false;
  }

  const float t = Math::Vec3::dot(edge2, qvec) * inv_det;
  if (t < 0.0f) {
    return false;
  }

  out_t = t;
  return true;
}

std::optional<RayHit> ViewportPicker::pick_entity(
  const Ray& ray,
  ECS::Registry& registry,
  const MeshLookupFn& mesh_lookup) {
  struct BroadphaseCandidate {
    ECS::EntityID entity_id{ECS::k_null_entity};
    float aabb_t{0.0f};
    Math::Mat4x4 world_transform{Math::Mat4x4::identity()};
    PickableMeshView mesh_view{};
  };

  std::vector<BroadphaseCandidate> candidates;

  registry.view<ECS::TransformComponent, ECS::MeshRendererComponent>().each(
    [&](ECS::EntityID id,
        const ECS::TransformComponent& transform,
        const ECS::MeshRendererComponent& mesh) {
      if (!mesh.is_visible ||
          mesh.vertex_buffer == nullptr ||
          mesh.index_buffer == nullptr ||
          mesh.index_count == 0) {
        return;
      }

      PickableMeshView view{};
      if (mesh_lookup) {
        if (auto resolved = mesh_lookup(mesh)) {
          view = *resolved;
        }
      }

      const Math::AABB world_aabb = transform_aabb(view.local_aabb, transform.world_transform);
      float aabb_t = 0.0f;
      if (intersect_aabb(ray, world_aabb.min, world_aabb.max, aabb_t)) {
        candidates.push_back(BroadphaseCandidate{
          id,
          aabb_t,
          transform.world_transform,
          view
        });
      }
    });

  if (candidates.empty()) {
    return std::nullopt;
  }

  std::sort(candidates.begin(), candidates.end(), [](const BroadphaseCandidate& a,
                                                     const BroadphaseCandidate& b) {
    return a.aabb_t < b.aabb_t;
  });

  float closest_t = std::numeric_limits<float>::max();
  ECS::EntityID closest_entity = ECS::k_null_entity;

  for (const BroadphaseCandidate& candidate : candidates) {
    if (candidate.aabb_t >= closest_t) {
      break;
    }

    const auto& vertices = candidate.mesh_view.vertices;
    const auto& indices = candidate.mesh_view.indices;

    if (!vertices.empty() && indices.size() >= 3) {
      const Math::Mat4x4 inv_world = candidate.world_transform.inverse();
      // Keep local_ray.direction unnormalized so local hit parameter t equals world distance.
      const Ray local_ray{
        inv_world.transform_point(ray.origin),
        inv_world.transform_direction(ray.direction)
      };

      bool hit_triangle = false;
      float best_tri_t = closest_t;
      const std::size_t tri_index_limit = (indices.size() / 3U) * 3U;

      for (std::size_t i = 0; i < tri_index_limit; i += 3U) {
        const std::uint32_t i0 = indices[i];
        const std::uint32_t i1 = indices[i + 1U];
        const std::uint32_t i2 = indices[i + 2U];
        if (i0 >= vertices.size() || i1 >= vertices.size() || i2 >= vertices.size()) {
          continue;
        }

        float tri_t = 0.0f;
        if (intersect_triangle(
              local_ray,
              vertices[i0].position,
              vertices[i1].position,
              vertices[i2].position,
              tri_t) &&
            tri_t < best_tri_t) {
          best_tri_t = tri_t;
          hit_triangle = true;
        }
      }

      if (hit_triangle && best_tri_t < closest_t) {
        closest_t = best_tri_t;
        closest_entity = candidate.entity_id;
      }
    } else if (candidate.aabb_t < closest_t) {
      closest_t = candidate.aabb_t;
      closest_entity = candidate.entity_id;
    }
  }

  if (closest_entity == ECS::k_null_entity) {
    return std::nullopt;
  }

  return RayHit{
    ECS::Entity{closest_entity, &registry},
    closest_t,
    ray.origin + (ray.direction * closest_t)
  };
}

} // namespace KanVerse::Kreator
