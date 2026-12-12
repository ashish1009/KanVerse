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

#include <algorithm>
#include <cstdio>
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
  const auto& palette = ThemeManager::Get().GetPalette();
  const ImGuiIO& io = ImGui::GetIO();
  const float bar_y = io.DisplaySize.y - k_status_bar_height;
  const float bar_w = io.DisplaySize.x;

  ImGui::SetNextWindowPos(ImVec2(0.0f, bar_y));
  ImGui::SetNextWindowSize(ImVec2(bar_w, k_status_bar_height));

  constexpr ImGuiWindowFlags k_flags =
    ImGuiWindowFlags_NoDecoration |
    ImGuiWindowFlags_NoMove |
    ImGuiWindowFlags_NoResize |
    ImGuiWindowFlags_NoScrollbar |
    ImGuiWindowFlags_NoScrollWithMouse |
    ImGuiWindowFlags_NoSavedSettings |
    ImGuiWindowFlags_NoDocking;

  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 2.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 1.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  ImGui::PushStyleColor(ImGuiCol_WindowBg, palette.bgWindow);

  if (ImGui::Begin("##KanVerseStatusBar", nullptr, k_flags)) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddLine(
      ImVec2(0.0f, bar_y),
      ImVec2(bar_w, bar_y),
      ImGui::ColorConvertFloat4ToU32(palette.borderSubtle),
      1.0f);

    ImFont* mono = Theme::get_mono_font();
    if (mono != nullptr) {
      ImGui::PushFont(mono);
    }
    ImGui::SetWindowFontScale(0.78f);

    char fps_buf[64]{};
    std::snprintf(fps_buf, sizeof(fps_buf), "%.1f FPS (%.2f ms)", fps, frame_ms);

    char ent_buf[48]{};
    std::snprintf(ent_buf, sizeof(ent_buf), "Entities: %zu", entity_count);

    char warn_buf[32]{};
    std::snprintf(warn_buf, sizeof(warn_buf), "Warn: %u", warning_count);

    char err_buf[32]{};
    std::snprintf(err_buf, sizeof(err_buf), "Err: %u", error_count);

    const char* dot_sep = "  \xE2\x80\xA2  ";
    const float sep_w = ImGui::CalcTextSize(dot_sep).x;
    const float fps_w = ImGui::CalcTextSize(fps_buf).x;
    const float ent_w = ImGui::CalcTextSize(ent_buf).x;
    const float warn_w = ImGui::CalcTextSize(warn_buf).x;
    const float err_w = ImGui::CalcTextSize(err_buf).x;
    const float center_w = ent_w + sep_w + warn_w + sep_w + err_w;
    const float right_w = ImGui::CalcTextSize(project_path.c_str()).x;

    const float text_y = std::max(1.0f, (k_status_bar_height - ImGui::GetFontSize()) * 0.5f);

    // Left: FPS & Frame Time
    ImGui::SetCursorPos(ImVec2(10.0f, text_y));
    ImGui::TextColored(palette.statusDot, "%s", fps_buf);
    const float left_end_x = 10.0f + fps_w;

    // Center: Entities • Warn • Err
    const float ideal_center_x = (bar_w - center_w) * 0.5f;
    const float center_x = std::max(left_end_x + 14.0f, ideal_center_x);
    if (center_x + center_w + 12.0f < bar_w - right_w - 10.0f) {
      ImGui::SetCursorPos(ImVec2(center_x, text_y));
      ImGui::TextColored(palette.textSecondary, "%s", ent_buf);
      ImGui::SameLine(0.0f, 0.0f);
      ImGui::SetCursorPosY(text_y);
      ImGui::TextColored(palette.textMuted, "%s", dot_sep);
      ImGui::SameLine(0.0f, 0.0f);
      ImGui::SetCursorPosY(text_y);
      ImGui::TextColored(warning_count > 0U ? palette.warning : palette.textSecondary, "%s", warn_buf);
      ImGui::SameLine(0.0f, 0.0f);
      ImGui::SetCursorPosY(text_y);
      ImGui::TextColored(palette.textMuted, "%s", dot_sep);
      ImGui::SameLine(0.0f, 0.0f);
      ImGui::SetCursorPosY(text_y);
      ImGui::TextColored(error_count > 0U ? palette.danger : palette.textMuted, "%s", err_buf);
    }

    // Right: Project & Mode label
    const float right_x = std::max(center_x + center_w + 14.0f, bar_w - right_w - 10.0f);
    if (right_x + 20.0f < bar_w) {
      ImGui::SetCursorPos(ImVec2(right_x, text_y));
      ImGui::TextColored(palette.textMuted, "%s", project_path.c_str());
    }

    ImGui::SetWindowFontScale(1.0f);
    if (mono != nullptr) {
      ImGui::PopFont();
    }
  }
  ImGui::End();

  ImGui::PopStyleColor();
  ImGui::PopStyleVar(4);
}

} // namespace KanVerse::UI
