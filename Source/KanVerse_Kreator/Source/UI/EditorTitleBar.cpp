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

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>

namespace KanVerse::Kreator::UI {

namespace {

[[nodiscard]] ImU32 to_u32(const ImVec4& col, float alpha_scale = 1.0f) noexcept {
  ImVec4 c = col;
  c.w = std::clamp(c.w * alpha_scale, 0.0f, 1.0f);
  return ImGui::ColorConvertFloat4ToU32(c);
}

void draw_glowing_title_icon(ImDrawList* dl,
                             const ImVec2& center,
                             float size,
                             void* tex_ptr,
                             const KanVerse::UI::ThemePalette& palette) {
  const float time = static_cast<float>(ImGui::GetTime());

  if (palette.enableSciFiEffects) {
    const float pulse = 0.88f + 0.12f * std::sin(time * 2.4f);
    for (int i = 2; i >= 0; --i) {
      const float r = (size * 0.42f) + (static_cast<float>(i) * 4.0f * pulse);
      const float a = 0.06f + 0.04f * static_cast<float>(2 - i) * pulse;
      dl->AddCircleFilled(center, r, to_u32(palette.accentGlow, a), 24);
    }
  } else if (palette.glowIntensity > 0.05f) {
    dl->AddCircleFilled(center, size * 0.56f, to_u32(palette.accentGlow, 0.10f), 24);
  }

  if (tex_ptr != nullptr) {
    const ImTextureID tex_id = reinterpret_cast<ImTextureID>(tex_ptr);
    if (palette.enableSciFiEffects) {
      const float halo_half = size * 0.5f * 1.16f;
      dl->AddImage(
        tex_id,
        ImVec2(center.x - halo_half, center.y - halo_half),
        ImVec2(center.x + halo_half, center.y + halo_half),
        ImVec2(0.0f, 0.0f),
        ImVec2(1.0f, 1.0f),
        to_u32(palette.accentGlow, 0.18f));
    } else if (palette.glowIntensity > 0.05f) {
      const float halo_half = size * 0.5f * 1.10f;
      dl->AddImage(
        tex_id,
        ImVec2(center.x - halo_half, center.y - halo_half),
        ImVec2(center.x + halo_half, center.y + halo_half),
        ImVec2(0.0f, 0.0f),
        ImVec2(1.0f, 1.0f),
        to_u32(palette.accentGlow, 0.10f));
    }

    const float half = size * 0.5f;
    dl->AddImage(
      tex_id,
      ImVec2(center.x - half, center.y - half),
      ImVec2(center.x + half, center.y + half),
      ImVec2(0.0f, 0.0f),
      ImVec2(1.0f, 1.0f),
      to_u32(palette.textPrimary));
  }
}

} // namespace

void EditorTitleBar::init(KanVerse::Platform::IWindow* window,
                          KanVerse::Renderer::Metal::MetalDevice* device) noexcept {
  m_window = window;
  if (m_window != nullptr) {
    m_window->set_traffic_lights_visible(false);
  }

  if (device != nullptr && KanVerse::UI::IconAtlas::get_logo_texture_id() == nullptr) {
    namespace fs = std::filesystem;
    const fs::path candidates[] = {
      fs::path("Assets/Logo/IKan.png"),
      fs::path("Source/KanVerse_Kreator/Assets/Logo/IKan.png"),
      fs::path("/Users/ashish./IKanStorage/Code/Project/KanVerse_Game_BKP/"
               "KanVerse_App/KanVerse_Kreator/assets/logo/IKan.png")
    };
    for (const fs::path& p : candidates) {
      if (fs::exists(p)) {
        m_logo_texture = KanVerse::Renderer::Texture2D::load_from_file(*device, p.string());
        break;
      }
    }
  }

  KV_LOG_INFO("EditorTitleBar initialized (height: {}px)", static_cast<int>(k_title_bar_height));
}

void EditorTitleBar::render(const std::string& project_name,
                            const std::string& scene_name,
                            bool is_dirty,
                            double fps,
                            KanVerse::Kreator::CommandHistory* command_history) {
  (void)fps;
  auto& theme_mgr = KanVerse::UI::ThemeManager::Get();
  const auto& palette = theme_mgr.GetPalette();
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

  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 7.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6.0f, 4.0f));
  ImGui::PushStyleColor(ImGuiCol_WindowBg, palette.bgElevated);
  ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.bgHover);
  ImGui::PushStyleColor(ImGuiCol_ButtonActive, palette.bgActive);
  ImGui::PushStyleColor(ImGuiCol_Text, palette.textPrimary);

  if (ImGui::Begin("##EditorTitleBar", nullptr, k_flags)) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->Flags |= (ImDrawListFlags_AntiAliasedFill | ImDrawListFlags_AntiAliasedLines);

    // Bottom 1px hairline + faint SciFiNeon accent glow line.
    const float bar_w = io.DisplaySize.x;
    dl->AddLine(
      ImVec2(0.0f, k_title_bar_height - 1.0f),
      ImVec2(bar_w, k_title_bar_height - 1.0f),
      to_u32(palette.borderSubtle),
      1.0f);
    if (palette.enableSciFiEffects) {
      dl->AddLine(
        ImVec2(0.0f, k_title_bar_height - 1.0f),
        ImVec2(bar_w, k_title_bar_height - 1.0f),
        to_u32(palette.accentGlow, 0.35f),
        1.0f);
    }

    // 1. Left Section: Glowing theme-synced IKan.png icon + Menu Bar.
    void* logo_ptr = KanVerse::UI::IconAtlas::get_logo_texture_id();
    if (logo_ptr == nullptr && m_logo_texture != nullptr) {
      logo_ptr = m_logo_texture->get_native_texture();
    }

    constexpr float k_icon_box = 26.0f;
    const ImVec2 icon_pos = ImGui::GetCursorScreenPos();
    if (ImGui::InvisibleButton("##TitleIconBtn", ImVec2(k_icon_box, k_icon_box))) {
      ImGui::OpenPopup("##AboutThemePopup");
    }
    draw_glowing_title_icon(
      dl,
      ImVec2(icon_pos.x + (k_icon_box * 0.5f), icon_pos.y + (k_icon_box * 0.5f)),
      22.0f,
      logo_ptr,
      palette);

    if (ImGui::BeginPopup("##AboutThemePopup")) {
      ImGui::TextColored(palette.textPrimary, "KanVerse Kreator");
      ImGui::TextColored(palette.textMuted, "Apple Metal C++23 Studio");
      ImGui::Separator();
      ImGui::TextColored(palette.textSecondary, "Theme");
      constexpr KanVerse::UI::ThemePreset k_presets[]{
        KanVerse::UI::ThemePreset::SciFiNeon,
        KanVerse::UI::ThemePreset::ObsidianAmber,
        KanVerse::UI::ThemePreset::StudioLight
      };
      for (const auto preset : k_presets) {
        const bool selected = (theme_mgr.GetPreset() == preset);
        const auto name = KanVerse::UI::ThemeManager::GetPresetDisplayName(preset);
        if (ImGui::MenuItem(name.data(), nullptr, selected)) {
          theme_mgr.SetPreset(preset);
        }
      }
      ImGui::EndPopup();
    }

    ImGui::SameLine(0.0f, 8.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6.0f, 4.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
    ImGui::SetWindowFontScale(0.88f);

    auto draw_menu_button = [](const char* label, const char* popup_id) {
      if (ImGui::Button(label, ImVec2(0.0f, 24.0f))) {
        ImGui::OpenPopup(popup_id);
      }
      ImGui::SameLine(0.0f, 2.0f);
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
      ImGui::Separator();
      if (ImGui::MenuItem("Create Empty Entity")) {
        m_create_entity_kind = 0;
      }
      if (ImGui::BeginMenu("3D Object")) {
        if (ImGui::MenuItem("Cube")) { m_create_entity_kind = 1; }
        if (ImGui::MenuItem("Sphere")) { m_create_entity_kind = 2; }
        if (ImGui::MenuItem("Plane")) { m_create_entity_kind = 3; }
        if (ImGui::MenuItem("Cylinder")) { m_create_entity_kind = 4; }
        if (ImGui::MenuItem("Torus")) { m_create_entity_kind = 5; }
        ImGui::EndMenu();
      }
      if (ImGui::BeginMenu("Light")) {
        if (ImGui::MenuItem("Directional Light")) { m_create_entity_kind = 6; }
        if (ImGui::MenuItem("Point Light")) { m_create_entity_kind = 7; }
        ImGui::EndMenu();
      }
      if (ImGui::MenuItem("Camera")) {
        m_create_entity_kind = 8;
      }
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
      ImGui::TextColored(palette.textPrimary, "KanVerse Engine Studio");
      ImGui::EndPopup();
    }

    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleVar(3);

    const float left_end_x = ImGui::GetCursorScreenPos().x + 8.0f;

    // 2. Right Section: Custom [- [] x] window controls aligned to the far right edge.
    constexpr float k_win_btn_w = 34.0f;
    constexpr float k_win_btn_h = 26.0f;
    const float right_cluster_w = (k_win_btn_w * 3.0f) + 8.0f;
    const float right_start_x = std::max(left_end_x + 12.0f, bar_w - right_cluster_w);

    // 3. Center Section: Glowing Project & Scene Pill.
    const std::string proj_part = project_name + ".kanproj";
    const std::string scene_part =
      std::string{"["} + scene_name + (is_dirty ? " *" : "") + "]";
    const char* brand_part = "KanVerse Kreator";
    const char* sep_part = "  |  ";

    const float brand_w = ImGui::CalcTextSize(brand_part).x;
    const float sep_w = ImGui::CalcTextSize(sep_part).x;
    const float proj_w = ImGui::CalcTextSize(proj_part.c_str()).x;
    const float scene_w = ImGui::CalcTextSize(scene_part.c_str()).x;
    const float pill_text_w = brand_w + sep_w + proj_w + 8.0f + scene_w;
    const float pill_w = pill_text_w + 28.0f;
    constexpr float k_center_pill_h = 26.0f;
    const float pill_y = (k_title_bar_height - k_center_pill_h) * 0.5f;

    const float available_center = right_start_x - left_end_x;
    if (available_center >= pill_w + 16.0f) {
      const float ideal_x = (bar_w - pill_w) * 0.5f;
      const float pill_x = std::clamp(ideal_x, left_end_x + 8.0f, right_start_x - pill_w - 8.0f);
      const ImVec2 pmin(pill_x, pill_y);
      const ImVec2 pmax(pill_x + pill_w, pill_y + k_center_pill_h);

      if (palette.enableSciFiEffects) {
        dl->AddRect(
          ImVec2(pmin.x - 3.0f, pmin.y - 3.0f),
          ImVec2(pmax.x + 3.0f, pmax.y + 3.0f),
          to_u32(palette.accentGlow, 0.10f),
          8.5f,
          0,
          2.0f);
        dl->AddRect(
          ImVec2(pmin.x - 1.5f, pmin.y - 1.5f),
          ImVec2(pmax.x + 1.5f, pmax.y + 1.5f),
          to_u32(palette.accentGlow, 0.22f),
          7.0f,
          0,
          1.2f);
      }

      dl->AddRectFilled(pmin, pmax, to_u32(palette.bgInput), 6.0f);
      dl->AddRect(pmin, pmax, to_u32(palette.borderAccent), 6.0f, 0, 1.0f);

      const float text_y = pill_y + (k_center_pill_h - ImGui::GetFontSize()) * 0.5f;
      float tx = pill_x + 14.0f;
      dl->AddText(ImVec2(tx, text_y), to_u32(palette.textMuted), brand_part);
      tx += brand_w;
      dl->AddText(ImVec2(tx, text_y), to_u32(palette.divider), sep_part);
      tx += sep_w;
      dl->AddText(
        ImVec2(tx, text_y),
        to_u32(palette.enableSciFiEffects ? palette.accentPrimaryHover : palette.accentPrimary),
        proj_part.c_str());
      tx += proj_w + 8.0f;
      dl->AddText(
        ImVec2(tx, text_y),
        to_u32(is_dirty ? palette.warning : palette.textPrimary),
        scene_part.c_str());
    }

    // Draw Custom Window Controls on the far right
    float rx = right_start_x;

    // Custom Vector Window Controls: Minimize (—), Maximize/Restore (□), Close (×)
    const float btn_top = (k_title_bar_height - k_win_btn_h) * 0.5f;
    auto draw_win_btn = [&](const char* id, int kind) {
      ImGui::SetCursorScreenPos(ImVec2(rx, btn_top));
      const bool clicked = ImGui::InvisibleButton(id, ImVec2(k_win_btn_w, k_win_btn_h));
      const bool hovered = ImGui::IsItemHovered();
      const ImVec2 bmin = ImGui::GetItemRectMin();
      const ImVec2 bmax = ImGui::GetItemRectMax();
      const ImVec2 c((bmin.x + bmax.x) * 0.5f, (bmin.y + bmax.y) * 0.5f);

      if (hovered) {
        const ImU32 hover_bg = to_u32(kind == 2 ? palette.danger : palette.bgHover);
        dl->AddRectFilled(bmin, bmax, hover_bg, 5.0f);
      }

      const ImU32 glyph_col = to_u32(
        (hovered && kind == 2) ? palette.textOnAccent : palette.textSecondary);
      if (kind == 0) {
        // Minimize (—)
        dl->AddLine(ImVec2(c.x - 5.0f, c.y), ImVec2(c.x + 5.0f, c.y), glyph_col, 1.4f);
      } else if (kind == 1) {
        // Maximize / Restore (□)
        dl->AddRect(
          ImVec2(c.x - 4.5f, c.y - 4.5f),
          ImVec2(c.x + 4.5f, c.y + 4.5f),
          glyph_col,
          1.0f,
          0,
          1.3f);
      } else {
        // Close (×)
        dl->AddLine(
          ImVec2(c.x - 4.5f, c.y - 4.5f),
          ImVec2(c.x + 4.5f, c.y + 4.5f),
          glyph_col,
          1.4f);
        dl->AddLine(
          ImVec2(c.x - 4.5f, c.y + 4.5f),
          ImVec2(c.x + 4.5f, c.y - 4.5f),
          glyph_col,
          1.4f);
      }

      rx += k_win_btn_w;
      return clicked;
    };

    if (draw_win_btn("##WinMinBtn", 0) && m_window != nullptr) {
      m_window->minimize();
    }
    if (draw_win_btn("##WinMaxBtn", 1) && m_window != nullptr) {
      m_window->set_maximized(!m_window->is_maximized());
    }
    if (draw_win_btn("##WinCloseBtn", 2)) {
      KanVerse::Core::Application::get().close();
    }

    // Native window drag & double-click maximize on empty title bar space.
    if (m_window != nullptr &&
        ImGui::IsWindowHovered() &&
        !ImGui::IsAnyItemHovered()) {
      if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        m_window->set_maximized(!m_window->is_maximized());
      } else if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        m_window->begin_native_drag();
      }
    }
  }
  ImGui::End();

  ImGui::PopStyleColor(5);
  ImGui::PopStyleVar(4);
}

} // namespace KanVerse::Kreator::UI
