/**
 * @file NodeEditorPanel.cpp
 * @brief Implementation of KanVerse::Kreator::NodeEditorPanel.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "NodeEditorPanel.hpp"

namespace KanVerse::Kreator {

NodeEditorPanel::NodeEditorPanel() {
  using namespace KanVerse::UI::Graph;

  const std::uint64_t tex_node = m_canvas.add_node(
    "Texture Sample",
    ImVec2{60.0f, 60.0f},
    IM_COL32(155, 85, 35, 255),
    {{"UV", PinType::Vec2}},
    {{"RGBA", PinType::Vec4}, {"Tex", PinType::Texture}});

  const std::uint64_t tint_node = m_canvas.add_node(
    "Vec3 Tint",
    ImVec2{60.0f, 210.0f},
    IM_COL32(140, 115, 35, 255),
    {},
    {{"Color", PinType::Vec3}});

  const std::uint64_t pbr_node = m_canvas.add_node(
    "PBR Output",
    ImVec2{360.0f, 100.0f},
    IM_COL32(48, 86, 150, 255),
    {{"BaseColor", PinType::Vec4},
     {"Normal", PinType::Vec3},
     {"Roughness", PinType::Float},
     {"AlbedoTex", PinType::Texture}},
    {});

  const auto& nodes = m_canvas.get_nodes();
  const Node* tex_ptr = nullptr;
  const Node* tint_ptr = nullptr;
  const Node* pbr_ptr = nullptr;
  for (const Node& n : nodes) {
    if (n.id == tex_node) tex_ptr = &n;
    if (n.id == tint_node) tint_ptr = &n;
    if (n.id == pbr_node) pbr_ptr = &n;
  }

  if (tex_ptr != nullptr && pbr_ptr != nullptr) {
    m_canvas.add_link(tex_ptr->outputs[0].id, pbr_ptr->inputs[0].id);
    m_canvas.add_link(tex_ptr->outputs[1].id, pbr_ptr->inputs[3].id);
  }
  if (tint_ptr != nullptr && pbr_ptr != nullptr) {
    m_canvas.add_link(tint_ptr->outputs[0].id, pbr_ptr->inputs[1].id);
  }
}

void NodeEditorPanel::spawn_sample_node(int type_index, const ImVec2& canvas_pos) {
  using namespace KanVerse::UI::Graph;

  switch (type_index) {
    case 0:
      m_canvas.add_node(
        "Scalar",
        canvas_pos,
        IM_COL32(45, 125, 90, 255),
        {},
        {{"Value", PinType::Float}});
      break;
    case 1:
      m_canvas.add_node(
        "Vec3",
        canvas_pos,
        IM_COL32(140, 115, 35, 255),
        {},
        {{"XYZ", PinType::Vec3}});
      break;
    case 2:
      m_canvas.add_node(
        "Texture Sample",
        canvas_pos,
        IM_COL32(155, 85, 35, 255),
        {{"UV", PinType::Vec2}},
        {{"RGBA", PinType::Vec4}, {"Tex", PinType::Texture}});
      break;
    case 3:
      m_canvas.add_node(
        "PBR Output",
        canvas_pos,
        IM_COL32(48, 86, 150, 255),
        {{"BaseColor", PinType::Vec4},
         {"Normal", PinType::Vec3},
         {"Roughness", PinType::Float},
         {"AlbedoTex", PinType::Texture}},
        {});
      break;
    case 4:
      m_canvas.add_node(
        "Flow Event",
        canvas_pos,
        IM_COL32(110, 60, 145, 255),
        {{"In", PinType::Flow}},
        {{"Out", PinType::Flow}});
      break;
    default:
      break;
  }
}

void NodeEditorPanel::on_imgui_render() {
  if (!m_is_open) {
    return;
  }

  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.0f, 6.0f));
  if (ImGui::Begin("Node Editor", &m_is_open)) {
    ImGui::PopStyleVar();

    // Compact top toolbar
    ImGui::Text("Zoom: %.0f%%", m_canvas.get_zoom() * 100.0f);
    ImGui::SameLine();
    if (ImGui::SmallButton("Frame All")) {
      m_canvas.frame_all(m_last_canvas_size);
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Clear Selection")) {
      m_canvas.clear_selection();
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Node")) {
      m_context_spawn_pos = ImVec2{180.0f, 140.0f};
      ImGui::OpenPopup("##AddNodePopup");
    }
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.55f, 0.55f, 0.58f, 1.0f),
                       "Scroll: Zoom | Mid/Alt+Drag: Pan | Ctrl+Drag: Cut Wire | Del: Delete");

    if (ImGui::BeginPopup("##AddNodePopup")) {
      if (ImGui::MenuItem("Scalar (Float)")) { spawn_sample_node(0, m_context_spawn_pos); }
      if (ImGui::MenuItem("Vec3"))           { spawn_sample_node(1, m_context_spawn_pos); }
      if (ImGui::MenuItem("Texture Sample")) { spawn_sample_node(2, m_context_spawn_pos); }
      if (ImGui::MenuItem("PBR Output"))     { spawn_sample_node(3, m_context_spawn_pos); }
      if (ImGui::MenuItem("Flow Event"))     { spawn_sample_node(4, m_context_spawn_pos); }
      ImGui::EndPopup();
    }

    m_last_canvas_size = ImGui::GetContentRegionAvail();
    m_canvas.render("##KanVerseNodeCanvas");

    if (m_canvas.consume_context_menu_request(m_context_spawn_pos)) {
      ImGui::OpenPopup("##CanvasContextMenu");
    }

    if (ImGui::BeginPopup("##CanvasContextMenu")) {
      ImGui::TextColored(ImVec4(0.60f, 0.63f, 0.70f, 1.0f), "Add Node");
      ImGui::Separator();
      if (ImGui::MenuItem("Scalar (Float)")) { spawn_sample_node(0, m_context_spawn_pos); }
      if (ImGui::MenuItem("Vec3"))           { spawn_sample_node(1, m_context_spawn_pos); }
      if (ImGui::MenuItem("Texture Sample")) { spawn_sample_node(2, m_context_spawn_pos); }
      if (ImGui::MenuItem("PBR Output"))     { spawn_sample_node(3, m_context_spawn_pos); }
      if (ImGui::MenuItem("Flow Event"))     { spawn_sample_node(4, m_context_spawn_pos); }
      ImGui::Separator();
      if (ImGui::MenuItem("Frame All", "F")) {
        m_canvas.frame_all(m_last_canvas_size);
      }
      if (ImGui::MenuItem("Delete Selected", "Del")) {
        m_canvas.delete_selected_nodes();
      }
      ImGui::EndPopup();
    }
  } else {
    ImGui::PopStyleVar();
  }
  ImGui::End();
}

} // namespace KanVerse::Kreator
