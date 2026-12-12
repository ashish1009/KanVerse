/**
 * @file SceneHierarchyPanel.cpp
 * @brief Implementation of KanVerse::Kreator::SceneHierarchyPanel.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "SceneHierarchyPanel.hpp"

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/ECS/Components.hpp>
#include <KanVerse/ECS/Entity.hpp>
#include <KanVerse/ECS/RelationshipComponent.hpp>
#include <KanVerse/Platform/Input.hpp>
#include <KanVerse/Platform/KeyCodes.hpp>
#include <KanVerse/UI/Theme.hpp>

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <format>
#include <string>
#include <string_view>

namespace KanVerse::Kreator {

namespace {

constexpr const char* k_entity_drag_payload = "KV_ENTITY";

void draw_vector_glyph(std::string_view glyph_type, const ImVec2& center, float size) {
  ImDrawList* draw_list = ImGui::GetForegroundDrawList();
  const float half = size * 0.5f;
  const UI::ThemePreset theme = UI::ThemeManager::Get().GetPreset();
  const bool is_light = (theme == UI::ThemePreset::StudioLight);
  const bool is_amber = (theme == UI::ThemePreset::ObsidianAmber);

  // 1. Sunburst Directional Light
  if (glyph_type == "Sun" || glyph_type == "Directional Light") {
    const ImU32 sun_color = is_amber
      ? IM_COL32(245, 158, 11, 255)
      : (is_light ? IM_COL32(217, 119, 6, 255) : IM_COL32(255, 215, 60, 255));
    draw_list->AddCircleFilled(center, 3.0f, sun_color, 16);
    constexpr int k_rays = 8;
    for (int i = 0; i < k_rays; ++i) {
      const float angle = static_cast<float>(i) * (3.14159265f / 4.0f);
      const ImVec2 r1(center.x + std::cos(angle) * 4.2f, center.y + std::sin(angle) * 4.2f);
      const ImVec2 r2(center.x + std::cos(angle) * 6.8f, center.y + std::sin(angle) * 6.8f);
      draw_list->AddLine(r1, r2, sun_color, 1.2f);
    }
    return;
  }

  // 2. Point Light Bulb
  if (glyph_type == "Bulb" || glyph_type == "Point Light") {
    const ImU32 bulb_color = is_amber
      ? IM_COL32(245, 158, 11, 255)
      : (is_light ? IM_COL32(217, 119, 6, 255) : IM_COL32(255, 190, 40, 255));
    const ImVec2 bulb_center(center.x, center.y - 1.2f);
    draw_list->AddCircleFilled(bulb_center, 3.6f, bulb_color, 16);
    const ImVec2 base_min(center.x - 1.6f, center.y + 2.0f);
    const ImVec2 base_max(center.x + 1.6f, center.y + 4.2f);
    draw_list->AddRectFilled(
      base_min,
      base_max,
      is_light ? IM_COL32(75, 85, 99, 255) : IM_COL32(180, 150, 90, 255),
      1.0f);
    return;
  }

  // 3. Perspective Camera Viewfinder
  if (glyph_type == "Camera" || glyph_type == "CameraGroup") {
    const ImU32 cam_color = is_amber
      ? IM_COL32(255, 184, 0, 255)
      : (is_light ? IM_COL32(31, 41, 55, 255) : IM_COL32(0, 225, 160, 255));
    const ImVec2 body_min(center.x - half * 0.75f, center.y - half * 0.55f);
    const ImVec2 body_max(center.x + half * 0.25f, center.y + half * 0.55f);
    draw_list->AddRectFilled(body_min, body_max, cam_color, 2.0f);

    const ImVec2 p1(center.x + half * 0.25f, center.y - half * 0.25f);
    const ImVec2 p2(center.x + half * 0.85f, center.y - half * 0.60f);
    const ImVec2 p3(center.x + half * 0.85f, center.y + half * 0.60f);
    const ImVec2 p4(center.x + half * 0.25f, center.y + half * 0.25f);
    draw_list->AddQuadFilled(p1, p2, p3, p4, cam_color);
    return;
  }

  // 4. Sphere
  if (glyph_type == "Sphere") {
    const ImU32 sphere_color = is_amber
      ? IM_COL32(245, 158, 11, 255)
      : (is_light ? IM_COL32(75, 85, 99, 255) : IM_COL32(255, 140, 50, 255));
    const float radius = half * 0.75f;
    draw_list->AddCircleFilled(center, radius, sphere_color, 24);

    const ImVec2 shine_center(center.x - radius * 0.35f, center.y - radius * 0.35f);
    draw_list->AddCircleFilled(
      shine_center,
      radius * 0.32f,
      is_light ? IM_COL32(156, 163, 175, 220) : IM_COL32(255, 205, 120, 220),
      16);

    constexpr int k_segments = 12;
    ImVec2 belt_pts[k_segments + 1];
    for (int i = 0; i <= k_segments; ++i) {
      const float theta = (static_cast<float>(i) / static_cast<float>(k_segments)) * 3.14159265f;
      belt_pts[i] = ImVec2(center.x - std::cos(theta) * radius, center.y + std::sin(theta) * (radius * 0.38f));
    }
    draw_list->AddPolyline(
      belt_pts,
      k_segments + 1,
      is_light ? IM_COL32(31, 41, 55, 200) : IM_COL32(210, 95, 20, 200),
      0,
      1.0f);
    return;
  }

  // 5. Cylinder
  if (glyph_type == "Cylinder") {
    const ImU32 cyl_body = is_amber
      ? IM_COL32(217, 119, 6, 255)
      : (is_light ? IM_COL32(75, 85, 99, 255) : IM_COL32(245, 150, 35, 255));
    const ImU32 cyl_top = is_amber
      ? IM_COL32(255, 184, 0, 255)
      : (is_light ? IM_COL32(107, 114, 128, 255) : IM_COL32(255, 185, 80, 255));
    const float rx = half * 0.65f;
    const float ry = half * 0.28f;
    const float top_y = center.y - half * 0.55f;
    const float bot_y = center.y + half * 0.55f;

    draw_list->AddRectFilled(ImVec2(center.x - rx, top_y), ImVec2(center.x + rx, bot_y), cyl_body);

    constexpr int k_seg = 12;
    ImVec2 bot_curve[k_seg + 1];
    for (int i = 0; i <= k_seg; ++i) {
      const float a = (static_cast<float>(i) / static_cast<float>(k_seg)) * 3.14159265f;
      bot_curve[i] = ImVec2(center.x - std::cos(a) * rx, bot_y + std::sin(a) * ry);
    }
    draw_list->AddConvexPolyFilled(bot_curve, k_seg + 1, cyl_body);

    ImVec2 top_ellipse[k_seg * 2];
    for (int i = 0; i < k_seg * 2; ++i) {
      const float a = (static_cast<float>(i) / static_cast<float>(k_seg * 2)) * 6.2831853f;
      top_ellipse[i] = ImVec2(center.x + std::cos(a) * rx, top_y + std::sin(a) * ry);
    }
    draw_list->AddConvexPolyFilled(top_ellipse, k_seg * 2, cyl_top);
    draw_list->AddPolyline(
      top_ellipse,
      k_seg * 2,
      is_light ? IM_COL32(31, 41, 55, 255) : IM_COL32(255, 215, 130, 255),
      ImDrawFlags_Closed,
      1.0f);
    return;
  }

  // 6. Plane / Quad
  if (glyph_type == "Plane") {
    const float w = half * 0.85f;
    const float h = half * 0.45f;
    const ImVec2 p0(center.x - w * 0.5f, center.y - h);
    const ImVec2 p1(center.x + w,        center.y - h * 0.4f);
    const ImVec2 p2(center.x + w * 0.5f, center.y + h);
    const ImVec2 p3(center.x - w,        center.y + h * 0.4f);

    draw_list->AddQuadFilled(
      p0, p1, p2, p3,
      is_amber ? IM_COL32(180, 105, 15, 230)
               : (is_light ? IM_COL32(107, 114, 128, 230) : IM_COL32(240, 160, 45, 230)));
    draw_list->AddQuad(
      p0, p1, p2, p3,
      is_amber ? IM_COL32(255, 184, 0, 255)
               : (is_light ? IM_COL32(31, 41, 55, 255) : IM_COL32(255, 210, 110, 255)),
      1.2f);

    const ImVec2 mid0((p0.x + p1.x) * 0.5f, (p0.y + p1.y) * 0.5f);
    const ImVec2 mid2((p3.x + p2.x) * 0.5f, (p3.y + p2.y) * 0.5f);
    draw_list->AddLine(
      mid0,
      mid2,
      is_light ? IM_COL32(31, 41, 55, 180) : IM_COL32(200, 110, 20, 180),
      1.0f);
    return;
  }

  // 7. Torus
  if (glyph_type == "Torus") {
    const ImU32 torus_color = is_amber
      ? IM_COL32(245, 158, 11, 255)
      : (is_light ? IM_COL32(75, 85, 99, 255) : IM_COL32(245, 150, 35, 255));
    draw_list->AddCircle(center, half * 0.68f, torus_color, 18, 2.4f);
    return;
  }

  // 8. Cube / Category3D (Isometric Box)
  if (glyph_type == "Cube" || glyph_type == "Category3D") {
    const float r = half * 0.85f;
    const ImVec2 top(center.x, center.y - r);
    const ImVec2 top_right(center.x + r * 0.866f, center.y - r * 0.5f);
    const ImVec2 bot_right(center.x + r * 0.866f, center.y + r * 0.5f);
    const ImVec2 bot(center.x, center.y + r);
    const ImVec2 bot_left(center.x - r * 0.866f, center.y + r * 0.5f);
    const ImVec2 top_left(center.x - r * 0.866f, center.y - r * 0.5f);
    const ImVec2 mid(center.x, center.y);

    if (is_amber) {
      draw_list->AddQuadFilled(top, top_right, mid, top_left, IM_COL32(255, 184, 0, 255));
      draw_list->AddQuadFilled(top_left, mid, bot, bot_left, IM_COL32(217, 119, 6, 255));
      draw_list->AddQuadFilled(mid, top_right, bot_right, bot, IM_COL32(180, 83, 9, 255));
      const ImU32 wire = IM_COL32(255, 215, 100, 255);
      draw_list->AddLine(top, top_right, wire, 1.0f);
      draw_list->AddLine(top_right, bot_right, wire, 1.0f);
      draw_list->AddLine(bot_right, bot, wire, 1.0f);
      draw_list->AddLine(bot, bot_left, wire, 1.0f);
      draw_list->AddLine(bot_left, top_left, wire, 1.0f);
      draw_list->AddLine(top_left, top, wire, 1.0f);
      draw_list->AddLine(mid, top, wire, 1.0f);
      draw_list->AddLine(mid, bot_right, wire, 1.0f);
      draw_list->AddLine(mid, bot_left, wire, 1.0f);
    } else if (is_light) {
      draw_list->AddQuadFilled(top, top_right, mid, top_left, IM_COL32(156, 163, 175, 255));
      draw_list->AddQuadFilled(top_left, mid, bot, bot_left, IM_COL32(107, 114, 128, 255));
      draw_list->AddQuadFilled(mid, top_right, bot_right, bot, IM_COL32(75, 85, 99, 255));
      const ImU32 wire = IM_COL32(31, 41, 55, 230);
      draw_list->AddLine(top, top_right, wire, 1.0f);
      draw_list->AddLine(top_right, bot_right, wire, 1.0f);
      draw_list->AddLine(bot_right, bot, wire, 1.0f);
      draw_list->AddLine(bot, bot_left, wire, 1.0f);
      draw_list->AddLine(bot_left, top_left, wire, 1.0f);
      draw_list->AddLine(top_left, top, wire, 1.0f);
      draw_list->AddLine(mid, top, wire, 1.0f);
      draw_list->AddLine(mid, bot_right, wire, 1.0f);
      draw_list->AddLine(mid, bot_left, wire, 1.0f);
    } else {
      draw_list->AddQuadFilled(top, top_right, mid, top_left, IM_COL32(255, 185, 80, 255));
      draw_list->AddQuadFilled(top_left, mid, bot, bot_left, IM_COL32(220, 130, 25, 255));
      draw_list->AddQuadFilled(mid, top_right, bot_right, bot, IM_COL32(185, 105, 15, 255));
    }
    return;
  }

  // 9. Light Group Category Icon
  if (glyph_type == "LightGroup") {
    const ImU32 light_color = is_amber
      ? IM_COL32(245, 158, 11, 255)
      : (is_light ? IM_COL32(217, 119, 6, 255) : IM_COL32(255, 200, 50, 255));
    draw_list->AddCircleFilled(center, 3.4f, light_color, 16);
    constexpr int k_rays = 6;
    for (int i = 0; i < k_rays; ++i) {
      const float angle = static_cast<float>(i) * (3.14159265f / 3.0f);
      const ImVec2 r1(center.x + std::cos(angle) * 4.4f, center.y + std::sin(angle) * 4.4f);
      const ImVec2 r2(center.x + std::cos(angle) * 6.6f, center.y + std::sin(angle) * 6.6f);
      draw_list->AddLine(r1, r2, light_color, 1.2f);
    }
    return;
  }

  // 10. Delete / Trash Icon
  if (glyph_type == "Trash") {
    const ImU32 trash_color = IM_COL32(235, 75, 75, 240);
    const ImVec2 body_min(center.x - half * 0.45f, center.y - half * 0.20f);
    const ImVec2 body_max(center.x + half * 0.45f, center.y + half * 0.65f);
    draw_list->AddRectFilled(body_min, body_max, trash_color, 1.0f);
    draw_list->AddLine(ImVec2(center.x - half * 0.65f, center.y - half * 0.35f),
                       ImVec2(center.x + half * 0.65f, center.y - half * 0.35f), trash_color, 1.4f);
    draw_list->AddLine(ImVec2(center.x - half * 0.20f, center.y - half * 0.55f),
                       ImVec2(center.x + half * 0.20f, center.y - half * 0.55f), trash_color, 1.2f);
    return;
  }

  // 11. Duplicate / Rename / Child / Empty Node (Diamond)
  if (glyph_type == "Duplicate" || glyph_type == "Rename") {
    const ImU32 col = is_light ? IM_COL32(55, 65, 81, 255) : IM_COL32(180, 190, 205, 240);
    const float s = half * 0.60f;
    if (glyph_type == "Duplicate") {
      draw_list->AddRect(ImVec2(center.x - s, center.y - s),
                         ImVec2(center.x + s * 0.35f, center.y + s * 0.35f), col, 1.0f, 0, 1.2f);
      draw_list->AddRect(ImVec2(center.x - s * 0.35f, center.y - s * 0.35f),
                         ImVec2(center.x + s, center.y + s), col, 1.0f, 0, 1.2f);
    } else {
      draw_list->AddLine(ImVec2(center.x - s, center.y + s),
                         ImVec2(center.x + s, center.y - s), col, 1.5f);
    }
    return;
  }

  const float r = half * 0.65f;
  const ImVec2 p_top(center.x, center.y - r);
  const ImVec2 p_right(center.x + r, center.y);
  const ImVec2 p_bottom(center.x, center.y + r);
  const ImVec2 p_left(center.x - r, center.y);

  if (is_amber) {
    draw_list->AddQuadFilled(p_top, p_right, p_bottom, p_left, IM_COL32(90, 56, 8, 180));
    draw_list->AddQuad(p_top, p_right, p_bottom, p_left, IM_COL32(245, 158, 11, 240), 1.2f);
  } else if (is_light) {
    draw_list->AddQuadFilled(p_top, p_right, p_bottom, p_left, IM_COL32(107, 114, 128, 140));
    draw_list->AddQuad(p_top, p_right, p_bottom, p_left, IM_COL32(31, 41, 55, 220), 1.0f);
  } else {
    draw_list->AddQuadFilled(p_top, p_right, p_bottom, p_left, IM_COL32(0, 195, 255, 70));
    draw_list->AddQuad(p_top, p_right, p_bottom, p_left, IM_COL32(0, 195, 255, 230), 1.2f);
  }
}

[[nodiscard]] bool draw_icon_menu_item(const char* label,
                                       std::string_view glyph_type,
                                       const char* shortcut = nullptr,
                                       bool enabled = true) {
  const ImVec2 start_pos = ImGui::GetCursorScreenPos();
  constexpr float k_icon_size = 13.0f;

  const std::string padded_label = std::format("        {}", label);
  const bool clicked = ImGui::MenuItem(padded_label.c_str(), shortcut, false, enabled);

  const ImVec2 icon_center(
    start_pos.x + 11.0f,
    start_pos.y + ImGui::GetTextLineHeightWithSpacing() * 0.45f);
  draw_vector_glyph(glyph_type, icon_center, k_icon_size);

  return clicked;
}

template <typename Fn>
void draw_icon_submenu(const char* label,
                       std::string_view glyph_type,
                       Fn&& body) {
  const ImVec2 start_pos = ImGui::GetCursorScreenPos();
  constexpr float k_icon_size = 13.0f;

  const std::string padded_label = std::format("        {}", label);
  const bool opened = ImGui::BeginMenu(padded_label.c_str());

  const ImVec2 icon_center(
    start_pos.x + 11.0f,
    start_pos.y + ImGui::GetTextLineHeightWithSpacing() * 0.45f);
  draw_vector_glyph(glyph_type, icon_center, k_icon_size);

  if (opened) {
    body();
    ImGui::EndMenu();
  }
}

[[nodiscard]] ECS::Entity create_mesh_entity(
  ECS::Registry& registry,
  std::string_view name,
  const std::shared_ptr<Renderer::Mesh::Mesh>& mesh,
  const std::shared_ptr<Renderer::Texture2D>& texture,
  const Math::Vec4& color = Math::Vec4{0.85f, 0.85f, 0.90f, 1.0f}) {
  ECS::Entity entity = registry.create_entity(name);
  entity.add<ECS::TransformComponent>(Math::Vec3::zero());
  if (mesh != nullptr && mesh->is_valid()) {
    entity.add<ECS::MeshRendererComponent>(
      mesh->get_vertex_buffer(),
      mesh->get_index_buffer(),
      mesh->get_index_count(),
      color,
      true,
      texture);
  }
  return entity;
}

} // namespace

void SceneHierarchyPanel::on_imgui_render(
  ECS::Registry& registry,
  ECS::SceneGraph& scene_graph,
  SelectionManager& selection,
  const HierarchyCreationMeshes& creation_meshes,
  bool viewport_focused,
  CommandHistory* command_history) {
  ImGui::Begin("Scene Hierarchy");

  const bool window_focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
  const ImGuiIO& io = ImGui::GetIO();

  const bool hw_cmd_d =
    (Platform::Input::is_key_pressed(Platform::KeyCode::LeftCommand) ||
     Platform::Input::is_key_pressed(Platform::KeyCode::RightCommand)) &&
    Platform::Input::is_key_pressed(Platform::KeyCode::D);
  static bool s_hw_cmd_d_was_down = false;
  const bool hw_cmd_d_triggered = hw_cmd_d && !s_hw_cmd_d_was_down;
  s_hw_cmd_d_was_down = hw_cmd_d;

  if (m_renaming_entity == ECS::k_null_entity && !io.WantTextInput) {
    const bool imgui_cmd_d =
      (window_focused || viewport_focused) &&
      (ImGui::IsKeyChordPressed(ImGuiMod_Super | ImGuiKey_D) ||
       ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_D));
    if (imgui_cmd_d || hw_cmd_d_triggered) {
      duplicate_selected_entities(registry, scene_graph, selection, command_history);
    } else if ((window_focused || viewport_focused) &&
               (ImGui::IsKeyPressed(ImGuiKey_Delete, false) ||
                ImGui::IsKeyPressed(ImGuiKey_Backspace, false))) {
      const std::vector<ECS::Entity> to_delete = selection.get_selected_entities();
      for (const ECS::Entity& entity : to_delete) {
        if (entity.is_valid()) {
          if (command_history != nullptr) {
            command_history->push_and_execute(
              std::make_unique<DeleteEntityCommand>(
                registry, scene_graph, selection, entity.get_id()));
          } else {
            destroy_subtree(registry, scene_graph, selection, entity.get_id());
          }
        }
      }
      scene_graph.update_transforms();
    }
  }

  rebuild_flattened_rows(registry);

  ECS::EntityID pending_destroy = ECS::k_null_entity;
  ECS::EntityID pending_duplicate = ECS::k_null_entity;
  ECS::EntityID pending_create_child_for = ECS::k_null_entity;
  ECS::EntityID pending_unparent = ECS::k_null_entity;
  ECS::EntityID pending_reparent_child = ECS::k_null_entity;
  ECS::EntityID pending_reparent_parent = ECS::k_null_entity;
  bool has_pending_reparent = false;

  ImGuiListClipper clipper;
  clipper.Begin(static_cast<int>(m_rows.size()));
  while (clipper.Step()) {
    for (int row_idx = clipper.DisplayStart; row_idx < clipper.DisplayEnd; ++row_idx) {
      const FlattenedRow& row = m_rows[static_cast<std::size_t>(row_idx)];
      if (!registry.is_valid(row.entity_id)) {
        continue;
      }

      ImGui::PushID(static_cast<int>(row.entity_id & 0xFFFFFFFFULL));

      const float indent_px = static_cast<float>(row.depth) * 14.0f;
      if (indent_px > 0.0f) {
        ImGui::Indent(indent_px);
      }

      if (row.has_children) {
        if (ImGui::SmallButton(row.is_expanded ? "v" : ">")) {
          if (row.is_expanded) {
            m_collapsed_entities.insert(row.entity_id);
          } else {
            m_collapsed_entities.erase(row.entity_id);
          }
        }
        ImGui::SameLine(0.0f, 4.0f);
      } else {
        ImGui::Dummy(ImVec2(17.0f, 0.0f));
        ImGui::SameLine(0.0f, 4.0f);
      }

      const std::string& tag = registry.has<ECS::TagComponent>(row.entity_id)
        ? registry.get<ECS::TagComponent>(row.entity_id).tag
        : std::string{"Entity"};

      if (m_renaming_entity == row.entity_id) {
        if (m_focus_rename_input) {
          ImGui::SetKeyboardFocusHere();
          m_focus_rename_input = false;
        }
        ImGui::SetNextItemWidth(-1.0f);
        const bool enter_pressed = ImGui::InputText(
          "##RenameEntity",
          m_rename_buffer,
          sizeof(m_rename_buffer),
          ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
        const bool deactivated = ImGui::IsItemDeactivatedAfterEdit();
        const bool escape_pressed = ImGui::IsKeyPressed(ImGuiKey_Escape);
        const bool clicked_away =
          !ImGui::IsItemActive() && ImGui::IsMouseClicked(ImGuiMouseButton_Left);

        if (escape_pressed) {
          m_renaming_entity = ECS::k_null_entity;
        } else if (enter_pressed || deactivated || clicked_away) {
          if (m_rename_buffer[0] != '\0' && registry.has<ECS::TagComponent>(row.entity_id)) {
            auto& tag_comp = registry.get<ECS::TagComponent>(row.entity_id);
            const std::string new_tag{m_rename_buffer};
            if (tag_comp.tag != new_tag) {
              if (command_history != nullptr) {
                command_history->push_and_execute(
                  std::make_unique<TagCommand>(registry, row.entity_id, tag_comp.tag, new_tag));
              } else {
                tag_comp.tag = new_tag;
              }
            }
          }
          m_renaming_entity = ECS::k_null_entity;
        }
      } else {
        const bool selected = selection.is_selected(row.entity_id);
        const ImGuiSelectableFlags flags =
          ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick;
        if (ImGui::Selectable(tag.c_str(), selected, flags)) {
          if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            begin_rename(registry, row.entity_id);
          } else {
            selection.select(
              ECS::Entity{row.entity_id, &registry},
              io.KeyShift || io.KeySuper);
          }
        }

        if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID)) {
          ImGui::SetDragDropPayload(
            k_entity_drag_payload,
            &row.entity_id,
            sizeof(ECS::EntityID));
          ImGui::TextUnformatted(tag.c_str());
          ImGui::EndDragDropSource();
        }

        if (ImGui::BeginDragDropTarget()) {
          if (const ImGuiPayload* payload =
                ImGui::AcceptDragDropPayload(k_entity_drag_payload)) {
            if (payload->DataSize == sizeof(ECS::EntityID)) {
              pending_reparent_child = *static_cast<const ECS::EntityID*>(payload->Data);
              pending_reparent_parent = row.entity_id;
              has_pending_reparent = true;
            }
          }
          ImGui::EndDragDropTarget();
        }

        push_context_menu_style();
        if (ImGui::BeginPopupContextItem("##EntityRowContext")) {
          if (draw_icon_menu_item("Create Child Empty", "Empty")) {
            pending_create_child_for = row.entity_id;
          }
          ImGui::Separator();
          if (draw_icon_menu_item("Duplicate", "Duplicate", "Cmd+D")) {
            pending_duplicate = row.entity_id;
          }
          if (draw_icon_menu_item("Rename", "Rename")) {
            begin_rename(registry, row.entity_id);
          }
          const bool has_parent =
            registry.has<ECS::RelationshipComponent>(row.entity_id) &&
            registry.get<ECS::RelationshipComponent>(row.entity_id).has_parent();
          if (draw_icon_menu_item("Unparent", "Empty", nullptr, has_parent)) {
            pending_unparent = row.entity_id;
          }
          ImGui::Separator();
          if (draw_icon_menu_item("Delete", "Trash", "Del")) {
            pending_destroy = row.entity_id;
          }
          ImGui::EndPopup();
        }
        pop_context_menu_style();
      }

      if (indent_px > 0.0f) {
        ImGui::Unindent(indent_px);
      }

      ImGui::PopID();
    }
  }

  // Root drop zone occupying remaining empty panel area to unparent dragged entities.
  const ImVec2 remaining = ImGui::GetContentRegionAvail();
  const ImVec2 drop_zone_size{
    std::max(remaining.x, 60.0f),
    std::max(remaining.y, 48.0f)
  };
  ImGui::InvisibleButton("##HierarchyRootDropZone", drop_zone_size);
  if (ImGui::BeginDragDropTarget()) {
    if (const ImGuiPayload* payload =
          ImGui::AcceptDragDropPayload(k_entity_drag_payload)) {
      if (payload->DataSize == sizeof(ECS::EntityID)) {
        pending_reparent_child = *static_cast<const ECS::EntityID*>(payload->Data);
        pending_reparent_parent = ECS::k_null_entity;
        has_pending_reparent = true;
      }
    }
    ImGui::EndDragDropTarget();
  }

  if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
    ImGui::OpenPopup("SceneHierarchyContext");
  }
  if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) &&
      !ImGui::IsAnyItemHovered() &&
      ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
    ImGui::OpenPopup("SceneHierarchyContext");
  }

  // Right-click on empty space creates new entities or lights at scene root.
  push_context_menu_style();
  if (ImGui::BeginPopup("SceneHierarchyContext")) {
    draw_entity_creation_menu_items(
      registry, scene_graph, &selection, creation_meshes, command_history);
    ImGui::EndPopup();
  }
  pop_context_menu_style();

  // Apply deferred structural hierarchy edits outside the ImGuiListClipper loop.
  if (has_pending_reparent && registry.is_valid(pending_reparent_child)) {
    ECS::EntityID old_parent = ECS::k_null_entity;
    if (registry.has<ECS::RelationshipComponent>(pending_reparent_child)) {
      old_parent = registry.get<ECS::RelationshipComponent>(pending_reparent_child).parent;
    }
    if (old_parent != pending_reparent_parent) {
      if (command_history != nullptr) {
        command_history->push_and_execute(
          std::make_unique<ReparentEntityCommand>(
            registry, scene_graph, pending_reparent_child, old_parent, pending_reparent_parent));
      } else {
        scene_graph.set_parent(pending_reparent_child, pending_reparent_parent, true);
        scene_graph.update_transforms();
      }
    }
    if (pending_reparent_parent != ECS::k_null_entity) {
      m_collapsed_entities.erase(pending_reparent_parent);
    }
  }

  if (pending_unparent != ECS::k_null_entity && registry.is_valid(pending_unparent)) {
    ECS::EntityID old_parent = ECS::k_null_entity;
    if (registry.has<ECS::RelationshipComponent>(pending_unparent)) {
      old_parent = registry.get<ECS::RelationshipComponent>(pending_unparent).parent;
    }
    if (old_parent != ECS::k_null_entity) {
      if (command_history != nullptr) {
        command_history->push_and_execute(
          std::make_unique<ReparentEntityCommand>(
            registry, scene_graph, pending_unparent, old_parent, ECS::k_null_entity));
      } else {
        scene_graph.set_parent(pending_unparent, ECS::k_null_entity, true);
        scene_graph.update_transforms();
      }
    }
  }

  if (pending_create_child_for != ECS::k_null_entity &&
      registry.is_valid(pending_create_child_for)) {
    ECS::Entity child = registry.create_entity("Child Entity");
    child.add<ECS::TransformComponent>(Math::Vec3::zero());
    scene_graph.set_parent(child.get_id(), pending_create_child_for, false);
    m_collapsed_entities.erase(pending_create_child_for);
    selection.select(child, false);
    scene_graph.update_transforms();
    if (command_history != nullptr) {
      command_history->push_executed(
        std::make_unique<CreateEntityCommand>(
          registry,
          scene_graph,
          selection,
          child.get_id(),
          pending_create_child_for,
          "Create Child Entity"));
    }
  }

  if (pending_duplicate != ECS::k_null_entity &&
      registry.is_valid(pending_duplicate)) {
    ECS::EntityID parent_id = ECS::k_null_entity;
    if (registry.has<ECS::RelationshipComponent>(pending_duplicate)) {
      parent_id = registry.get<ECS::RelationshipComponent>(pending_duplicate).parent;
    }
    const ECS::EntityID copy_id =
      duplicate_subtree(registry, scene_graph, pending_duplicate, parent_id, true);
    if (copy_id != ECS::k_null_entity) {
      selection.select(ECS::Entity{copy_id, &registry}, false);
      scene_graph.update_transforms();
      if (command_history != nullptr) {
        command_history->push_executed(
          std::make_unique<CreateEntityCommand>(
            registry, scene_graph, selection, copy_id, parent_id, "Duplicate Entity"));
      }
    }
  }

  if (pending_destroy != ECS::k_null_entity &&
      registry.is_valid(pending_destroy)) {
    if (command_history != nullptr) {
      command_history->push_and_execute(
        std::make_unique<DeleteEntityCommand>(
          registry, scene_graph, selection, pending_destroy));
    } else {
      destroy_subtree(registry, scene_graph, selection, pending_destroy);
    }
    scene_graph.update_transforms();
  }

  ImGui::End();
}

void SceneHierarchyPanel::duplicate_selected_entities(
  ECS::Registry& registry,
  ECS::SceneGraph& scene_graph,
  SelectionManager& selection,
  CommandHistory* command_history) {
  const std::vector<ECS::Entity> sources = selection.get_selected_entities();
  if (sources.empty()) {
    return;
  }

  std::vector<ECS::Entity> copies;
  copies.reserve(sources.size());

  for (const ECS::Entity& source : sources) {
    if (!source.is_valid()) {
      continue;
    }
    ECS::EntityID parent_id = ECS::k_null_entity;
    if (source.has<ECS::RelationshipComponent>()) {
      parent_id = source.get<ECS::RelationshipComponent>().parent;
    }
    const ECS::EntityID copy_id =
      duplicate_subtree(registry, scene_graph, source.get_id(), parent_id, true);
    if (copy_id != ECS::k_null_entity) {
      copies.emplace_back(copy_id, &registry);
      if (command_history != nullptr) {
        command_history->push_executed(
          std::make_unique<CreateEntityCommand>(
            registry, scene_graph, selection, copy_id, parent_id, "Duplicate Entity"));
      }
    }
  }

  if (!copies.empty()) {
    selection.clear_selection();
    for (const ECS::Entity& copy : copies) {
      selection.select(copy, true);
    }
    scene_graph.update_transforms();
  }
}

void SceneHierarchyPanel::rebuild_flattened_rows(ECS::Registry& registry) {
  m_rows.clear();

  std::vector<ECS::EntityID> roots;
  registry.view<ECS::TagComponent>().each(
    [&](ECS::EntityID id, const ECS::TagComponent& /*tag*/) {
      if (!registry.has<ECS::RelationshipComponent>(id) ||
          !registry.get<ECS::RelationshipComponent>(id).has_parent()) {
        roots.push_back(id);
      }
    });

  for (ECS::EntityID root_id : roots) {
    append_subtree(registry, root_id, 0U);
  }
}

void SceneHierarchyPanel::append_subtree(ECS::Registry& registry,
                                         ECS::EntityID entity_id,
                                         std::uint32_t depth) {
  if (!registry.is_valid(entity_id)) {
    return;
  }

  const bool has_children =
    registry.has<ECS::RelationshipComponent>(entity_id) &&
    registry.get<ECS::RelationshipComponent>(entity_id).has_children();
  const bool is_expanded =
    has_children && !m_collapsed_entities.contains(entity_id);

  m_rows.push_back(FlattenedRow{
    entity_id,
    depth,
    has_children,
    is_expanded
  });

  if (is_expanded) {
    ECS::EntityID child_id = registry.get<ECS::RelationshipComponent>(entity_id).first_child;
    while (child_id != ECS::k_null_entity && registry.is_valid(child_id)) {
      const ECS::EntityID next_sibling =
        registry.has<ECS::RelationshipComponent>(child_id)
        ? registry.get<ECS::RelationshipComponent>(child_id).next_sibling
        : ECS::k_null_entity;
      append_subtree(registry, child_id, depth + 1U);
      child_id = next_sibling;
    }
  }
}

void SceneHierarchyPanel::begin_rename(ECS::Registry& registry,
                                       ECS::EntityID entity_id) {
  if (!registry.is_valid(entity_id)) {
    return;
  }
  m_renaming_entity = entity_id;
  m_focus_rename_input = true;
  const std::string& current_tag = registry.has<ECS::TagComponent>(entity_id)
    ? registry.get<ECS::TagComponent>(entity_id).tag
    : std::string{"Entity"};
  std::snprintf(m_rename_buffer, sizeof(m_rename_buffer), "%s", current_tag.c_str());
}

ECS::EntityID SceneHierarchyPanel::duplicate_subtree(
  ECS::Registry& registry,
  ECS::SceneGraph& scene_graph,
  ECS::EntityID source_id,
  ECS::EntityID target_parent,
  bool is_root_copy) {
  if (!registry.is_valid(source_id)) {
    return ECS::k_null_entity;
  }

  std::string new_tag = registry.has<ECS::TagComponent>(source_id)
    ? registry.get<ECS::TagComponent>(source_id).tag
    : std::string{"Entity"};
  if (is_root_copy) {
    new_tag += " (Copy)";
  }

  ECS::Entity copy = registry.create_entity(new_tag);

  if (registry.has<ECS::TransformComponent>(source_id)) {
    const auto& src_tr = registry.get<ECS::TransformComponent>(source_id);
    copy.add<ECS::TransformComponent>(src_tr.translation, src_tr.rotation, src_tr.scale);
  }
  if (registry.has<ECS::MeshRendererComponent>(source_id)) {
    const auto& src_mesh = registry.get<ECS::MeshRendererComponent>(source_id);
    copy.add<ECS::MeshRendererComponent>(
      src_mesh.vertex_buffer,
      src_mesh.index_buffer,
      src_mesh.index_count,
      src_mesh.color,
      src_mesh.is_visible,
      src_mesh.texture);
  }
  if (registry.has<ECS::CameraComponent>(source_id)) {
    const auto& src_cam = registry.get<ECS::CameraComponent>(source_id);
    auto& dst_cam = copy.add<ECS::CameraComponent>();
    dst_cam.camera = src_cam.camera;
    dst_cam.is_primary = false;
    dst_cam.fixed_aspect_ratio = src_cam.fixed_aspect_ratio;
  }
  if (registry.has<ECS::DirectionalLightComponent>(source_id)) {
    const auto& src_dir = registry.get<ECS::DirectionalLightComponent>(source_id);
    copy.add<ECS::DirectionalLightComponent>(
      src_dir.direction,
      src_dir.color,
      src_dir.intensity);
  }
  if (registry.has<ECS::PointLightComponent>(source_id)) {
    const auto& src_pt = registry.get<ECS::PointLightComponent>(source_id);
    copy.add<ECS::PointLightComponent>(
      src_pt.color,
      src_pt.intensity,
      src_pt.radius,
      src_pt.falloff);
  }

  if (target_parent != ECS::k_null_entity) {
    scene_graph.set_parent(copy.get_id(), target_parent, false);
  }

  const std::vector<ECS::EntityID> children = scene_graph.get_children(source_id);
  for (ECS::EntityID child_id : children) {
    duplicate_subtree(registry, scene_graph, child_id, copy.get_id(), false);
  }

  return copy.get_id();
}

void SceneHierarchyPanel::destroy_subtree(ECS::Registry& registry,
                                          ECS::SceneGraph& scene_graph,
                                          SelectionManager& selection,
                                          ECS::EntityID entity_id) {
  if (!registry.is_valid(entity_id)) {
    return;
  }

  const std::vector<ECS::EntityID> children = scene_graph.get_children(entity_id);
  for (ECS::EntityID child_id : children) {
    destroy_subtree(registry, scene_graph, selection, child_id);
  }

  scene_graph.remove_parent(entity_id, false);
  if (selection.is_selected(entity_id)) {
    selection.select(ECS::Entity{entity_id, &registry}, true);
  }
  if (m_renaming_entity == entity_id) {
    m_renaming_entity = ECS::k_null_entity;
  }
  m_collapsed_entities.erase(entity_id);
  registry.destroy(entity_id);
}

ECS::Entity SceneHierarchyPanel::spawn_scene_entity(
  SceneEntityKind kind,
  ECS::Registry& registry,
  ECS::SceneGraph& scene_graph,
  SelectionManager* selection,
  const HierarchyCreationMeshes& creation_meshes,
  CommandHistory* command_history) {
  ECS::Entity created{};
  const char* label = "Entity";

  switch (kind) {
    case SceneEntityKind::Empty:
      label = "Empty Entity";
      created = registry.create_entity(label);
      created.add<ECS::TransformComponent>(Math::Vec3::zero());
      break;
    case SceneEntityKind::Cube:
      label = "Cube";
      created = create_mesh_entity(
        registry, label, creation_meshes.cube, creation_meshes.white_texture);
      break;
    case SceneEntityKind::Sphere:
      label = "Sphere";
      created = create_mesh_entity(
        registry, label, creation_meshes.sphere, creation_meshes.white_texture);
      break;
    case SceneEntityKind::Plane:
      label = "Plane";
      created = create_mesh_entity(
        registry, label, creation_meshes.plane, creation_meshes.white_texture);
      break;
    case SceneEntityKind::Cylinder:
      label = "Cylinder";
      created = create_mesh_entity(
        registry, label, creation_meshes.cylinder, creation_meshes.white_texture);
      break;
    case SceneEntityKind::Torus:
      label = "Torus";
      created = create_mesh_entity(
        registry, label, creation_meshes.torus, creation_meshes.white_texture);
      break;
    case SceneEntityKind::DirectionalLight:
      label = "Directional Light";
      created = registry.create_entity(label);
      created.add<ECS::TransformComponent>(Math::Vec3{0.0f, 5.0f, 0.0f});
      created.add<ECS::DirectionalLightComponent>();
      break;
    case SceneEntityKind::PointLight:
      label = "Point Light";
      created = registry.create_entity(label);
      created.add<ECS::TransformComponent>(Math::Vec3{0.0f, 2.0f, 0.0f});
      created.add<ECS::PointLightComponent>();
      break;
    case SceneEntityKind::Camera:
      label = "Camera";
      created = registry.create_entity(label);
      created.add<ECS::TransformComponent>(Math::Vec3{0.0f, 1.5f, 5.0f});
      created.add<ECS::CameraComponent>();
      break;
  }

  if (created.is_valid()) {
    if (selection != nullptr) {
      selection->select(created, false);
    }
    scene_graph.update_transforms();
    if (command_history != nullptr && selection != nullptr) {
      command_history->push_executed(
        std::make_unique<CreateEntityCommand>(
          registry,
          scene_graph,
          *selection,
          created.get_id(),
          ECS::k_null_entity,
          "Create Entity"));
    }
    KV_LOG_INFO("Created entity '{}' [ID: 0x{:016X}]", label, created.get_id());
  }

  return created;
}

void SceneHierarchyPanel::push_context_menu_style() {
  const auto& palette = UI::ThemeManager::Get().GetPalette();
  ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 6.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 7.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 5.0f));
  ImGui::PushStyleColor(ImGuiCol_PopupBg, palette.bgElevated);
  ImGui::PushStyleColor(ImGuiCol_Border, palette.borderAccent);
  ImGui::PushStyleColor(ImGuiCol_Header, palette.bgHover);
  ImGui::PushStyleColor(ImGuiCol_HeaderHovered, palette.bgHover);
  ImGui::PushStyleColor(ImGuiCol_Text, palette.textPrimary);
  ImGui::PushStyleColor(ImGuiCol_Separator, palette.divider);
}

void SceneHierarchyPanel::pop_context_menu_style() {
  ImGui::PopStyleColor(6);
  ImGui::PopStyleVar(4);
}

void SceneHierarchyPanel::draw_entity_creation_menu_items(
  ECS::Registry& registry,
  ECS::SceneGraph& scene_graph,
  SelectionManager* selection,
  const HierarchyCreationMeshes& creation_meshes,
  CommandHistory* command_history) {
  if (draw_icon_menu_item("Create Empty Node", "Empty")) {
    spawn_scene_entity(
      SceneEntityKind::Empty, registry, scene_graph, selection, creation_meshes, command_history);
  }

  ImGui::Separator();

  draw_icon_submenu("3D Objects", "Category3D", [&]() {
    if (draw_icon_menu_item("Cube", "Cube")) {
      spawn_scene_entity(
        SceneEntityKind::Cube, registry, scene_graph, selection, creation_meshes, command_history);
    }
    if (draw_icon_menu_item("Sphere", "Sphere")) {
      spawn_scene_entity(
        SceneEntityKind::Sphere, registry, scene_graph, selection, creation_meshes, command_history);
    }
    if (draw_icon_menu_item("Plane", "Plane")) {
      spawn_scene_entity(
        SceneEntityKind::Plane, registry, scene_graph, selection, creation_meshes, command_history);
    }
    if (draw_icon_menu_item("Cylinder", "Cylinder")) {
      spawn_scene_entity(
        SceneEntityKind::Cylinder, registry, scene_graph, selection, creation_meshes, command_history);
    }
    if (draw_icon_menu_item("Torus", "Torus")) {
      spawn_scene_entity(
        SceneEntityKind::Torus, registry, scene_graph, selection, creation_meshes, command_history);
    }
  });

  draw_icon_submenu("Camera", "CameraGroup", [&]() {
    if (draw_icon_menu_item("Perspective Camera", "Camera")) {
      spawn_scene_entity(
        SceneEntityKind::Camera, registry, scene_graph, selection, creation_meshes, command_history);
    }
  });

  draw_icon_submenu("Light", "LightGroup", [&]() {
    if (draw_icon_menu_item("Directional Light", "Sun")) {
      spawn_scene_entity(
        SceneEntityKind::DirectionalLight, registry, scene_graph, selection, creation_meshes, command_history);
    }
    if (draw_icon_menu_item("Point Light", "Bulb")) {
      spawn_scene_entity(
        SceneEntityKind::PointLight, registry, scene_graph, selection, creation_meshes, command_history);
    }
  });
}

} // namespace KanVerse::Kreator
