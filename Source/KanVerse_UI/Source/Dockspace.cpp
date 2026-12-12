/**
 * @file Dockspace.cpp
 * @brief Implementation of KanVerse::UI::Dockspace and bottom status bar.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/UI/Dockspace.hpp>
#include <KanVerse/UI/Theme.hpp>

#include <imgui.h>
#include <imgui_internal.h>

#include <filesystem>

namespace KanVerse::UI {

namespace {

bool g_reset_requested{false};
bool g_checked_initial_layout{false};

void build_default_dock_layout(ImGuiID dockspace_id, const ImVec2& size) {
  ImGui::DockBuilderRemoveNode(dockspace_id);
  ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
  ImGui::DockBuilderSetNodeSize(dockspace_id, size);

  ImGuiID dock_main = dockspace_id;
  const ImGuiID dock_left =
    ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Left, 0.18f, nullptr, &dock_main);
  const ImGuiID dock_right =
    ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Right, 0.268f, nullptr, &dock_main);
  const ImGuiID dock_bottom =
    ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Down, 0.25f, nullptr, &dock_main);

  ImGui::DockBuilderDockWindow("Scene Hierarchy", dock_left);
  ImGui::DockBuilderDockWindow("Inspector", dock_right);
  ImGui::DockBuilderDockWindow("Content Browser", dock_bottom);
  ImGui::DockBuilderDockWindow("Console", dock_bottom);
  ImGui::DockBuilderDockWindow("Viewport", dock_main);

  ImGui::DockBuilderFinish(dockspace_id);
  KV_LOG_INFO("Dockspace: Built 4-quadrant Maya/Blender workspace layout.");
}

} // namespace

void Dockspace::begin(float top_inset) {
  const ImGuiIO& io = ImGui::GetIO();
  const float avail_height =
    (io.DisplaySize.y - top_inset - k_status_bar_height > 64.0f)
      ? (io.DisplaySize.y - top_inset - k_status_bar_height)
      : 64.0f;
  const ImVec2 host_size{io.DisplaySize.x, avail_height};

  ImGui::SetNextWindowPos(ImVec2(0.0f, top_inset));
  ImGui::SetNextWindowSize(host_size);

  constexpr ImGuiWindowFlags k_host_flags =
    ImGuiWindowFlags_NoTitleBar |
    ImGuiWindowFlags_NoCollapse |
    ImGuiWindowFlags_NoResize |
    ImGuiWindowFlags_NoMove |
    ImGuiWindowFlags_NoBringToFrontOnFocus |
    ImGuiWindowFlags_NoNavFocus |
    ImGuiWindowFlags_NoBackground;

  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

  ImGui::Begin("##KanVerseMasterDockspace", nullptr, k_host_flags);
  ImGui::PopStyleVar(3);

  const ImGuiID dockspace_id = ImGui::GetID("KanVerseWorkspaceDock");
  if (!g_checked_initial_layout) {
    g_checked_initial_layout = true;
    const ImGuiDockNode* existing_node = ImGui::DockBuilderGetNode(dockspace_id);
    const bool has_split = (existing_node != nullptr) && existing_node->IsSplitNode();
    const char* ini_path = io.IniFilename;
    std::error_code ec;
    const bool has_saved_ini =
      (ini_path != nullptr && ini_path[0] != '\0' && std::filesystem::exists(ini_path, ec));
    if (!has_split && !has_saved_ini) {
      g_reset_requested = true;
    }
  }

  if (g_reset_requested) {
    g_reset_requested = false;
    build_default_dock_layout(dockspace_id, host_size);
  }

  ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_PassthruCentralNode);
}

void Dockspace::end() {
  ImGui::End();
}

void Dockspace::reset_layout() noexcept {
  g_reset_requested = true;
}

void Dockspace::render_status_bar(double fps,
                                  double frame_ms,
                                  std::size_t entity_count,
                                  std::uint32_t warning_count,
                                  std::uint32_t error_count,
                                  const std::string& project_path) {
  const ImGuiIO& io = ImGui::GetIO();
  ImGui::SetNextWindowPos(ImVec2(0.0f, io.DisplaySize.y - k_status_bar_height));
  ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, k_status_bar_height));

  constexpr ImGuiWindowFlags k_flags =
    ImGuiWindowFlags_NoDecoration |
    ImGuiWindowFlags_NoMove |
    ImGuiWindowFlags_NoResize |
    ImGuiWindowFlags_NoScrollbar |
    ImGuiWindowFlags_NoScrollWithMouse |
    ImGuiWindowFlags_NoSavedSettings |
    ImGuiWindowFlags_NoDocking;

  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 3.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
  ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.071f, 0.071f, 0.075f, 1.0f));

  if (ImGui::Begin("##KanVerseStatusBar", nullptr, k_flags)) {
    ImFont* mono = Theme::get_mono_font();
    if (mono != nullptr) {
      ImGui::PushFont(mono);
    }

    ImGui::TextColored(ImVec4(0.42f, 0.82f, 0.56f, 1.0f),
                       "%.1f FPS (%.2f ms)",
                       fps,
                       frame_ms);
    ImGui::SameLine(0.0f, 16.0f);
    ImGui::TextColored(ImVec4(0.75f, 0.78f, 0.85f, 1.0f),
                       "Entities: %zu",
                       entity_count);
    ImGui::SameLine(0.0f, 16.0f);
    ImGui::TextColored(ImVec4(0.95f, 0.78f, 0.30f, 1.0f),
                       "Warn: %u",
                       warning_count);
    ImGui::SameLine(0.0f, 10.0f);
    ImGui::TextColored(ImVec4(0.92f, 0.35f, 0.35f, 1.0f),
                       "Err: %u",
                       error_count);
    ImGui::SameLine(0.0f, 24.0f);
    ImGui::TextColored(ImVec4(0.55f, 0.55f, 0.58f, 1.0f),
                       "%s",
                       project_path.c_str());

    if (mono != nullptr) {
      ImGui::PopFont();
    }
  }
  ImGui::End();

  ImGui::PopStyleColor();
  ImGui::PopStyleVar(2);
}

} // namespace KanVerse::UI
