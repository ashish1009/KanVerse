/**
 * @file EditorTitleBar.cpp
 * @brief Implementation of KanVerse::Kreator::UI::EditorTitleBar.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "EditorTitleBar.hpp"

#include <KanVerse/Core/Application.hpp>
#include <KanVerse/Core/Logger.hpp>

#include <imgui.h>

#include <cstdio>

namespace KanVerse::Kreator::UI {

void EditorTitleBar::init(KanVerse::Platform::IWindow* window) noexcept {
  m_window = window;
  KV_LOG_INFO("EditorTitleBar initialized (height: {}px)", static_cast<int>(k_title_bar_height));
}

void EditorTitleBar::render(const std::string& project_name,
                            const std::string& scene_name,
                            bool is_dirty,
                            double fps) {
  const ImGuiIO& io = ImGui::GetIO();

  ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
  ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, k_title_bar_height));

  constexpr ImGuiWindowFlags k_flags =
    ImGuiWindowFlags_NoDecoration |
    ImGuiWindowFlags_NoMove |
    ImGuiWindowFlags_NoResize |
    ImGuiWindowFlags_NoScrollbar |
    ImGuiWindowFlags_NoScrollWithMouse |
    ImGuiWindowFlags_NoSavedSettings |
    ImGuiWindowFlags_NoDocking |
    ImGuiWindowFlags_NoBringToFrontOnFocus;

  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 6.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 4.0f));
  ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.102f, 0.102f, 0.110f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.16f, 0.18f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.24f, 0.24f, 0.28f, 1.0f));

  if (ImGui::Begin("##EditorTitleBar", nullptr, k_flags)) {
    // 1. Left section: 78px traffic light indent + KV badge + compact menu strip.
    ImGui::Dummy(ImVec2(68.0f, 0.0f));
    ImGui::SameLine();

    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.22f, 0.45f, 0.85f, 1.0f));
    ImGui::Button("KV", ImVec2(28.0f, 24.0f));
    ImGui::PopStyleColor();
    ImGui::SameLine();

    auto draw_menu_button = [](const char* label, const char* popup_id) {
      if (ImGui::Button(label, ImVec2(0.0f, 24.0f))) {
        ImGui::OpenPopup(popup_id);
      }
      ImGui::SameLine();
    };

    draw_menu_button("File", "##MenuFile");
    if (ImGui::BeginPopup("##MenuFile")) {
      if (ImGui::MenuItem("New Scene", "Cmd+N")) {}
      if (ImGui::MenuItem("Save Scene", "Cmd+S")) {}
      ImGui::Separator();
      if (ImGui::MenuItem("Quit", "Cmd+Q")) {
        KanVerse::Core::Application::get().close();
      }
      ImGui::EndPopup();
    }

    draw_menu_button("Edit", "##MenuEdit");
    if (ImGui::BeginPopup("##MenuEdit")) {
      ImGui::MenuItem("Undo", "Cmd+Z", false, false);
      ImGui::MenuItem("Redo", "Cmd+Shift+Z", false, false);
      ImGui::EndPopup();
    }

    draw_menu_button("Scene", "##MenuScene");
    if (ImGui::BeginPopup("##MenuScene")) {
      ImGui::MenuItem("Reset Camera", "F");
      ImGui::EndPopup();
    }

    draw_menu_button("Window", "##MenuWindow");
    if (ImGui::BeginPopup("##MenuWindow")) {
      ImGui::MenuItem("Reset Layout");
      ImGui::EndPopup();
    }

    draw_menu_button("Help", "##MenuHelp");
    if (ImGui::BeginPopup("##MenuHelp")) {
      ImGui::TextUnformatted("KanVerse Engine Studio");
      ImGui::EndPopup();
    }

    // 2. Center section: Project/Scene title + dirty indicator + native drag area.
    const float right_cluster_width = 390.0f;
    const float drag_start_x = ImGui::GetCursorPosX();
    const float drag_width = std::max(80.0f, io.DisplaySize.x - drag_start_x - right_cluster_width);

    char title_buf[256]{};
    std::snprintf(title_buf,
                  sizeof(title_buf),
                  "%s — %s%s",
                  project_name.c_str(),
                  scene_name.c_str(),
                  is_dirty ? " *" : "");

    const ImVec2 title_size = ImGui::CalcTextSize(title_buf);
    const float center_x = drag_start_x + std::max(0.0f, (drag_width - title_size.x) * 0.5f);

    ImGui::SetCursorPosX(drag_start_x);
    ImGui::InvisibleButton("##TitleBarDragZone", ImVec2(drag_width, 24.0f));
    if (ImGui::IsItemActivated() && m_window != nullptr) {
      m_window->begin_native_drag();
    }
    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) &&
        m_window != nullptr) {
      m_window->set_maximized(!m_window->is_maximized());
    }

    ImGui::SameLine();
    ImGui::SetCursorPosX(center_x);
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ImVec4(0.86f, 0.87f, 0.90f, 1.0f), "%s", title_buf);

    // 3. Right section: Play/Pause/Step + Git badge + Layout preset + FPS.
    ImGui::SameLine();
    ImGui::SetCursorPosX(std::max(drag_start_x + drag_width + 8.0f,
                                  io.DisplaySize.x - right_cluster_width));

    if (ImGui::Button(m_is_playing ? "Stop" : "Play", ImVec2(44.0f, 24.0f))) {
      m_is_playing = !m_is_playing;
      if (!m_is_playing) {
        m_is_paused = false;
      }
    }
    ImGui::SameLine();

    if (ImGui::Button(m_is_paused ? "Resume" : "Pause", ImVec2(52.0f, 24.0f))) {
      if (m_is_playing) {
        m_is_paused = !m_is_paused;
      }
    }
    ImGui::SameLine();

    ImGui::Button("Step", ImVec2(40.0f, 24.0f));
    ImGui::SameLine();

    ImGui::TextColored(ImVec4(0.45f, 0.80f, 0.55f, 1.0f), "main [synced]");
    ImGui::SameLine();

    const char* presets[] = {"Default", "DCC Quad", "Compact"};
    ImGui::SetNextItemWidth(86.0f);
    ImGui::Combo("##LayoutPreset", &m_layout_preset, presets, 3);
    ImGui::SameLine();

    ImGui::TextColored(ImVec4(0.65f, 0.72f, 0.85f, 1.0f), "%.0f FPS", fps);
  }
  ImGui::End();

  ImGui::PopStyleColor(3);
  ImGui::PopStyleVar(4);
}

} // namespace KanVerse::Kreator::UI
