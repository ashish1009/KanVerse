/**
 * @file EditorTitleBar.cpp
 * @brief Implementation of KanVerse::Kreator::UI::EditorTitleBar.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "EditorTitleBar.hpp"
#include "../Editor/UndoStack.hpp"

#include <KanVerse/Core/Application.hpp>
#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/UI/Dockspace.hpp>
#include <KanVerse/UI/IconAtlas.hpp>
#include <KanVerse/UI/Theme.hpp>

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
                            double fps,
                            KanVerse::Kreator::CommandHistory* command_history) {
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
    // 1. Left section: 78px traffic light indent + IKan.png badge + compact menu strip.
    ImGui::Dummy(ImVec2(68.0f, 0.0f));
    ImGui::SameLine();

    if (void* logo_id = KanVerse::UI::IconAtlas::get_logo_texture_id(); logo_id != nullptr) {
      ImGui::Image(reinterpret_cast<ImTextureID>(logo_id), ImVec2(24.0f, 24.0f));
    } else {
      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.227f, 0.510f, 0.965f, 1.0f));
      ImGui::Button("KV", ImVec2(28.0f, 24.0f));
      ImGui::PopStyleColor();
    }
    ImGui::SameLine();

    auto draw_menu_button = [](const char* label, const char* popup_id) {
      if (ImGui::Button(label, ImVec2(0.0f, 24.0f))) {
        ImGui::OpenPopup(popup_id);
      }
      ImGui::SameLine();
    };

    draw_menu_button("File", "##MenuFile");
    if (ImGui::BeginPopup("##MenuFile")) {
      if (ImGui::MenuItem("New Scene", "Cmd+N")) {
        m_new_scene_requested = true;
      }
      if (ImGui::MenuItem("Open Scene...", "Cmd+O")) {
        m_open_scene_requested = true;
      }
      if (ImGui::MenuItem("Save Scene", "Cmd+S")) {
        m_save_scene_requested = true;
      }
      if (ImGui::MenuItem("Save Scene As...", "Cmd+Shift+S")) {
        m_save_scene_as_requested = true;
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Quit", "Cmd+Q")) {
        KanVerse::Core::Application::get().close();
      }
      ImGui::EndPopup();
    }

    draw_menu_button("Edit", "##MenuEdit");
    if (ImGui::BeginPopup("##MenuEdit")) {
      const bool can_undo = (command_history != nullptr) && command_history->can_undo();
      const bool can_redo = (command_history != nullptr) && command_history->can_redo();

      char undo_label[96] = "Undo";
      if (can_undo && command_history->get_undo_name() != nullptr) {
        std::snprintf(undo_label, sizeof(undo_label), "Undo %s", command_history->get_undo_name());
      }
      if (ImGui::MenuItem(undo_label, "Cmd+Z", false, can_undo) && command_history != nullptr) {
        command_history->undo();
      }

      char redo_label[96] = "Redo";
      if (can_redo && command_history->get_redo_name() != nullptr) {
        std::snprintf(redo_label, sizeof(redo_label), "Redo %s", command_history->get_redo_name());
      }
      if (ImGui::MenuItem(redo_label, "Cmd+Shift+Z", false, can_redo) && command_history != nullptr) {
        command_history->redo();
      }
      ImGui::EndPopup();
    }

    draw_menu_button("Scene", "##MenuScene");
    if (ImGui::BeginPopup("##MenuScene")) {
      ImGui::MenuItem("Reset Camera", "F");
      ImGui::EndPopup();
    }

    draw_menu_button("Window", "##MenuWindow");
    if (ImGui::BeginPopup("##MenuWindow")) {
      if (ImGui::MenuItem("Reset Layout")) {
        KanVerse::UI::Dockspace::reset_layout();
      }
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

    // 3. Right section: IconAtlas Play/Pause/Step + Git badge + Layout preset + FPS.
    ImGui::SameLine();
    ImGui::SetCursorPosX(std::max(drag_start_x + drag_width + 8.0f,
                                  io.DisplaySize.x - right_cluster_width));

    if (KanVerse::UI::IconAtlas::icon_button(
          "##PlayStopBtn",
          m_is_playing ? KanVerse::UI::IconType::Stop : KanVerse::UI::IconType::Play,
          14.0f,
          m_is_playing ? 0xFF55'55F0U : 0xFF55'D870U,
          m_is_playing ? "Stop Simulation" : "Play Simulation")) {
      m_is_playing = !m_is_playing;
      if (!m_is_playing) {
        m_is_paused = false;
      }
    }
    ImGui::SameLine();

    if (KanVerse::UI::IconAtlas::icon_button(
          "##PauseBtn",
          KanVerse::UI::IconType::Pause,
          14.0f,
          m_is_paused ? 0xFFF6'823AU : 0xFFE5'E5E5U,
          m_is_paused ? "Resume Simulation" : "Pause Simulation")) {
      if (m_is_playing) {
        m_is_paused = !m_is_paused;
      }
    }
    ImGui::SameLine();

    KanVerse::UI::IconAtlas::icon_button(
      "##StepBtn",
      KanVerse::UI::IconType::Step,
      14.0f,
      0xFFE5'E5E5U,
      "Step Frame");
    ImGui::SameLine();

    if (KanVerse::UI::IconAtlas::icon_button(
          "##ResetLayoutBtn",
          KanVerse::UI::IconType::Layout,
          14.0f,
          0xFFE5'E5E5U,
          "Reset Workspace Layout")) {
      KanVerse::UI::Dockspace::reset_layout();
    }
    ImGui::SameLine();

    ImFont* mono = KanVerse::UI::Theme::get_mono_font();
    if (mono != nullptr) {
      ImGui::PushFont(mono);
    }

    ImGui::TextColored(ImVec4(0.45f, 0.80f, 0.55f, 1.0f), "main [synced]");
    ImGui::SameLine();

    const char* presets[] = {"Default", "DCC Quad", "Compact"};
    ImGui::SetNextItemWidth(86.0f);
    if (ImGui::Combo("##LayoutPreset", &m_layout_preset, presets, 3)) {
      KanVerse::UI::Dockspace::reset_layout();
    }
    ImGui::SameLine();

    ImGui::TextColored(ImVec4(0.65f, 0.72f, 0.85f, 1.0f), "%.0f FPS", fps);

    if (mono != nullptr) {
      ImGui::PopFont();
    }
  }
  ImGui::End();

  ImGui::PopStyleColor(3);
  ImGui::PopStyleVar(4);
}

} // namespace KanVerse::Kreator::UI
