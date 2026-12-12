/**
 * @file WelcomeScreen.cpp
 * @brief Implementation of KanVerse::Kreator::UI::WelcomeScreen.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "WelcomeScreen.hpp"

#include <KanVerse/Core/Application.hpp>
#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Platform/PlatformDialogs.hpp>
#include <KanVerse/UI/Theme.hpp>

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>

namespace KanVerse::Kreator::UI {

namespace {

[[nodiscard]] ImU32 to_u32(const ImVec4& col, float alpha_scale = 1.0f) noexcept {
  ImVec4 c = col;
  c.w = std::clamp(c.w * alpha_scale, 0.0f, 1.0f);
  return ImGui::ColorConvertFloat4ToU32(c);
}

[[nodiscard]] bool contains_case_insensitive(const std::string& haystack,
                                             const char* needle) {
  if (needle == nullptr || needle[0] == '\0') {
    return true;
  }
  const std::string needle_str{needle};
  auto it = std::search(
    haystack.begin(),
    haystack.end(),
    needle_str.begin(),
    needle_str.end(),
    [](char a, char b) {
      return std::tolower(static_cast<unsigned char>(a)) ==
             std::tolower(static_cast<unsigned char>(b));
    });
  return it != haystack.end();
}

[[nodiscard]] std::string truncate_path_with_ellipsis(const std::string& path,
                                                      float max_width) {
  if (max_width <= 12.0f) {
    return "...";
  }
  if (ImGui::CalcTextSize(path.c_str()).x <= max_width) {
    return path;
  }
  const char* ellipsis = "...";
  const float ellipsis_w = ImGui::CalcTextSize(ellipsis).x;
  std::size_t keep = path.size();
  while (keep > 0U) {
    const std::string candidate = std::string{ellipsis} + path.substr(path.size() - keep);
    if (ImGui::CalcTextSize(candidate.c_str()).x <= max_width ||
        ellipsis_w >= max_width) {
      return candidate;
    }
    --keep;
  }
  return ellipsis;
}

void draw_centered_text(const char* text,
                        const ImVec4& color,
                        ImFont* font = nullptr,
                        float font_scale = 1.0f) {
  if (font != nullptr) {
    ImGui::PushFont(font);
  }
  if (font_scale != 1.0f) {
    ImGui::SetWindowFontScale(font_scale);
  }
  const float avail = ImGui::GetContentRegionAvail().x;
  const float text_w = ImGui::CalcTextSize(text).x;
  if (text_w < avail) {
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail - text_w) * 0.5f);
  }
  ImGui::TextColored(color, "%s", text);
  if (font_scale != 1.0f) {
    ImGui::SetWindowFontScale(1.0f);
  }
  if (font != nullptr) {
    ImGui::PopFont();
  }
}

void draw_scifi_button_glow(ImDrawList* draw_list,
                            const ImVec2& bmin,
                            const ImVec2& bmax,
                            const ImVec4& glow_color,
                            float rounding) {
  draw_list->AddRect(
    ImVec2(bmin.x - 3.0f, bmin.y - 3.0f),
    ImVec2(bmax.x + 3.0f, bmax.y + 3.0f),
    to_u32(glow_color, 0.12f),
    rounding + 3.0f,
    0,
    2.5f);
  draw_list->AddRect(
    ImVec2(bmin.x - 1.5f, bmin.y - 1.5f),
    ImVec2(bmax.x + 1.5f, bmax.y + 1.5f),
    to_u32(glow_color, 0.26f),
    rounding + 1.5f,
    0,
    1.25f);
}

} // namespace

void WelcomeScreen::init(KanVerse::Renderer::Metal::MetalDevice& device,
                         ProjectSelectedCallback on_project_selected) {
  m_on_project_selected = std::move(on_project_selected);

  namespace fs = std::filesystem;
  const fs::path logo_candidates[] = {
    fs::path("Assets/Logo/IKan.png"),
    fs::path("Source/KanVerse_Kreator/Assets/Logo/IKan.png"),
    fs::path("/Users/ashish./IKanStorage/Code/Project/KanVerse_Game_BKP/"
             "KanVerse_App/KanVerse_Kreator/assets/logo/IKan.png")
  };
  for (const fs::path& candidate : logo_candidates) {
    if (fs::exists(candidate)) {
      m_logo_texture =
        KanVerse::Renderer::Texture2D::load_from_file(device, candidate.string());
      break;
    }
  }

  if (const char* home = std::getenv("HOME"); home != nullptr) {
    const fs::path default_dir = fs::path(home) / "Documents";
    std::snprintf(m_new_project_dir, sizeof(m_new_project_dir), "%s", default_dir.c_str());
  }

  refresh_recent_projects();
  KV_LOG_INFO("Displaying Studio Welcome Screen.");
}

void WelcomeScreen::refresh_recent_projects() {
  m_recent_projects = ProjectManager::load_recent_projects();
}

void WelcomeScreen::draw_glowing_emblem(const ImVec2& center, float icon_size) const {
  const auto& theme_mgr = KanVerse::UI::ThemeManager::Get();
  const auto& palette = theme_mgr.GetPalette();
  ImDrawList* draw_list = ImGui::GetWindowDrawList();
  const float time = static_cast<float>(ImGui::GetTime());

  if (palette.enableSciFiEffects) {
    const float pulse = 0.88f + 0.12f * std::sin(time * 2.2f);
    for (int i = 5; i >= 0; --i) {
      const float radius = (icon_size * 0.45f) + (static_cast<float>(i) * 10.0f * pulse);
      const float alpha = 0.032f + 0.024f * static_cast<float>(5 - i) * pulse;
      draw_list->AddCircleFilled(center, radius, to_u32(palette.accentGlow, alpha), 48);
    }

    const float outer_r = icon_size * 0.74f;
    const float inner_r = icon_size * 0.63f;
    const float rot_a = time * 0.65f;
    const float rot_b = -time * 0.45f;

    draw_list->PathArcTo(center, outer_r, rot_a, rot_a + 1.35f, 24);
    draw_list->PathStroke(to_u32(palette.borderAccent, 0.85f), 0, 1.5f);
    draw_list->PathArcTo(center, outer_r, rot_a + 3.14f, rot_a + 4.49f, 24);
    draw_list->PathStroke(to_u32(palette.borderAccent, 0.85f), 0, 1.5f);

    draw_list->PathArcTo(center, inner_r, rot_b, rot_b + 2.1f, 24);
    draw_list->PathStroke(to_u32(palette.accentGlow, 0.45f), 0, 1.0f);

    for (int t = 0; t < 8; ++t) {
      const float a = rot_a + static_cast<float>(t) * 0.785398f;
      const ImVec2 p0(center.x + std::cos(a) * (outer_r + 2.0f),
                      center.y + std::sin(a) * (outer_r + 2.0f));
      const ImVec2 p1(center.x + std::cos(a) * (outer_r + 6.0f),
                      center.y + std::sin(a) * (outer_r + 6.0f));
      draw_list->AddLine(p0, p1, to_u32(palette.accentGlow, 0.55f), 1.2f);
    }
  } else if (palette.glowIntensity > 0.05f) {
    const float breathe = 0.94f + 0.06f * std::sin(time * 1.1f);
    for (int i = 2; i >= 0; --i) {
      const float radius = (icon_size * 0.48f) + (static_cast<float>(i) * 9.5f * breathe);
      const float alpha = (0.04f + 0.025f * static_cast<float>(2 - i)) * palette.glowIntensity;
      draw_list->AddCircleFilled(center, radius, to_u32(palette.accentGlow, alpha), 40);
    }
  } else {
    draw_list->AddCircleFilled(
      ImVec2(center.x, center.y + 2.0f),
      icon_size * 0.54f,
      to_u32(palette.borderSubtle, 0.30f),
      40);
  }

  if (m_logo_texture != nullptr && m_logo_texture->get_native_texture() != nullptr) {
    const ImTextureID tex_id =
      reinterpret_cast<ImTextureID>(m_logo_texture->get_native_texture());

    if (palette.enableSciFiEffects) {
      const float scales[3]{1.18f, 1.10f, 1.04f};
      const float alphas[3]{0.08f, 0.13f, 0.18f};
      for (int i = 0; i < 3; ++i) {
        const float half = icon_size * 0.5f * scales[i];
        draw_list->AddImage(
          tex_id,
          ImVec2(center.x - half, center.y - half),
          ImVec2(center.x + half, center.y + half),
          ImVec2(0.0f, 0.0f),
          ImVec2(1.0f, 1.0f),
          to_u32(palette.accentGlow, alphas[i]));
      }
    } else if (palette.glowIntensity > 0.05f) {
      const float half = icon_size * 0.5f * 1.10f;
      draw_list->AddImage(
        tex_id,
        ImVec2(center.x - half, center.y - half),
        ImVec2(center.x + half, center.y + half),
        ImVec2(0.0f, 0.0f),
        ImVec2(1.0f, 1.0f),
        to_u32(palette.accentGlow, 0.08f));
    }

    // In StudioLight, tint the white emblem dark using palette.textPrimary.
    const ImU32 icon_tint = to_u32(palette.textPrimary);
    const float half = icon_size * 0.5f;
    draw_list->AddImage(
      tex_id,
      ImVec2(center.x - half, center.y - half),
      ImVec2(center.x + half, center.y + half),
      ImVec2(0.0f, 0.0f),
      ImVec2(1.0f, 1.0f),
      icon_tint);
  }
}

void WelcomeScreen::render() {
  auto& theme_mgr = KanVerse::UI::ThemeManager::Get();
  const auto& palette = theme_mgr.GetPalette();
  const ImGuiIO& io = ImGui::GetIO();

  constexpr float k_width = 820.0f;
  constexpr float k_height = 490.0f;
  constexpr float k_rounding = 12.0f;
  const float left_width = k_width * 0.41f;
  const float right_width = k_width - left_width - 1.0f;

  const ImVec2 card_pos(
    (io.DisplaySize.x - k_width) * 0.5f,
    (io.DisplaySize.y - k_height) * 0.5f);
  const ImVec2 card_max(card_pos.x + k_width, card_pos.y + k_height);

  if (palette.enableSciFiEffects) {
    ImDrawList* bg_draw = ImGui::GetBackgroundDrawList();
    bg_draw->Flags |= (ImDrawListFlags_AntiAliasedFill | ImDrawListFlags_AntiAliasedLines);
    bg_draw->AddRect(
      ImVec2(card_pos.x - 4.0f, card_pos.y - 4.0f),
      ImVec2(card_max.x + 4.0f, card_max.y + 4.0f),
      to_u32(palette.accentGlow, 0.08f),
      k_rounding + 4.0f,
      0,
      3.0f);
    bg_draw->AddRect(
      ImVec2(card_pos.x - 2.0f, card_pos.y - 2.0f),
      ImVec2(card_max.x + 2.0f, card_max.y + 2.0f),
      to_u32(palette.accentGlow, 0.16f),
      k_rounding + 2.0f,
      0,
      1.5f);
  }

  ImGui::SetNextWindowPos(card_pos, ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(k_width, k_height), ImGuiCond_Always);

  constexpr ImGuiWindowFlags k_flags =
    ImGuiWindowFlags_NoResize |
    ImGuiWindowFlags_NoMove |
    ImGuiWindowFlags_NoCollapse |
    ImGuiWindowFlags_NoDocking |
    ImGuiWindowFlags_NoTitleBar;

  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, k_rounding);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));

  if (ImGui::Begin("##StudioWelcomeScreen", nullptr, k_flags)) {
    ImDrawList* win_dl = ImGui::GetWindowDrawList();
    win_dl->Flags |= (ImDrawListFlags_AntiAliasedFill | ImDrawListFlags_AntiAliasedLines);

    // Drag the native OS window when clicking empty card background space.
    if (m_window != nullptr &&
        ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) &&
        !ImGui::IsAnyItemHovered() &&
        ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
      m_window->begin_native_drag();
    }

    // Smoothly rounded left/right card halves + 1px divider + 1px outer border.
    win_dl->AddRectFilled(
      card_pos,
      ImVec2(card_pos.x + left_width, card_max.y),
      to_u32(palette.bgCardLeft),
      k_rounding,
      ImDrawFlags_RoundCornersLeft);
    win_dl->AddRectFilled(
      ImVec2(card_pos.x + left_width + 1.0f, card_pos.y),
      card_max,
      to_u32(palette.bgCardRight),
      k_rounding,
      ImDrawFlags_RoundCornersRight);
    win_dl->AddLine(
      ImVec2(card_pos.x + left_width, card_pos.y + 1.0f),
      ImVec2(card_pos.x + left_width, card_max.y - 1.0f),
      to_u32(palette.divider),
      1.0f);
    {
      const bool is_light =
        (theme_mgr.GetPreset() == KanVerse::UI::ThemePreset::StudioLight);
      const ImU32 shadow_near = to_u32(
        is_light ? palette.textPrimary : palette.bgWindow,
        is_light ? 0.08f : 0.48f);
      const ImU32 shadow_far = to_u32(palette.bgCardRight, 0.0f);
      win_dl->AddRectFilledMultiColor(
        ImVec2(card_pos.x + left_width + 1.0f, card_pos.y + 2.0f),
        ImVec2(card_pos.x + left_width + 9.0f, card_max.y - 2.0f),
        shadow_near,
        shadow_far,
        shadow_far,
        shadow_near);
    }
    win_dl->AddRect(
      card_pos,
      card_max,
      to_u32(palette.borderAccent),
      k_rounding,
      0,
      1.0f);

    // Left Column (~41%): Brand Emblem, Actions, Startup Toggle & Theme Switcher
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(28.0f, 28.0f));
    if (ImGui::BeginChild("##WelcomeLeftCol", ImVec2(left_width, k_height), false)) {
      const float icon_size = 80.0f;
      const ImVec2 win_pos = ImGui::GetWindowPos();
      const ImVec2 emblem_center(
        win_pos.x + (left_width * 0.5f),
        win_pos.y + 92.0f);
      draw_glowing_emblem(emblem_center, icon_size);
      ImGui::Dummy(ImVec2(0.0f, 132.0f));

      draw_centered_text(
        "KanVerse Kreator",
        palette.textPrimary,
        KanVerse::UI::Theme::get_header_font(),
        1.0f);
      ImGui::Dummy(ImVec2(0.0f, 2.0f));
      draw_centered_text(
        "v0.1.0-alpha \xE2\x80\xA2 Apple Metal C++23",
        palette.textMuted,
        KanVerse::UI::Theme::get_ui_font(),
        0.78f);

      ImGui::Dummy(ImVec2(0.0f, 28.0f));

      const float btn_inset = 16.0f;
      const float btn_width = std::max(140.0f, ImGui::GetContentRegionAvail().x - (btn_inset * 2.0f));
      const float btn_rounding = 7.0f;

      // Primary CTA: Create New Kreator Project
      ImGui::SetCursorPosX(ImGui::GetCursorPosX() + btn_inset);
      ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, btn_rounding);
      ImGui::PushStyleColor(ImGuiCol_Button, palette.accentPrimary);
      ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.accentPrimaryHover);
      ImGui::PushStyleColor(ImGuiCol_ButtonActive, palette.accentPrimaryActive);
      ImGui::PushStyleColor(ImGuiCol_Text, palette.textOnAccent);
      if (ImGui::Button("Create New Kreator Project", ImVec2(btn_width, 38.0f))) {
        m_show_new_project_wizard = true;
      }
      if (palette.enableSciFiEffects) {
        draw_scifi_button_glow(
          ImGui::GetWindowDrawList(),
          ImGui::GetItemRectMin(),
          ImGui::GetItemRectMax(),
          palette.accentGlow,
          btn_rounding);
      }
      ImGui::PopStyleColor(4);

      ImGui::Dummy(ImVec2(0.0f, 10.0f));

      // Secondary CTA: Open an existing Kreator Project
      ImGui::SetCursorPosX(ImGui::GetCursorPosX() + btn_inset);
      ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
      ImGui::PushStyleColor(ImGuiCol_Button, palette.bgElevated);
      ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.bgHover);
      ImGui::PushStyleColor(ImGuiCol_ButtonActive, palette.bgActive);
      ImGui::PushStyleColor(ImGuiCol_Border, palette.borderAccent);
      ImGui::PushStyleColor(ImGuiCol_Text, palette.textPrimary);
      if (ImGui::Button("Open an existing Kreator Project", ImVec2(btn_width, 38.0f))) {
        const std::string chosen =
          KanVerse::Platform::PlatformDialogs::open_file_dialog("kanproj");
        if (!chosen.empty()) {
          if (auto opened = ProjectManager::open_project(chosen)) {
            if (m_on_project_selected) {
              m_on_project_selected(*opened);
            }
          }
        }
      }
      if (palette.enableSciFiEffects) {
        draw_scifi_button_glow(
          ImGui::GetWindowDrawList(),
          ImGui::GetItemRectMin(),
          ImGui::GetItemRectMax(),
          palette.accentGlow,
          btn_rounding);
      }
      ImGui::PopStyleColor(5);
      ImGui::PopStyleVar(2);

      // Bottom-pinned footer: Show on startup + ThemePreset dropdown (subtle scale)
      const float bottom_y = k_height - 46.0f;
      if (ImGui::GetCursorPosY() < bottom_y) {
        ImGui::SetCursorPosY(bottom_y);
      }

      ImGui::SetWindowFontScale(0.85f);
      ImGui::SetCursorPosX(ImGui::GetCursorPosX() + btn_inset);
      ImGui::Checkbox("Show on startup", &m_show_on_startup);
      ImGui::SameLine();
      const float combo_w = 118.0f;
      ImGui::SetCursorPosX(left_width - 28.0f - btn_inset - combo_w);
      ImGui::SetNextItemWidth(combo_w);
      const auto active_preset = theme_mgr.GetPreset();
      const std::string_view active_label =
        KanVerse::UI::ThemeManager::GetPresetDisplayName(active_preset);
      if (ImGui::BeginCombo("##ThemePresetCombo", active_label.data())) {
        constexpr KanVerse::UI::ThemePreset k_presets[]{
          KanVerse::UI::ThemePreset::SciFiNeon,
          KanVerse::UI::ThemePreset::ObsidianAmber,
          KanVerse::UI::ThemePreset::StudioLight
        };
        for (const auto preset : k_presets) {
          const bool selected = (preset == active_preset);
          const auto label = KanVerse::UI::ThemeManager::GetPresetDisplayName(preset);
          if (ImGui::Selectable(label.data(), selected)) {
            theme_mgr.SetPreset(preset);
          }
          if (selected) {
            ImGui::SetItemDefaultFocus();
          }
        }
        ImGui::EndCombo();
      }
      ImGui::SetWindowFontScale(1.0f);
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    ImGui::SameLine(0.0f, 1.0f);

    // Right Column (~59%): Recent Projects or New Project Wizard
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(28.0f, 26.0f));
    if (ImGui::BeginChild("##WelcomeRightCol", ImVec2(right_width, k_height), false)) {
      // Subtle top-right close button since native traffic lights are hidden.
      {
        const ImVec2 win_p = ImGui::GetWindowPos();
        const float close_x = win_p.x + right_width - 30.0f;
        const float close_y = win_p.y + 10.0f;
        const ImVec2 saved_cursor = ImGui::GetCursorScreenPos();
        ImGui::SetCursorScreenPos(ImVec2(close_x, close_y));
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.bgHover);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, palette.bgActive);
        ImGui::PushStyleColor(ImGuiCol_Text, palette.textMuted);
        if (ImGui::SmallButton("x##CloseWelcome")) {
          KanVerse::Core::Application::get().close();
        }
        ImGui::PopStyleColor(4);
        ImGui::SetCursorScreenPos(saved_cursor);
      }
      if (!m_show_new_project_wizard) {
        draw_centered_text(
          "Recent Projects",
          palette.textPrimary,
          KanVerse::UI::Theme::get_bold_font(),
          1.65f);
        ImGui::Dummy(ImVec2(0.0f, 14.0f));

        const float right_avail_w = ImGui::GetContentRegionAvail().x;
        const float search_w = std::max(180.0f, right_avail_w * 0.70f);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (right_avail_w - search_w) * 0.5f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 15.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(14.0f, 7.0f));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, palette.bgInput);
        ImGui::PushStyleColor(ImGuiCol_Border, palette.borderAccent);
        ImGui::SetNextItemWidth(search_w);
        ImGui::InputTextWithHint("##SearchProjects", "Search recent projects...",
                                 m_search_buffer, sizeof(m_search_buffer));
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(3);
        ImGui::Dummy(ImVec2(0.0f, 12.0f));

        if (ImGui::BeginChild("##RecentScrollList", ImVec2(0.0f, 0.0f), false)) {
          std::string remove_path;
          for (std::size_t i = 0; i < m_recent_projects.size(); ++i) {
            const ProjectMetadata& proj = m_recent_projects[i];
            if (!contains_case_insensitive(proj.name, m_search_buffer) &&
                !contains_case_insensitive(proj.path, m_search_buffer)) {
              continue;
            }

            ImGui::PushID(static_cast<int>(i));
            const float row_width = ImGui::GetContentRegionAvail().x;
            const ImVec2 row_pos = ImGui::GetCursorScreenPos();
            constexpr float k_row_height = 56.0f;

            ImGui::InvisibleButton("##OpenRecentCard", ImVec2(row_width, k_row_height));
            const bool row_hovered = ImGui::IsItemHovered();
            const bool row_clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);

            ImDrawList* dl = ImGui::GetWindowDrawList();
            const ImVec2 row_max(row_pos.x + row_width, row_pos.y + k_row_height);
            dl->AddRectFilled(
              row_pos,
              row_max,
              to_u32(row_hovered ? palette.bgHover : palette.bgElevated),
              8.0f);
            dl->AddRect(
              row_pos,
              row_max,
              to_u32(row_hovered ? palette.borderAccent : palette.borderSubtle),
              8.0f,
              0,
              1.0f);

            // Status dot
            dl->AddCircleFilled(
              ImVec2(row_pos.x + 16.0f, row_pos.y + 19.0f),
              4.0f,
              to_u32(palette.statusDot));

            // Bold project name
            if (ImFont* bold = KanVerse::UI::Theme::get_bold_font()) {
              dl->AddText(bold, ImGui::GetFontSize(),
                          ImVec2(row_pos.x + 28.0f, row_pos.y + 11.0f),
                          to_u32(palette.textPrimary),
                          proj.name.c_str());
            } else {
              dl->AddText(ImVec2(row_pos.x + 28.0f, row_pos.y + 11.0f),
                          to_u32(palette.textPrimary),
                          proj.name.c_str());
            }

            // Right-aligned timestamp (reserve space for hover remove x button)
            const float date_w = ImGui::CalcTextSize(proj.last_opened.c_str()).x;
            const float date_x = row_max.x - date_w - (row_hovered ? 34.0f : 14.0f);
            dl->AddText(
              ImVec2(date_x, row_pos.y + 11.0f),
              to_u32(palette.textMuted),
              proj.last_opened.c_str());

            // Ellipsis-truncated path
            const float path_max_w = std::max(40.0f, row_width - 44.0f);
            const std::string truncated =
              truncate_path_with_ellipsis(proj.path, path_max_w);
            dl->AddText(
              ImVec2(row_pos.x + 28.0f, row_pos.y + 32.0f),
              to_u32(palette.textMuted),
              truncated.c_str());

            // Right-click context menu on recent project card
            if (ImGui::BeginPopupContextItem("RecentProjectContext")) {
              if (ImGui::MenuItem("Remove from list")) {
                remove_path = proj.path;
              }
              if (ImGui::MenuItem("Show in Finder")) {
                if (m_on_reveal_in_finder) {
                  m_on_reveal_in_finder(std::filesystem::path{proj.path});
                } else {
                  KV_LOG_INFO("Project path: {}", proj.path);
                }
              }
              if (ImGui::MenuItem("Copy Path")) {
                ImGui::SetClipboardText(proj.path.c_str());
              }
              ImGui::EndPopup();
            }

            // Hover-only quick remove button
            bool remove_clicked = false;
            if (row_hovered) {
              const ImVec2 x_pos(row_max.x - 24.0f, row_pos.y + 9.0f);
              ImGui::SetCursorScreenPos(x_pos);
              ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
              ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.bgActive);
              ImGui::PushStyleColor(ImGuiCol_Text, palette.textMuted);
              if (ImGui::SmallButton("x##RemoveProj")) {
                remove_path = proj.path;
                remove_clicked = true;
              }
              ImGui::PopStyleColor(3);
            }

            if (row_clicked && !remove_clicked) {
              if (auto opened = ProjectManager::open_project(proj.path)) {
                if (m_on_project_selected) {
                  m_on_project_selected(*opened);
                }
              } else {
                remove_path = proj.path;
              }
            }

            ImGui::Dummy(ImVec2(0.0f, 6.0f));
            ImGui::PopID();
          }

          if (!remove_path.empty()) {
            ProjectManager::remove_recent_project(remove_path);
            refresh_recent_projects();
          }
        }
        ImGui::EndChild();
      } else {
        draw_centered_text(
          "New Kreator Project",
          palette.textPrimary,
          KanVerse::UI::Theme::get_bold_font(),
          1.22f);
        ImGui::Dummy(ImVec2(0.0f, 8.0f));
        ImGui::Separator();
        ImGui::Dummy(ImVec2(0.0f, 10.0f));

        ImGui::TextColored(palette.textSecondary, "Project Name");
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputText("##ProjName", m_new_project_name, sizeof(m_new_project_name));
        ImGui::Dummy(ImVec2(0.0f, 8.0f));

        ImGui::TextColored(palette.textSecondary, "Location");
        ImGui::SetNextItemWidth(-90.0f);
        ImGui::InputText("##ProjDir", m_new_project_dir, sizeof(m_new_project_dir));
        ImGui::SameLine();
        if (ImGui::Button("Browse...", ImVec2(82.0f, 0.0f))) {
          const std::string folder =
            KanVerse::Platform::PlatformDialogs::open_folder_dialog("Select Project Folder");
          if (!folder.empty()) {
            std::snprintf(m_new_project_dir, sizeof(m_new_project_dir), "%s", folder.c_str());
          }
        }
        ImGui::Dummy(ImVec2(0.0f, 8.0f));

        ImGui::TextColored(palette.textSecondary, "Template");
        ImGui::RadioButton("Empty 3D", &m_selected_template, 0);
        ImGui::SameLine();
        ImGui::RadioButton("Physics Playground", &m_selected_template, 1);

        ImGui::Dummy(ImVec2(0.0f, 12.0f));
        ImGui::Separator();
        ImGui::Dummy(ImVec2(0.0f, 12.0f));

        ImGui::PushStyleColor(ImGuiCol_Button, palette.accentPrimary);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.accentPrimaryHover);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, palette.accentPrimaryActive);
        ImGui::PushStyleColor(ImGuiCol_Text, palette.textOnAccent);
        if (ImGui::Button("Create", ImVec2(124.0f, 36.0f))) {
          const ProjectTemplate tmpl = (m_selected_template == 1)
            ? ProjectTemplate::PhysicsPlayground
            : ProjectTemplate::Empty3D;
          if (auto created = ProjectManager::create_project(
                m_new_project_name,
                std::filesystem::path(m_new_project_dir),
                tmpl)) {
            refresh_recent_projects();
            m_show_new_project_wizard = false;
            if (m_on_project_selected) {
              m_on_project_selected(*created);
            }
          }
        }
        ImGui::PopStyleColor(4);

        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(104.0f, 36.0f))) {
          m_show_new_project_wizard = false;
        }
      }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
  }
  ImGui::End();

  ImGui::PopStyleColor(1);
  ImGui::PopStyleVar(3);
}

} // namespace KanVerse::Kreator::UI
