/**
 * @file ViewportPanel.cpp
 * @brief Implementation of KanVerse::Kreator::ViewportPanel.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "ViewportPanel.hpp"
#include "SceneHierarchyPanel.hpp"
#include "../Editor/TransformGizmo.hpp"

#include <KanVerse/Math/Vec3.hpp>

#include <imgui.h>

#include <algorithm>
#include <array>

namespace KanVerse::Kreator {

namespace {

[[nodiscard]] float get_locked_aspect_ratio(AspectMode mode) noexcept {
  switch (mode) {
    case AspectMode::Aspect16x9:  return 16.0f / 9.0f;
    case AspectMode::Aspect16x10: return 16.0f / 10.0f;
    case AspectMode::Aspect21x9:  return 21.0f / 9.0f;
    case AspectMode::Aspect4x3:   return 4.0f / 3.0f;
    case AspectMode::Free:        return 0.0f;
  }
  return 0.0f;
}

[[nodiscard]] ImVec2 compute_draw_size(const ImVec2& avail, AspectMode mode) noexcept {
  const float w = std::max(avail.x, 1.0f);
  const float h = std::max(avail.y, 1.0f);
  const float target_aspect = get_locked_aspect_ratio(mode);
  if (target_aspect <= 0.0f) {
    return ImVec2(w, h);
  }

  const float avail_aspect = w / h;
  if (avail_aspect > target_aspect) {
    return ImVec2(h * target_aspect, h);
  }
  return ImVec2(w, w / target_aspect);
}

} // namespace

void ViewportPanel::render(void* color_texture_id,
                           const Math::Mat4x4& camera_view_matrix,
                           std::uint32_t& in_out_shading_mode,
                           TransformGizmo* gizmo,
                           ECS::Registry* registry,
                           const std::vector<ECS::Entity>* selection,
                           const Renderer::Camera::Camera* camera,
                           ECS::SceneGraph* scene_graph,
                           CommandHistory* command_history,
                           SelectionManager* selection_manager,
                           const HierarchyCreationMeshes* creation_meshes) {
  m_pick_requested = false;
  m_overlay_hovered = false;

  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
  ImGui::Begin("Viewport");
  ImGui::PopStyleVar();

  m_hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows);
  m_focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);

  const ImVec2 avail = ImGui::GetContentRegionAvail();
  const ImVec2 draw_size = compute_draw_size(avail, m_aspect_mode);
  m_content_size = Math::Vec2{draw_size.x, draw_size.y};

  const ImVec2 cursor_start = ImGui::GetCursorPos();
  const float pad_x = std::max(0.0f, (avail.x - draw_size.x) * 0.5f);
  const float pad_y = std::max(0.0f, (avail.y - draw_size.y) * 0.5f);

  ImGui::SetCursorPos(ImVec2(cursor_start.x + pad_x, cursor_start.y + pad_y));
  if (color_texture_id != nullptr) {
    ImGui::Image(reinterpret_cast<ImTextureID>(color_texture_id), draw_size);
  } else {
    ImGui::Dummy(draw_size);
  }

  const ImVec2 item_min = ImGui::GetItemRectMin();
  m_image_origin = Math::Vec2{item_min.x, item_min.y};
  m_image_hovered = ImGui::IsItemHovered();

  const ImVec2 win_pos = ImGui::GetWindowPos();
  const ImVec2 content_min = ImGui::GetWindowContentRegionMin();
  const ImVec2 content_max = ImGui::GetWindowContentRegionMax();

  const ImGuiIO& io = ImGui::GetIO();
  if (gizmo != nullptr) {
    if ((m_hovered || m_focused) &&
        !io.WantTextInput &&
        !ImGui::IsMouseDown(ImGuiMouseButton_Right) &&
        !io.KeyAlt &&
        !io.KeyCtrl &&
        !io.KeySuper) {
      if (ImGui::IsKeyPressed(ImGuiKey_Q)) {
        gizmo->set_mode(GizmoMode::None);
      } else if (ImGui::IsKeyPressed(ImGuiKey_W)) {
        gizmo->set_mode(GizmoMode::Translate);
      } else if (ImGui::IsKeyPressed(ImGuiKey_E)) {
        gizmo->set_mode(GizmoMode::Rotate);
      } else if (ImGui::IsKeyPressed(ImGuiKey_R)) {
        gizmo->set_mode(GizmoMode::Scale);
      }
    }

    if (registry != nullptr && selection != nullptr && camera != nullptr) {
      gizmo->render_and_manipulate(
        *registry,
        *selection,
        *camera,
        camera_view_matrix,
        m_image_origin,
        m_content_size,
        scene_graph,
        command_history);
    }
  }

  draw_overlay_toolbar(
    Math::Vec2{win_pos.x + content_min.x + 10.0f, win_pos.y + content_min.y + 10.0f},
    in_out_shading_mode,
    gizmo);

  draw_orientation_cube(
    Math::Vec2{win_pos.x + content_max.x - 14.0f, win_pos.y + content_min.y + 14.0f},
    camera_view_matrix);

  const ImVec2 drag_delta = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left, 0.0f);
  const float drag_sq = (drag_delta.x * drag_delta.x) + (drag_delta.y * drag_delta.y);
  const bool inside_image =
    io.MousePos.x >= m_image_origin.x &&
    io.MousePos.x <= (m_image_origin.x + m_content_size.x) &&
    io.MousePos.y >= m_image_origin.y &&
    io.MousePos.y <= (m_image_origin.y + m_content_size.y);
  const bool gizmo_blocking =
    (gizmo != nullptr) && (gizmo->is_using() || gizmo->is_hovered());

  if (m_image_hovered &&
      !m_overlay_hovered &&
      !gizmo_blocking &&
      inside_image &&
      !io.KeyAlt &&
      !ImGui::IsMouseDown(ImGuiMouseButton_Right) &&
      ImGui::IsMouseReleased(ImGuiMouseButton_Left) &&
      drag_sq < 16.0f) {
    m_pick_requested = true;
    m_pending_pick_mouse_pos = Math::Vec2{io.MousePos.x, io.MousePos.y};
    m_pick_multi_select = io.KeyShift || io.KeySuper;
  }

  // Open creation context menu only on a quick right-click (not right-drag fly/orbit).
  if (m_image_hovered && !m_overlay_hovered && inside_image &&
      ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
    m_right_pressed_in_viewport = true;
    m_right_press_pos = Math::Vec2{io.MousePos.x, io.MousePos.y};
  }
  if (m_right_pressed_in_viewport && ImGui::IsMouseReleased(ImGuiMouseButton_Right)) {
    m_right_pressed_in_viewport = false;
    const float rdx = io.MousePos.x - m_right_press_pos.x;
    const float rdy = io.MousePos.y - m_right_press_pos.y;
    if (m_image_hovered && !m_overlay_hovered && inside_image &&
        ((rdx * rdx) + (rdy * rdy)) < 16.0f) {
      ImGui::OpenPopup("##ViewportCreateContext");
    }
  }
  SceneHierarchyPanel::push_context_menu_style();
  if (registry != nullptr && scene_graph != nullptr && creation_meshes != nullptr &&
      ImGui::BeginPopup("##ViewportCreateContext")) {
    SceneHierarchyPanel::draw_entity_creation_menu_items(
      *registry, *scene_graph, selection_manager, *creation_meshes, command_history);
    ImGui::EndPopup();
  }
  SceneHierarchyPanel::pop_context_menu_style();

  ImGui::End();
}

bool ViewportPanel::consume_pick_request(Math::Vec2& out_mouse_pos,
                                         bool& out_multi_select) noexcept {
  if (!m_pick_requested) {
    return false;
  }
  m_pick_requested = false;
  out_mouse_pos = m_pending_pick_mouse_pos;
  out_multi_select = m_pick_multi_select;
  return true;
}

void ViewportPanel::draw_overlay_toolbar(const Math::Vec2& origin,
                                         std::uint32_t& in_out_shading_mode,
                                         TransformGizmo* gizmo) {
  ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y));
  ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 4.0f));
  ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.10f, 0.10f, 0.12f, 0.85f));

  const float bar_width = (gizmo != nullptr) ? 536.0f : 328.0f;
  if (ImGui::BeginChild("##ViewportOverlayBar",
                        ImVec2(bar_width, 30.0f),
                        true,
                        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
    m_overlay_hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
    if (gizmo != nullptr) {
      auto gizmo_btn = [&](const char* label, GizmoMode mode) {
        const bool selected = (gizmo->get_mode() == mode);
        if (selected) {
          ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.227f, 0.510f, 0.965f, 1.0f));
        }
        if (ImGui::SmallButton(label)) {
          gizmo->set_mode(mode);
        }
        if (selected) {
          ImGui::PopStyleColor();
        }
        ImGui::SameLine();
      };

      gizmo_btn("Q", GizmoMode::None);
      gizmo_btn("W", GizmoMode::Translate);
      gizmo_btn("E", GizmoMode::Rotate);
      gizmo_btn("R", GizmoMode::Scale);

      const bool is_local = (gizmo->get_space() == GizmoSpace::Local);
      if (ImGui::SmallButton(is_local ? "Local" : "World")) {
        gizmo->set_space(is_local ? GizmoSpace::World : GizmoSpace::Local);
      }
      ImGui::SameLine();

      const bool snap_on = gizmo->is_snap_enabled();
      if (snap_on) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.22f, 0.58f, 0.42f, 1.0f));
      }
      if (ImGui::SmallButton("Snap")) {
        gizmo->set_snap_enabled(!snap_on);
      }
      if (snap_on) {
        ImGui::PopStyleColor();
      }
      ImGui::SameLine();
      ImGui::TextDisabled("|");
      ImGui::SameLine();
    }

    auto mode_btn = [&](const char* label, std::uint32_t mode_val) {
      const bool selected = (in_out_shading_mode == mode_val);
      if (selected) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.227f, 0.510f, 0.965f, 1.0f));
      }
      if (ImGui::SmallButton(label)) {
        in_out_shading_mode = mode_val;
      }
      if (selected) {
        ImGui::PopStyleColor();
      }
      ImGui::SameLine();
    };

    mode_btn("Lit", 0U);
    mode_btn("Normals", 1U);
    mode_btn("Unlit", 2U);

    if (m_show_grid) {
      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.22f, 0.58f, 0.42f, 1.0f));
    }
    if (ImGui::SmallButton("Grid")) {
      m_show_grid = !m_show_grid;
    }
    if (m_show_grid) {
      ImGui::PopStyleColor();
    }
    ImGui::SameLine();

    const char* aspects[] = {"Free", "16:9", "16:10", "21:9", "4:3"};
    int aspect_idx = static_cast<int>(m_aspect_mode);
    ImGui::SetNextItemWidth(72.0f);
    if (ImGui::Combo("##AspectLock", &aspect_idx, aspects, 5)) {
      m_aspect_mode = static_cast<AspectMode>(aspect_idx);
    }
  }
  ImGui::EndChild();

  ImGui::PopStyleColor();
  ImGui::PopStyleVar(2);
}

void ViewportPanel::draw_orientation_cube(const Math::Vec2& top_right,
                                          const Math::Mat4x4& view_matrix) {
  constexpr float k_radius = 24.0f;
  const ImVec2 center{top_right.x - k_radius - 6.0f, top_right.y + k_radius + 6.0f};
  ImDrawList* draw_list = ImGui::GetWindowDrawList();

  draw_list->AddCircleFilled(center, k_radius + 6.0f, IM_COL32(20, 20, 24, 190), 24);
  draw_list->AddCircle(center, k_radius + 6.0f, IM_COL32(55, 55, 62, 220), 24, 1.0f);

  struct AxisDesc {
    Math::Vec3 dir;
    ImU32 color;
    const char* label;
  };

  // Transform world X, Y, Z axes into view space using the upper 3x3 of view_matrix.
  auto to_view = [&view_matrix](const Math::Vec3& v) -> Math::Vec3 {
    return Math::Vec3{
      view_matrix.m[0][0] * v.x + view_matrix.m[1][0] * v.y + view_matrix.m[2][0] * v.z,
      view_matrix.m[0][1] * v.x + view_matrix.m[1][1] * v.y + view_matrix.m[2][1] * v.z,
      view_matrix.m[0][2] * v.x + view_matrix.m[1][2] * v.y + view_matrix.m[2][2] * v.z
    };
  };

  std::array<AxisDesc, 3> axes{{
    {to_view(Math::Vec3::right()), IM_COL32(225, 70, 75, 255), "X"},
    {to_view(Math::Vec3::up()),    IM_COL32(80, 210, 105, 255), "Y"},
    {to_view(Math::Vec3::back()),  IM_COL32(75, 135, 240, 255), "Z"}
  }};

  std::sort(axes.begin(), axes.end(), [](const AxisDesc& a, const AxisDesc& b) {
    return a.dir.z < b.dir.z;
  });

  for (const AxisDesc& axis : axes) {
    const ImVec2 tip{
      center.x + axis.dir.x * (k_radius * 0.8f),
      center.y - axis.dir.y * (k_radius * 0.8f)
    };
    draw_list->AddLine(center, tip, axis.color, 2.0f);
    draw_list->AddCircleFilled(tip, 6.5f, axis.color, 12);
    draw_list->AddText(ImVec2(tip.x - 3.5f, tip.y - 6.5f), IM_COL32(245, 245, 245, 255), axis.label);
  }
}

} // namespace KanVerse::Kreator
