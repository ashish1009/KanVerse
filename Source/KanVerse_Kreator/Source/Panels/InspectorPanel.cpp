/**
 * @file InspectorPanel.cpp
 * @brief Implementation of KanVerse::Kreator::InspectorPanel.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "InspectorPanel.hpp"

#include <KanVerse/ECS/Components.hpp>
#include <KanVerse/ECS/Entity.hpp>
#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/UI/Theme.hpp>

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace KanVerse::Kreator {

namespace {

[[nodiscard]] Math::Vec3 quat_to_euler_rad(const Math::Quat& q_in) noexcept {
  const Math::Quat q = q_in.normalized();
  const float sin_p = std::clamp(2.0f * ((q.w * q.x) - (q.y * q.z)), -1.0f, 1.0f);
  const float pitch = std::asin(sin_p);
  const float yaw = std::atan2(
    2.0f * ((q.w * q.y) + (q.x * q.z)),
    1.0f - (2.0f * ((q.x * q.x) + (q.y * q.y))));
  const float roll = std::atan2(
    2.0f * ((q.w * q.z) + (q.x * q.y)),
    1.0f - (2.0f * ((q.x * q.x) + (q.z * q.z))));
  return Math::Vec3{pitch, yaw, roll};
}

bool draw_vec3_control(const char* label,
                       Math::Vec3& values,
                       float reset_value = 0.0f,
                       float speed = 0.1f,
                       float column_width = 96.0f,
                       bool* out_activated = nullptr,
                       bool* out_deactivated = nullptr) {
  bool modified = false;
  ImGui::PushID(label);

  if (ImGui::BeginTable("##Vec3Table", 2, ImGuiTableFlags_SizingFixedFit)) {
    ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, column_width);
    ImGui::TableSetupColumn("Values", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableNextRow();

    ImGui::TableSetColumnIndex(0);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);

    ImGui::TableSetColumnIndex(1);
    const float line_height = ImGui::GetFrameHeight();
    const ImVec2 button_size{line_height + 2.0f, line_height};
    const float avail_w = ImGui::GetContentRegionAvail().x;
    const float drag_w = std::max(32.0f, (avail_w - (button_size.x * 3.0f) - 12.0f) / 3.0f);

    auto axis_field = [&](const char* btn_label,
                          const char* drag_id,
                          float& val,
                          const ImVec4& btn_col,
                          const ImVec4& btn_hover) {
      ImGui::PushStyleColor(ImGuiCol_Button, btn_col);
      ImGui::PushStyleColor(ImGuiCol_ButtonHovered, btn_hover);
      ImGui::PushStyleColor(ImGuiCol_ButtonActive, btn_col);
      if (ImGui::Button(btn_label, button_size)) {
        if (out_activated != nullptr) {
          *out_activated = true;
        }
        val = reset_value;
        modified = true;
        if (out_deactivated != nullptr) {
          *out_deactivated = true;
        }
      }
      ImGui::PopStyleColor(3);

      ImGui::SameLine(0.0f, 2.0f);
      ImGui::SetNextItemWidth(drag_w);
      if (ImGui::DragFloat(drag_id, &val, speed, 0.0f, 0.0f, "%.2f")) {
        modified = true;
      }
      if (out_activated != nullptr && ImGui::IsItemActivated()) {
        *out_activated = true;
      }
      if (out_deactivated != nullptr && ImGui::IsItemDeactivatedAfterEdit()) {
        *out_deactivated = true;
      }
    };

    axis_field("X", "##X", values.x,
               ImVec4(0.878f, 0.322f, 0.322f, 1.0f),
               ImVec4(0.950f, 0.420f, 0.420f, 1.0f));
    ImGui::SameLine(0.0f, 4.0f);
    axis_field("Y", "##Y", values.y,
               ImVec4(0.322f, 0.769f, 0.420f, 1.0f),
               ImVec4(0.420f, 0.850f, 0.520f, 1.0f));
    ImGui::SameLine(0.0f, 4.0f);
    axis_field("Z", "##Z", values.z,
               ImVec4(0.298f, 0.553f, 0.965f, 1.0f),
               ImVec4(0.400f, 0.650f, 1.000f, 1.0f));

    ImGui::EndTable();
  }

  ImGui::PopID();
  return modified;
}

template <typename TComponent, typename TDrawFn>
void draw_component(const char* title,
                    ECS::Registry& registry,
                    ECS::EntityID entity_id,
                    bool removable,
                    TDrawFn&& draw_fn) {
  if (!registry.has<TComponent>(entity_id)) {
    return;
  }

  constexpr ImGuiTreeNodeFlags k_tree_flags =
    ImGuiTreeNodeFlags_DefaultOpen |
    ImGuiTreeNodeFlags_Framed |
    ImGuiTreeNodeFlags_SpanAvailWidth |
    ImGuiTreeNodeFlags_AllowOverlap |
    ImGuiTreeNodeFlags_FramePadding;

  ImGui::PushID(title);
  const ImVec2 avail = ImGui::GetContentRegionAvail();
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6.0f, 4.0f));
  const float line_height = ImGui::GetFrameHeight();
  const bool open = ImGui::TreeNodeEx("##ComponentHeader", k_tree_flags, "%s", title);
  ImGui::PopStyleVar();

  bool remove_requested = false;
  if (removable) {
    ImGui::SameLine(avail.x - line_height * 0.5f);
    if (ImGui::Button("...", ImVec2(line_height, line_height))) {
      ImGui::OpenPopup("##ComponentSettings");
    }
    if (ImGui::BeginPopup("##ComponentSettings")) {
      if (ImGui::MenuItem("Remove Component")) {
        remove_requested = true;
      }
      ImGui::EndPopup();
    }
  }

  if (open) {
    draw_fn(registry.get<TComponent>(entity_id));
    ImGui::TreePop();
  }

  if (remove_requested) {
    registry.remove<TComponent>(entity_id);
  }

  ImGui::PopID();
  ImGui::Spacing();
}

} // namespace

void InspectorPanel::on_imgui_render(
  ECS::Registry& registry,
  ECS::SceneGraph& scene_graph,
  const SelectionManager& selection,
  const HierarchyCreationMeshes& creation_meshes,
  CommandHistory* command_history) {
  ImGui::Begin("Inspector");

  const ECS::Entity primary = selection.get_primary_selection();
  if (!primary.is_valid()) {
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const char* empty_msg = "Select an entity to inspect its properties.";
    const ImVec2 text_size = ImGui::CalcTextSize(empty_msg);
    ImGui::SetCursorPosX(std::max(12.0f, (avail.x - text_size.x) * 0.5f));
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + std::max(24.0f, avail.y * 0.35f));
    ImGui::TextColored(ImVec4(0.55f, 0.55f, 0.58f, 1.0f), "%s", empty_msg);
    ImGui::End();
    return;
  }

  const ECS::EntityID entity_id = primary.get_id();
  const std::size_t selection_count = selection.get_selected_entities().size();
  if (selection_count > 1U) {
    ImGui::TextColored(
      ImVec4(0.227f, 0.510f, 0.965f, 1.0f),
      "Primary Entity (+%zu selected)",
      selection_count - 1U);
  }

  // Header row: editable Tag/Name + read-only JetBrains Mono Entity ID pill.
  if (registry.has<ECS::TagComponent>(entity_id)) {
    auto& tag_comp = registry.get<ECS::TagComponent>(entity_id);
    char tag_buf[128]{};
    std::snprintf(tag_buf, sizeof(tag_buf), "%s", tag_comp.tag.c_str());

    const float avail_w = ImGui::GetContentRegionAvail().x;
    const float id_pill_w = 136.0f;
    ImGui::SetNextItemWidth(std::max(100.0f, avail_w - id_pill_w - 8.0f));
    if (ImGui::InputText("##EntityTag", tag_buf, sizeof(tag_buf))) {
      tag_comp.tag = tag_buf;
    }
    if (ImGui::IsItemActivated()) {
      m_tag_editing_entity = entity_id;
      m_tag_snapshot = tag_comp.tag;
    }
    if (ImGui::IsItemDeactivatedAfterEdit() &&
        command_history != nullptr &&
        m_tag_editing_entity == entity_id &&
        tag_comp.tag != m_tag_snapshot) {
      command_history->push_executed(
        std::make_unique<TagCommand>(registry, entity_id, m_tag_snapshot, tag_comp.tag));
    }

    ImGui::SameLine();
    if (ImFont* mono = UI::Theme::get_mono_font(); mono != nullptr) {
      ImGui::PushFont(mono);
      ImGui::TextColored(
        ImVec4(0.55f, 0.55f, 0.58f, 1.0f),
        "0x%016llX",
        static_cast<unsigned long long>(entity_id));
      ImGui::PopFont();
    } else {
      ImGui::TextColored(
        ImVec4(0.55f, 0.55f, 0.58f, 1.0f),
        "0x%016llX",
        static_cast<unsigned long long>(entity_id));
    }
  }

  ImGui::Separator();
  ImGui::Spacing();

  draw_component<ECS::TransformComponent>(
    "Transform",
    registry,
    entity_id,
    false,
    [&](ECS::TransformComponent& tr) {
      bool changed = false;
      bool activated = false;
      bool deactivated = false;
      const TransformSnapshot before_frame{tr.translation, tr.rotation, tr.scale};

      Math::Vec3 pos = tr.translation;
      if (draw_vec3_control("Position", pos, 0.0f, 0.05f, 96.0f, &activated, &deactivated)) {
        tr.set_translation(pos);
        changed = true;
      }

      if (m_cached_euler_entity != entity_id || tr.rotation != m_cached_rotation) {
        m_cached_euler_entity = entity_id;
        m_cached_rotation = tr.rotation;
        const Math::Vec3 euler_rad = quat_to_euler_rad(tr.rotation);
        m_cached_euler_deg = Math::Vec3{
          Math::degrees(euler_rad.x),
          Math::degrees(euler_rad.y),
          Math::degrees(euler_rad.z)
        };
      }

      if (draw_vec3_control("Rotation", m_cached_euler_deg, 0.0f, 0.5f, 96.0f, &activated, &deactivated)) {
        tr.set_rotation_euler(Math::Vec3{
          Math::radians(m_cached_euler_deg.x),
          Math::radians(m_cached_euler_deg.y),
          Math::radians(m_cached_euler_deg.z)
        });
        m_cached_rotation = tr.rotation;
        changed = true;
      }

      Math::Vec3 scl = tr.scale;
      if (draw_vec3_control("Scale", scl, 1.0f, 0.05f, 96.0f, &activated, &deactivated)) {
        scl.x = std::max(0.001f, scl.x);
        scl.y = std::max(0.001f, scl.y);
        scl.z = std::max(0.001f, scl.z);
        tr.set_scale(scl);
        changed = true;
      }

      if (activated) {
        m_transform_editing_entity = entity_id;
        m_transform_snapshot = before_frame;
      }

      if (deactivated &&
          command_history != nullptr &&
          m_transform_editing_entity == entity_id) {
        if (tr.translation != m_transform_snapshot.translation ||
            tr.rotation != m_transform_snapshot.rotation ||
            tr.scale != m_transform_snapshot.scale) {
          std::vector<TransformCommand::Entry> entries;
          entries.push_back(TransformCommand::Entry{
            entity_id,
            m_transform_snapshot,
            TransformSnapshot{tr.translation, tr.rotation, tr.scale}
          });
          command_history->push_executed(
            std::make_unique<TransformCommand>(
              registry,
              scene_graph,
              std::move(entries),
              "Edit Transform"));
        }
        m_transform_editing_entity = ECS::k_null_entity;
      }

      if (changed) {
        scene_graph.update_transforms();
      }
    });

  draw_component<ECS::MeshRendererComponent>(
    "Mesh Renderer",
    registry,
    entity_id,
    true,
    [&](ECS::MeshRendererComponent& mesh) {
      const ECS::MeshRendererComponent before_frame = mesh;
      static ECS::EntityID s_mesh_edit_id = ECS::k_null_entity;
      static ECS::MeshRendererComponent s_mesh_before{};

      if (ImGui::Checkbox("Visible", &mesh.is_visible) && command_history != nullptr) {
        command_history->push_executed(
          std::make_unique<PropertyCommand<ECS::MeshRendererComponent>>(
            registry, entity_id, before_frame, mesh, "Toggle Visibility"));
      }
      ImGui::ColorEdit4("Albedo", &mesh.color.x);
      if (ImGui::IsItemActivated()) {
        s_mesh_edit_id = entity_id;
        s_mesh_before = before_frame;
      }
      if (ImGui::IsItemDeactivatedAfterEdit() &&
          command_history != nullptr &&
          s_mesh_edit_id == entity_id) {
        command_history->push_executed(
          std::make_unique<PropertyCommand<ECS::MeshRendererComponent>>(
            registry, entity_id, s_mesh_before, mesh, "Edit Albedo"));
      }
      ImGui::TextDisabled(
        "Indices: %u | Texture: %s",
        mesh.index_count,
        (mesh.texture != nullptr) ? "Bound" : "Default White");
    });

  draw_component<ECS::CameraComponent>(
    "Camera",
    registry,
    entity_id,
    true,
    [&](ECS::CameraComponent& cam) {
      const ECS::CameraComponent before_frame = cam;
      bool toggled = ImGui::Checkbox("Primary", &cam.is_primary);
      toggled = ImGui::Checkbox("Fixed Aspect Ratio", &cam.fixed_aspect_ratio) || toggled;
      if (toggled && command_history != nullptr) {
        command_history->push_executed(
          std::make_unique<PropertyCommand<ECS::CameraComponent>>(
            registry, entity_id, before_frame, cam, "Edit Camera"));
      }
      ImGui::TextDisabled(
        "Instance: %s",
        (cam.camera != nullptr) ? "Attached" : "Unbound");
    });

  draw_component<ECS::DirectionalLightComponent>(
    "Directional Light",
    registry,
    entity_id,
    true,
    [&](ECS::DirectionalLightComponent& light) {
      const ECS::DirectionalLightComponent before_frame = light;
      static ECS::EntityID s_dir_edit_id = ECS::k_null_entity;
      static ECS::DirectionalLightComponent s_dir_before{};
      bool activated = false;
      bool deactivated = false;

      if (draw_vec3_control("Direction", light.direction, -0.5f, 0.02f, 96.0f, &activated, &deactivated)) {
        if (light.direction.length_squared() > Math::EPSILON) {
          light.direction = light.direction.normalized();
        }
      }
      ImGui::ColorEdit3("Color", &light.color.x);
      activated = activated || ImGui::IsItemActivated();
      deactivated = deactivated || ImGui::IsItemDeactivatedAfterEdit();

      ImGui::DragFloat("Intensity", &light.intensity, 0.05f, 0.0f, 50.0f, "%.2f");
      activated = activated || ImGui::IsItemActivated();
      deactivated = deactivated || ImGui::IsItemDeactivatedAfterEdit();

      if (activated) {
        s_dir_edit_id = entity_id;
        s_dir_before = before_frame;
      }
      if (deactivated && command_history != nullptr && s_dir_edit_id == entity_id) {
        command_history->push_executed(
          std::make_unique<PropertyCommand<ECS::DirectionalLightComponent>>(
            registry, entity_id, s_dir_before, light, "Edit Directional Light"));
      }
    });

  draw_component<ECS::PointLightComponent>(
    "Point Light",
    registry,
    entity_id,
    true,
    [&](ECS::PointLightComponent& light) {
      const ECS::PointLightComponent before_frame = light;
      static ECS::EntityID s_pt_edit_id = ECS::k_null_entity;
      static ECS::PointLightComponent s_pt_before{};
      bool activated = false;
      bool deactivated = false;

      ImGui::ColorEdit3("Color", &light.color.x);
      activated = activated || ImGui::IsItemActivated();
      deactivated = deactivated || ImGui::IsItemDeactivatedAfterEdit();

      ImGui::DragFloat("Intensity", &light.intensity, 0.05f, 0.0f, 100.0f, "%.2f");
      activated = activated || ImGui::IsItemActivated();
      deactivated = deactivated || ImGui::IsItemDeactivatedAfterEdit();

      ImGui::DragFloat("Radius", &light.radius, 0.1f, 0.1f, 200.0f, "%.2f m");
      activated = activated || ImGui::IsItemActivated();
      deactivated = deactivated || ImGui::IsItemDeactivatedAfterEdit();

      ImGui::DragFloat("Falloff", &light.falloff, 0.05f, 0.1f, 10.0f, "%.2f");
      activated = activated || ImGui::IsItemActivated();
      deactivated = deactivated || ImGui::IsItemDeactivatedAfterEdit();

      if (activated) {
        s_pt_edit_id = entity_id;
        s_pt_before = before_frame;
      }
      if (deactivated && command_history != nullptr && s_pt_edit_id == entity_id) {
        command_history->push_executed(
          std::make_unique<PropertyCommand<ECS::PointLightComponent>>(
            registry, entity_id, s_pt_before, light, "Edit Point Light"));
      }
    });

  // Note: SpriteRendererComponent, RigidBodyComponent, and ColliderComponent drawers
  // will be added here once those component types are introduced in KanVerse_ECS.

  ImGui::Spacing();
  const float button_w = ImGui::GetContentRegionAvail().x;
  if (ImGui::Button("+ Add Component", ImVec2(button_w, 28.0f))) {
    ImGui::OpenPopup("AddComponentPopup");
  }

  if (ImGui::BeginPopup("AddComponentPopup")) {
    if (!registry.has<ECS::MeshRendererComponent>(entity_id)) {
      if (ImGui::MenuItem("Mesh Renderer")) {
        if (creation_meshes.cube != nullptr && creation_meshes.cube->is_valid()) {
          registry.emplace<ECS::MeshRendererComponent>(
            entity_id,
            creation_meshes.cube->get_vertex_buffer(),
            creation_meshes.cube->get_index_buffer(),
            creation_meshes.cube->get_index_count(),
            Math::Vec4{0.85f, 0.85f, 0.90f, 1.0f},
            true,
            creation_meshes.white_texture);
        } else {
          registry.emplace<ECS::MeshRendererComponent>(entity_id);
        }
      }
    }
    if (!registry.has<ECS::CameraComponent>(entity_id)) {
      if (ImGui::MenuItem("Camera")) {
        registry.emplace<ECS::CameraComponent>(entity_id);
      }
    }
    if (!registry.has<ECS::DirectionalLightComponent>(entity_id)) {
      if (ImGui::MenuItem("Directional Light")) {
        registry.emplace<ECS::DirectionalLightComponent>(entity_id);
      }
    }
    if (!registry.has<ECS::PointLightComponent>(entity_id)) {
      if (ImGui::MenuItem("Point Light")) {
        registry.emplace<ECS::PointLightComponent>(entity_id);
      }
    }
    ImGui::EndPopup();
  }

  ImGui::End();
}

} // namespace KanVerse::Kreator
