/**
 * @file TransformGizmo.cpp
 * @brief Implementation of interactive 3D Translate, Rotate, and Scale gizmos.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "TransformGizmo.hpp"
#include "UndoStack.hpp"
#include "ViewportPicker.hpp"

#include <KanVerse/ECS/Components.hpp>
#include <KanVerse/ECS/RelationshipComponent.hpp>
#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Math/Vec4.hpp>

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace KanVerse::Kreator {

namespace {

constexpr ImU32 k_color_x = IM_COL32(224, 82, 82, 255);
constexpr ImU32 k_color_y = IM_COL32(82, 196, 107, 255);
constexpr ImU32 k_color_z = IM_COL32(76, 141, 246, 255);
constexpr ImU32 k_color_hover = IM_COL32(255, 224, 90, 255);
constexpr ImU32 k_color_center = IM_COL32(235, 235, 240, 230);

[[nodiscard]] bool project_to_screen(const Math::Vec3& world_pos,
                                     const Math::Mat4x4& view_proj,
                                     const Math::Vec2& viewport_origin,
                                     const Math::Vec2& viewport_size,
                                     ImVec2& out_screen) noexcept {
  const Math::Vec4 clip = view_proj * Math::Vec4{world_pos, 1.0f};
  if (clip.w <= 1e-4f) {
    return false;
  }

  const float inv_w = 1.0f / clip.w;
  const float ndc_x = clip.x * inv_w;
  const float ndc_y = clip.y * inv_w;

  out_screen.x = viewport_origin.x + ((ndc_x * 0.5f) + 0.5f) * viewport_size.x;
  out_screen.y = viewport_origin.y + (0.5f - (ndc_y * 0.5f)) * viewport_size.y;
  return true;
}

[[nodiscard]] float distance_point_to_segment(const ImVec2& p,
                                              const ImVec2& a,
                                              const ImVec2& b) noexcept {
  const float vx = b.x - a.x;
  const float vy = b.y - a.y;
  const float wx = p.x - a.x;
  const float wy = p.y - a.y;
  const float len_sq = (vx * vx) + (vy * vy);
  if (len_sq <= 1e-5f) {
    return std::sqrt((wx * wx) + (wy * wy));
  }
  const float t = std::clamp(((wx * vx) + (wy * vy)) / len_sq, 0.0f, 1.0f);
  const float dx = p.x - (a.x + (vx * t));
  const float dy = p.y - (a.y + (vy * t));
  return std::sqrt((dx * dx) + (dy * dy));
}

[[nodiscard]] bool point_in_quad_bounds(const ImVec2& p,
                                        const std::array<ImVec2, 4>& q,
                                        float padding = 3.0f) noexcept {
  float min_x = q[0].x;
  float max_x = q[0].x;
  float min_y = q[0].y;
  float max_y = q[0].y;
  for (std::size_t i = 1; i < 4; ++i) {
    min_x = std::min(min_x, q[i].x);
    max_x = std::max(max_x, q[i].x);
    min_y = std::min(min_y, q[i].y);
    max_y = std::max(max_y, q[i].y);
  }
  return p.x >= (min_x - padding) && p.x <= (max_x + padding) &&
         p.y >= (min_y - padding) && p.y <= (max_y + padding);
}

[[nodiscard]] bool intersect_ray_plane(const Ray& ray,
                                       const Math::Vec3& plane_origin,
                                       const Math::Vec3& plane_normal,
                                       Math::Vec3& out_hit) noexcept {
  const float denom = Math::Vec3::dot(ray.direction, plane_normal);
  if (std::fabs(denom) <= 1e-5f) {
    return false;
  }
  const float t = Math::Vec3::dot(plane_origin - ray.origin, plane_normal) / denom;
  if (t < 0.0f) {
    return false;
  }
  out_hit = ray.origin + (ray.direction * t);
  return true;
}

[[nodiscard]] Math::Vec3 choose_axis_drag_normal(const Math::Vec3& axis_dir,
                                                 const Math::Vec3& to_camera) noexcept {
  const Math::Vec3 view_dir = to_camera.normalized();
  Math::Vec3 perp = view_dir - (axis_dir * Math::Vec3::dot(view_dir, axis_dir));
  if (perp.length_squared() <= 1e-5f) {
    const Math::Vec3 fallback =
      (std::fabs(axis_dir.y) < 0.9f) ? Math::Vec3::up() : Math::Vec3::right();
    perp = fallback - (axis_dir * Math::Vec3::dot(fallback, axis_dir));
  }
  return perp.normalized();
}

[[nodiscard]] float snap_value(float value, float step) noexcept {
  if (step <= 1e-5f) {
    return value;
  }
  return std::round(value / step) * step;
}

bool g_rotate_screen_tangent_mode{false};
Math::Vec2 g_rotate_screen_tangent{1.0f, 0.0f};
float g_last_rotate_angle_rad{0.0f};

} // namespace

void TransformGizmo::set_mode(GizmoMode mode) noexcept {
  if (m_mode != mode) {
    m_mode = mode;
    m_is_using = false;
    m_active_handle = HandleId::None;
    m_snapshots.clear();
  }
}

void TransformGizmo::render_and_manipulate(ECS::Registry& registry,
                                           const std::vector<ECS::Entity>& selection,
                                           const Renderer::Camera::Camera& camera,
                                           const Math::Mat4x4& view_matrix,
                                           const Math::Vec2& viewport_origin,
                                           const Math::Vec2& viewport_size,
                                           ECS::SceneGraph* scene_graph,
                                           CommandHistory* command_history) {
  m_is_hovered = false;
  m_hovered_handle = HandleId::None;

  if (m_mode == GizmoMode::None || selection.empty()) {
    m_is_using = false;
    m_active_handle = HandleId::None;
    m_snapshots.clear();
    return;
  }

  ECS::Entity primary{};
  for (auto it = selection.rbegin(); it != selection.rend(); ++it) {
    if (it->is_valid() && it->has<ECS::TransformComponent>()) {
      primary = *it;
      break;
    }
  }

  if (!primary.is_valid()) {
    m_is_using = false;
    m_active_handle = HandleId::None;
    m_snapshots.clear();
    return;
  }

  const auto& primary_tr = primary.get<ECS::TransformComponent>();
  const Math::Mat4x4& world_mat = primary_tr.world_transform;
  const Math::Vec3 origin_world{
    world_mat.columns[3].x,
    world_mat.columns[3].y,
    world_mat.columns[3].z
  };

  std::array<Math::Vec3, 3> basis_axes{
    Math::Vec3::right(),
    Math::Vec3::up(),
    Math::Vec3::back()
  };

  if (m_space == GizmoSpace::Local) {
    const Math::Vec3 lx{world_mat.m[0][0], world_mat.m[0][1], world_mat.m[0][2]};
    const Math::Vec3 ly{world_mat.m[1][0], world_mat.m[1][1], world_mat.m[1][2]};
    const Math::Vec3 lz{world_mat.m[2][0], world_mat.m[2][1], world_mat.m[2][2]};
    if (lx.length_squared() > Math::EPSILON) {
      basis_axes[0] = lx.normalized();
    }
    if (ly.length_squared() > Math::EPSILON) {
      basis_axes[1] = ly.normalized();
    }
    if (lz.length_squared() > Math::EPSILON) {
      basis_axes[2] = lz.normalized();
    }
  }

  const Math::Mat4x4 view_proj = camera.get_projection() * view_matrix;
  const Math::Mat4x4 inv_view = view_matrix.inverse();
  const Math::Vec3 cam_pos{
    inv_view.columns[3].x,
    inv_view.columns[3].y,
    inv_view.columns[3].z
  };

  ImVec2 origin_screen{};
  if (!project_to_screen(origin_world, view_proj, viewport_origin, viewport_size, origin_screen)) {
    m_is_using = false;
    m_active_handle = HandleId::None;
    return;
  }

  const float cam_dist = std::max(0.5f, (origin_world - cam_pos).length());
  const float gizmo_scale = cam_dist * 0.15f;

  const ImGuiIO& io = ImGui::GetIO();
  const ImVec2 mouse_pos = io.MousePos;
  const Math::Vec2 mouse_vec{mouse_pos.x, mouse_pos.y};
  const bool snap_active = m_snap_enabled || io.KeyCtrl;

  ImDrawList* draw_list = ImGui::GetWindowDrawList();
  const ImVec2 clip_min{viewport_origin.x, viewport_origin.y};
  const ImVec2 clip_max{
    viewport_origin.x + viewport_size.x,
    viewport_origin.y + viewport_size.y
  };
  draw_list->PushClipRect(clip_min, clip_max, true);

  const std::array<ImU32, 3> axis_colors{k_color_x, k_color_y, k_color_z};
  const std::array<HandleId, 3> axis_ids{
    HandleId::AxisX,
    HandleId::AxisY,
    HandleId::AxisZ
  };

  float best_dist = (m_mode == GizmoMode::Rotate) ? 14.0f : 10.0f;

  if (m_mode == GizmoMode::Translate || m_mode == GizmoMode::Scale) {
    std::array<ImVec2, 3> tip_screens{};
    std::array<bool, 3> tip_valid{false, false, false};

    for (std::size_t i = 0; i < 3; ++i) {
      const Math::Vec3 tip_world = origin_world + (basis_axes[i] * gizmo_scale);
      tip_valid[i] = project_to_screen(
        tip_world,
        view_proj,
        viewport_origin,
        viewport_size,
        tip_screens[i]);

      if (tip_valid[i]) {
        const float d = distance_point_to_segment(mouse_pos, origin_screen, tip_screens[i]);
        if (d < best_dist) {
          best_dist = d;
          m_hovered_handle = axis_ids[i];
          m_is_hovered = true;
        }
      }
    }

    if (m_mode == GizmoMode::Translate) {
      struct PlaneDesc {
        std::size_t a;
        std::size_t b;
        HandleId id;
        ImU32 fill_color;
        ImU32 border_color;
      };
      const std::array<PlaneDesc, 3> planes{{
        {0U, 1U, HandleId::PlaneXY, IM_COL32(76, 141, 246, 75),  k_color_z},
        {1U, 2U, HandleId::PlaneYZ, IM_COL32(224, 82, 82, 75),   k_color_x},
        {0U, 2U, HandleId::PlaneXZ, IM_COL32(82, 196, 107, 75),  k_color_y}
      }};

      const float p_min = gizmo_scale * 0.22f;
      const float p_max = gizmo_scale * 0.44f;

      for (const PlaneDesc& plane : planes) {
        const Math::Vec3& u = basis_axes[plane.a];
        const Math::Vec3& v = basis_axes[plane.b];
        const std::array<Math::Vec3, 4> corners_world{{
          origin_world + (u * p_min) + (v * p_min),
          origin_world + (u * p_max) + (v * p_min),
          origin_world + (u * p_max) + (v * p_max),
          origin_world + (u * p_min) + (v * p_max)
        }};

        std::array<ImVec2, 4> q{};
        bool all_ok = true;
        for (std::size_t k = 0; k < 4; ++k) {
          if (!project_to_screen(corners_world[k], view_proj, viewport_origin, viewport_size, q[k])) {
            all_ok = false;
            break;
          }
        }
        if (!all_ok) {
          continue;
        }

        if (point_in_quad_bounds(mouse_pos, q)) {
          m_hovered_handle = plane.id;
          m_is_hovered = true;
        }

        const bool highlighted =
          (m_is_using && m_active_handle == plane.id) ||
          (!m_is_using && m_hovered_handle == plane.id);
        draw_list->AddQuadFilled(
          q[0], q[1], q[2], q[3],
          highlighted ? IM_COL32(255, 224, 90, 145) : plane.fill_color);
        draw_list->AddQuad(
          q[0], q[1], q[2], q[3],
          highlighted ? k_color_hover : plane.border_color,
          1.5f);
      }
    } else {
      const float dx = mouse_pos.x - origin_screen.x;
      const float dy = mouse_pos.y - origin_screen.y;
      if (((dx * dx) + (dy * dy)) <= 100.0f) {
        m_hovered_handle = HandleId::UniformXYZ;
        m_is_hovered = true;
      }
    }

    for (std::size_t i = 0; i < 3; ++i) {
      if (!tip_valid[i]) {
        continue;
      }
      const bool highlighted =
        (m_is_using && m_active_handle == axis_ids[i]) ||
        (!m_is_using && m_hovered_handle == axis_ids[i]);
      const ImU32 col = highlighted ? k_color_hover : axis_colors[i];
      const float thickness = highlighted ? 3.5f : 2.5f;

      draw_list->AddLine(origin_screen, tip_screens[i], col, thickness);

      if (m_mode == GizmoMode::Translate) {
        const float dx = tip_screens[i].x - origin_screen.x;
        const float dy = tip_screens[i].y - origin_screen.y;
        const float len = std::sqrt((dx * dx) + (dy * dy));
        if (len > 1.0f) {
          const float ux = dx / len;
          const float uy = dy / len;
          const float px = -uy;
          const float py = ux;
          const ImVec2 head_tip{tip_screens[i].x + ux * 9.0f, tip_screens[i].y + uy * 9.0f};
          const ImVec2 left{tip_screens[i].x + px * 4.5f, tip_screens[i].y + py * 4.5f};
          const ImVec2 right{tip_screens[i].x - px * 4.5f, tip_screens[i].y - py * 4.5f};
          draw_list->AddTriangleFilled(head_tip, left, right, col);
        }
      } else {
        draw_list->AddRectFilled(
          ImVec2(tip_screens[i].x - 4.5f, tip_screens[i].y - 4.5f),
          ImVec2(tip_screens[i].x + 4.5f, tip_screens[i].y + 4.5f),
          col,
          1.0f);
      }
    }

    if (m_mode == GizmoMode::Scale) {
      const bool center_hl =
        (m_is_using && m_active_handle == HandleId::UniformXYZ) ||
        (!m_is_using && m_hovered_handle == HandleId::UniformXYZ);
      draw_list->AddRectFilled(
        ImVec2(origin_screen.x - 5.5f, origin_screen.y - 5.5f),
        ImVec2(origin_screen.x + 5.5f, origin_screen.y + 5.5f),
        center_hl ? k_color_hover : k_color_center,
        1.5f);
    }
  } else if (m_mode == GizmoMode::Rotate) {
    constexpr std::size_t k_segments = 48U;
    const float radius = gizmo_scale * 0.9f;

    for (std::size_t axis_idx = 0; axis_idx < 3U; ++axis_idx) {
      const Math::Vec3& u = basis_axes[(axis_idx + 1U) % 3U];
      const Math::Vec3& v = basis_axes[(axis_idx + 2U) % 3U];

      std::array<ImVec2, k_segments + 1U> pts{};
      std::array<bool, k_segments + 1U> valid{};

      for (std::size_t s = 0; s <= k_segments; ++s) {
        const float theta =
          (static_cast<float>(s) / static_cast<float>(k_segments)) * Math::TWO_PI;
        const Math::Vec3 world_pt =
          origin_world + ((u * std::cos(theta)) + (v * std::sin(theta))) * radius;
        valid[s] = project_to_screen(
          world_pt,
          view_proj,
          viewport_origin,
          viewport_size,
          pts[s]);
      }

      for (std::size_t s = 0; s < k_segments; ++s) {
        if (valid[s] && valid[s + 1U]) {
          const float d = distance_point_to_segment(mouse_pos, pts[s], pts[s + 1U]);
          if (d < best_dist) {
            best_dist = d;
            m_hovered_handle = axis_ids[axis_idx];
            m_is_hovered = true;
          }
        }
      }

      const bool highlighted =
        (m_is_using && m_active_handle == axis_ids[axis_idx]) ||
        (!m_is_using && m_hovered_handle == axis_ids[axis_idx]);
      const ImU32 col = highlighted ? k_color_hover : axis_colors[axis_idx];
      const float thickness = highlighted ? 3.5f : 2.2f;

      for (std::size_t s = 0; s < k_segments; ++s) {
        if (valid[s] && valid[s + 1U]) {
          draw_list->AddLine(pts[s], pts[s + 1U], col, thickness);
        }
      }
    }
  }

  draw_list->PopClipRect();

  // Begin drag when left mouse is pressed over a hovered gizmo handle.
  if (!m_is_using &&
      m_is_hovered &&
      !io.KeyAlt &&
      !ImGui::IsMouseDown(ImGuiMouseButton_Right) &&
      ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
    const Ray ray = ViewportPicker::screen_to_world_ray(
      mouse_vec,
      viewport_origin,
      viewport_size,
      camera,
      view_matrix);

    Math::Vec3 plane_normal = Math::Vec3::up();
    if (m_mode == GizmoMode::Rotate) {
      const std::size_t idx =
        (m_hovered_handle == HandleId::AxisX) ? 0U :
        (m_hovered_handle == HandleId::AxisY) ? 1U : 2U;
      plane_normal = basis_axes[idx];
    } else if (m_hovered_handle == HandleId::PlaneXY) {
      plane_normal = basis_axes[2];
    } else if (m_hovered_handle == HandleId::PlaneYZ) {
      plane_normal = basis_axes[0];
    } else if (m_hovered_handle == HandleId::PlaneXZ) {
      plane_normal = basis_axes[1];
    } else if (m_hovered_handle == HandleId::UniformXYZ) {
      plane_normal = (cam_pos - origin_world).normalized();
    } else {
      const std::size_t idx =
        (m_hovered_handle == HandleId::AxisX) ? 0U :
        (m_hovered_handle == HandleId::AxisY) ? 1U : 2U;
      plane_normal = choose_axis_drag_normal(basis_axes[idx], cam_pos - origin_world);
    }

    Math::Vec3 start_hit = origin_world;
    bool can_start_drag =
      intersect_ray_plane(ray, origin_world, plane_normal, start_hit) ||
      (m_hovered_handle == HandleId::UniformXYZ);

    if (m_mode == GizmoMode::Rotate) {
      const float view_alignment = std::fabs(Math::Vec3::dot(ray.direction, plane_normal));
      const float hit_offset_sq = (start_hit - origin_world).length_squared();
      g_last_rotate_angle_rad = 0.0f;

      if (view_alignment < 0.2f || !can_start_drag || hit_offset_sq <= 1e-4f) {
        g_rotate_screen_tangent_mode = true;

        // Compute the 3D motion direction of the camera-facing point on the ring
        // under a positive (+1 rad) rotation around plane_normal, then project to screen.
        const Math::Vec3 to_cam = (cam_pos - origin_world).normalized();
        Math::Vec3 front_dir = to_cam - (plane_normal * Math::Vec3::dot(to_cam, plane_normal));
        if (front_dir.length_squared() <= 1e-4f) {
          front_dir = (std::fabs(plane_normal.y) < 0.9f)
            ? Math::Vec3::up()
            : Math::Vec3::right();
          front_dir = front_dir - (plane_normal * Math::Vec3::dot(front_dir, plane_normal));
        }

        const Math::Vec3 tangent_3d =
          Math::Vec3::cross(plane_normal, front_dir.normalized()).normalized();
        ImVec2 tangent_tip_screen{};
        if (project_to_screen(
              origin_world + (tangent_3d * gizmo_scale),
              view_proj,
              viewport_origin,
              viewport_size,
              tangent_tip_screen)) {
          const float tx = tangent_tip_screen.x - origin_screen.x;
          const float ty = tangent_tip_screen.y - origin_screen.y;
          const float tlen = std::sqrt((tx * tx) + (ty * ty));
          if (tlen > 1e-3f) {
            g_rotate_screen_tangent = Math::Vec2{tx / tlen, ty / tlen};
          } else {
            g_rotate_screen_tangent = Math::Vec2{1.0f, 0.0f};
          }
        } else {
          g_rotate_screen_tangent = Math::Vec2{1.0f, 0.0f};
        }
      } else {
        g_rotate_screen_tangent_mode = false;
      }
      can_start_drag = true;
    }

    if (can_start_drag) {
      m_is_using = true;
      m_active_handle = m_hovered_handle;
      m_drag_origin_world = origin_world;
      m_drag_plane_normal = plane_normal;
      m_drag_start_hit = start_hit;
      m_drag_axes[0] = basis_axes[0];
      m_drag_axes[1] = basis_axes[1];
      m_drag_axes[2] = basis_axes[2];
      m_drag_start_mouse = mouse_vec;

      m_snapshots.clear();
      m_snapshots.reserve(selection.size());
      for (const ECS::Entity& entity : selection) {
        if (!entity.is_valid() || !entity.has<ECS::TransformComponent>()) {
          continue;
        }
        const auto& tr = entity.get<ECS::TransformComponent>();
        Math::Mat4x4 inv_parent = Math::Mat4x4::identity();
        if (entity.has<ECS::RelationshipComponent>()) {
          const ECS::EntityID parent_id = entity.get<ECS::RelationshipComponent>().parent;
          if (parent_id != ECS::k_null_entity &&
              registry.is_valid(parent_id) &&
              registry.has<ECS::TransformComponent>(parent_id)) {
            inv_parent = registry.get<ECS::TransformComponent>(parent_id).world_transform.inverse();
          }
        }
        m_snapshots.push_back(EntitySnapshot{
          entity,
          tr.translation,
          tr.rotation,
          tr.scale,
          inv_parent
        });
      }
    }
  }

  // Update active drag manipulation.
  if (m_is_using) {
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
      if (command_history != nullptr && scene_graph != nullptr && !m_snapshots.empty()) {
        std::vector<TransformCommand::Entry> entries;
        entries.reserve(m_snapshots.size());
        for (const EntitySnapshot& snap : m_snapshots) {
          if (!snap.entity.is_valid() || !snap.entity.has<ECS::TransformComponent>()) {
            continue;
          }
          const auto& tr = snap.entity.get<ECS::TransformComponent>();
          if (tr.translation != snap.initial_translation ||
              tr.rotation != snap.initial_rotation ||
              tr.scale != snap.initial_scale) {
            entries.push_back(TransformCommand::Entry{
              snap.entity.get_id(),
              TransformSnapshot{
                snap.initial_translation,
                snap.initial_rotation,
                snap.initial_scale
              },
              TransformSnapshot{tr.translation, tr.rotation, tr.scale}
            });
          }
        }
        if (!entries.empty()) {
          const char* label =
            (m_mode == GizmoMode::Translate) ? "Translate" :
            (m_mode == GizmoMode::Rotate) ? "Rotate" : "Scale";
          command_history->push_executed(
            std::make_unique<TransformCommand>(
              registry,
              *scene_graph,
              std::move(entries),
              label));
        }
      }
      m_is_using = false;
      m_active_handle = HandleId::None;
      m_snapshots.clear();
      return;
    }

    const Ray ray = ViewportPicker::screen_to_world_ray(
      mouse_vec,
      viewport_origin,
      viewport_size,
      camera,
      view_matrix);

    if (m_mode == GizmoMode::Translate) {
      Math::Vec3 curr_hit{};
      if (!intersect_ray_plane(ray, m_drag_origin_world, m_drag_plane_normal, curr_hit)) {
        return;
      }

      const Math::Vec3 raw_delta = curr_hit - m_drag_start_hit;
      Math::Vec3 world_delta = Math::Vec3::zero();

      if (m_active_handle == HandleId::AxisX ||
          m_active_handle == HandleId::AxisY ||
          m_active_handle == HandleId::AxisZ) {
        const std::size_t idx =
          (m_active_handle == HandleId::AxisX) ? 0U :
          (m_active_handle == HandleId::AxisY) ? 1U : 2U;
        float amount = Math::Vec3::dot(raw_delta, m_drag_axes[idx]);
        if (snap_active) {
          amount = snap_value(amount, m_snap_settings.translate_step);
        }
        world_delta = m_drag_axes[idx] * amount;
      } else {
        const std::size_t a =
          (m_active_handle == HandleId::PlaneYZ) ? 1U : 0U;
        const std::size_t b =
          (m_active_handle == HandleId::PlaneXY) ? 1U : 2U;
        float amount_a = Math::Vec3::dot(raw_delta, m_drag_axes[a]);
        float amount_b = Math::Vec3::dot(raw_delta, m_drag_axes[b]);
        if (snap_active) {
          amount_a = snap_value(amount_a, m_snap_settings.translate_step);
          amount_b = snap_value(amount_b, m_snap_settings.translate_step);
        }
        world_delta = (m_drag_axes[a] * amount_a) + (m_drag_axes[b] * amount_b);
      }

      for (EntitySnapshot& snap : m_snapshots) {
        if (!snap.entity.is_valid() || !snap.entity.has<ECS::TransformComponent>()) {
          continue;
        }
        const Math::Vec3 local_delta = snap.inv_parent_world.transform_direction(world_delta);
        snap.entity.get<ECS::TransformComponent>().set_translation(
          snap.initial_translation + local_delta);
      }
    } else if (m_mode == GizmoMode::Rotate) {
      float angle_rad = g_last_rotate_angle_rad;

      if (!g_rotate_screen_tangent_mode) {
        Math::Vec3 curr_hit{};
        if (intersect_ray_plane(ray, m_drag_origin_world, m_drag_plane_normal, curr_hit)) {
          const Math::Vec3 start_delta = m_drag_start_hit - m_drag_origin_world;
          const Math::Vec3 curr_delta = curr_hit - m_drag_origin_world;
          if (start_delta.length_squared() > Math::EPSILON &&
              curr_delta.length_squared() > Math::EPSILON) {
            const Math::Vec3 start_vec = start_delta.normalized();
            const Math::Vec3 curr_vec = curr_delta.normalized();
            const float sin_a = Math::Vec3::dot(
              Math::Vec3::cross(start_vec, curr_vec),
              m_drag_plane_normal);
            const float cos_a = Math::Vec3::dot(start_vec, curr_vec);
            angle_rad = std::atan2(sin_a, cos_a);
            g_last_rotate_angle_rad = angle_rad;
          }
        }
      } else {
        const float dx = mouse_vec.x - m_drag_start_mouse.x;
        const float dy = mouse_vec.y - m_drag_start_mouse.y;
        angle_rad =
          ((dx * g_rotate_screen_tangent.x) + (dy * g_rotate_screen_tangent.y)) * 0.01f;
        g_last_rotate_angle_rad = angle_rad;
      }

      if (snap_active) {
        angle_rad = snap_value(angle_rad, Math::radians(m_snap_settings.rotate_step_deg));
      }

      const Math::Quat world_delta_rot =
        Math::Quat::from_axis_angle(m_drag_plane_normal, angle_rad);

      for (EntitySnapshot& snap : m_snapshots) {
        if (!snap.entity.is_valid() || !snap.entity.has<ECS::TransformComponent>()) {
          continue;
        }
        const Math::Vec3 local_axis =
          snap.inv_parent_world.transform_direction(m_drag_plane_normal).normalized();
        const Math::Quat local_delta_rot =
          (local_axis.length_squared() > Math::EPSILON)
          ? Math::Quat::from_axis_angle(local_axis, angle_rad)
          : world_delta_rot;
        const Math::Quat new_rot = (local_delta_rot * snap.initial_rotation).normalized();
        snap.entity.get<ECS::TransformComponent>().set_rotation(new_rot);
      }
    } else if (m_mode == GizmoMode::Scale) {
      Math::Vec3 scale_delta = Math::Vec3::zero();
      if (m_active_handle == HandleId::UniformXYZ) {
        float uniform_delta =
          ((mouse_vec.x - m_drag_start_mouse.x) - (mouse_vec.y - m_drag_start_mouse.y)) * 0.01f;
        if (snap_active) {
          uniform_delta = snap_value(uniform_delta, m_snap_settings.scale_step);
        }
        scale_delta = Math::Vec3{uniform_delta, uniform_delta, uniform_delta};
      } else {
        Math::Vec3 curr_hit{};
        if (!intersect_ray_plane(ray, m_drag_origin_world, m_drag_plane_normal, curr_hit)) {
          return;
        }
        const std::size_t idx =
          (m_active_handle == HandleId::AxisX) ? 0U :
          (m_active_handle == HandleId::AxisY) ? 1U : 2U;
        float amount = Math::Vec3::dot(curr_hit - m_drag_start_hit, m_drag_axes[idx]);
        if (snap_active) {
          amount = snap_value(amount, m_snap_settings.scale_step);
        }
        if (idx == 0U) {
          scale_delta.x = amount;
        } else if (idx == 1U) {
          scale_delta.y = amount;
        } else {
          scale_delta.z = amount;
        }
      }

      for (EntitySnapshot& snap : m_snapshots) {
        if (!snap.entity.is_valid() || !snap.entity.has<ECS::TransformComponent>()) {
          continue;
        }
        constexpr float k_min_scale = 0.001f;
        const Math::Vec3 new_scale{
          std::max(k_min_scale, snap.initial_scale.x + scale_delta.x),
          std::max(k_min_scale, snap.initial_scale.y + scale_delta.y),
          std::max(k_min_scale, snap.initial_scale.z + scale_delta.z)
        };
        snap.entity.get<ECS::TransformComponent>().set_scale(new_scale);
      }
    }
  }
}

} // namespace KanVerse::Kreator
