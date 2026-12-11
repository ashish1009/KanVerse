/**
 * @file Theme.cpp
 * @brief Implementation of KanVerse::UI::Theme Obsidian DCC palette and fonts.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/UI/Theme.hpp>

#include <imgui.h>

#include <filesystem>

namespace KanVerse::UI {

namespace {

constexpr ImVec4 rgba_hex(unsigned int hex, float alpha = 1.0f) noexcept {
  return ImVec4(
    static_cast<float>((hex >> 16U) & 0xFFU) / 255.0f,
    static_cast<float>((hex >> 8U) & 0xFFU) / 255.0f,
    static_cast<float>(hex & 0xFFU) / 255.0f,
    alpha);
}

ImFont* g_ui_font{nullptr};
ImFont* g_bold_font{nullptr};
ImFont* g_mono_font{nullptr};
ImFont* g_header_font{nullptr};

} // namespace

void Theme::apply_obsidian_theme() noexcept {
  if (ImGui::GetCurrentContext() == nullptr) {
    return;
  }

  ImGuiStyle& style = ImGui::GetStyle();
  ImVec4* colors = style.Colors;

  const ImVec4 k_void = rgba_hex(0x121212);
  const ImVec4 k_panel = rgba_hex(0x1A1A1A);
  const ImVec4 k_surface = rgba_hex(0x242424);
  const ImVec4 k_surface_hover = rgba_hex(0x2D2D30);
  const ImVec4 k_surface_active = rgba_hex(0x36363B);
  const ImVec4 k_border = rgba_hex(0x2E2E2E);
  const ImVec4 k_accent = rgba_hex(0x3A82F6);
  const ImVec4 k_accent_hover = rgba_hex(0x5093FA);
  const ImVec4 k_text = rgba_hex(0xE5E5E5);
  const ImVec4 k_text_muted = rgba_hex(0x8C8C8C);

  colors[ImGuiCol_Text] = k_text;
  colors[ImGuiCol_TextDisabled] = k_text_muted;
  colors[ImGuiCol_WindowBg] = k_panel;
  colors[ImGuiCol_ChildBg] = k_void;
  colors[ImGuiCol_PopupBg] = k_panel;
  colors[ImGuiCol_Border] = k_border;
  colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

  colors[ImGuiCol_FrameBg] = k_surface;
  colors[ImGuiCol_FrameBgHovered] = k_surface_hover;
  colors[ImGuiCol_FrameBgActive] = k_surface_active;

  colors[ImGuiCol_TitleBg] = k_void;
  colors[ImGuiCol_TitleBgActive] = k_panel;
  colors[ImGuiCol_TitleBgCollapsed] = k_void;
  colors[ImGuiCol_MenuBarBg] = k_panel;
  colors[ImGuiCol_ScrollbarBg] = k_void;
  colors[ImGuiCol_ScrollbarGrab] = k_surface_hover;
  colors[ImGuiCol_ScrollbarGrabHovered] = k_surface_active;
  colors[ImGuiCol_ScrollbarGrabActive] = k_accent;

  colors[ImGuiCol_CheckMark] = k_accent;
  colors[ImGuiCol_SliderGrab] = k_accent;
  colors[ImGuiCol_SliderGrabActive] = k_accent_hover;

  colors[ImGuiCol_Button] = k_surface;
  colors[ImGuiCol_ButtonHovered] = k_surface_hover;
  colors[ImGuiCol_ButtonActive] = k_accent;

  colors[ImGuiCol_Header] = k_surface;
  colors[ImGuiCol_HeaderHovered] = k_surface_hover;
  colors[ImGuiCol_HeaderActive] = k_accent;

  colors[ImGuiCol_Separator] = k_border;
  colors[ImGuiCol_SeparatorHovered] = k_accent;
  colors[ImGuiCol_SeparatorActive] = k_accent_hover;

  colors[ImGuiCol_ResizeGrip] = rgba_hex(0x2E2E2E, 0.5f);
  colors[ImGuiCol_ResizeGripHovered] = k_accent;
  colors[ImGuiCol_ResizeGripActive] = k_accent_hover;

  colors[ImGuiCol_Tab] = k_void;
  colors[ImGuiCol_TabHovered] = k_surface_hover;
  colors[ImGuiCol_TabSelected] = k_surface;
  colors[ImGuiCol_TabSelectedOverline] = k_accent;
  colors[ImGuiCol_TabDimmed] = k_void;
  colors[ImGuiCol_TabDimmedSelected] = k_panel;

  colors[ImGuiCol_DockingPreview] = rgba_hex(0x3A82F6, 0.45f);
  colors[ImGuiCol_DockingEmptyBg] = k_void;

  // Tight DCC geometry
  style.WindowRounding = 0.0f;
  style.ChildRounding = 2.0f;
  style.FrameRounding = 3.0f;
  style.PopupRounding = 3.0f;
  style.ScrollbarRounding = 3.0f;
  style.GrabRounding = 2.0f;
  style.TabRounding = 3.0f;
  style.WindowBorderSize = 1.0f;
  style.ChildBorderSize = 1.0f;
  style.FrameBorderSize = 1.0f;
  style.TabBorderSize = 0.0f;
  style.WindowPadding = ImVec2(8.0f, 8.0f);
  style.FramePadding = ImVec2(6.0f, 4.0f);
  style.ItemSpacing = ImVec2(6.0f, 4.0f);
}

void Theme::load_fonts() {
  if (ImGui::GetCurrentContext() == nullptr) {
    return;
  }

  ImGuiIO& io = ImGui::GetIO();
  if (io.Fonts->Fonts.Size >= 4) {
    g_ui_font = io.Fonts->Fonts[0];
    g_bold_font = io.Fonts->Fonts[1];
    g_mono_font = io.Fonts->Fonts[2];
    g_header_font = io.Fonts->Fonts[3];
    return;
  }

  namespace fs = std::filesystem;
  const fs::path candidate_dirs[] = {
    fs::path("Assets/Fonts"),
    fs::path("Source/KanVerse_Kreator/Assets/Fonts")
  };

  for (const fs::path& dir : candidate_dirs) {
    const fs::path inter_reg = dir / "Inter-Regular.ttf";
    const fs::path opensans_reg = dir / "Opensans/Regular.ttf";
    const fs::path ui_path = fs::exists(inter_reg) ? inter_reg : opensans_reg;
    if (!fs::exists(ui_path)) {
      continue;
    }

    g_ui_font = io.Fonts->AddFontFromFileTTF(ui_path.c_str(), 15.0f);

    const fs::path bold_path = fs::exists(dir / "Inter-Bold.ttf")
      ? (dir / "Inter-Bold.ttf")
      : (dir / "Opensans/Bold.ttf");
    if (fs::exists(bold_path)) {
      g_bold_font = io.Fonts->AddFontFromFileTTF(bold_path.c_str(), 15.0f);
    }

    const fs::path mono_path = fs::exists(dir / "JetBrainsMono-Regular.ttf")
      ? (dir / "JetBrainsMono-Regular.ttf")
      : (dir / "HfMonorita/Regular.ttf");
    if (fs::exists(mono_path)) {
      g_mono_font = io.Fonts->AddFontFromFileTTF(mono_path.c_str(), 14.0f);
    }

    const fs::path header_path = dir / "Headers/Header.ttf";
    if (fs::exists(header_path)) {
      g_header_font = io.Fonts->AddFontFromFileTTF(header_path.c_str(), 22.0f);
    }

    KV_LOG_INFO("Theme: Loaded studio fonts from {}", dir.string());
    return;
  }

  if (io.Fonts->Fonts.Size > 0) {
    g_ui_font = io.Fonts->Fonts[0];
  }
}

ImFont* Theme::get_ui_font() noexcept {
  if (g_ui_font == nullptr && ImGui::GetCurrentContext() != nullptr &&
      ImGui::GetIO().Fonts->Fonts.Size > 0) {
    g_ui_font = ImGui::GetIO().Fonts->Fonts[0];
  }
  return g_ui_font;
}

ImFont* Theme::get_bold_font() noexcept {
  if (g_bold_font == nullptr && ImGui::GetCurrentContext() != nullptr &&
      ImGui::GetIO().Fonts->Fonts.Size > 1) {
    g_bold_font = ImGui::GetIO().Fonts->Fonts[1];
  }
  return g_bold_font;
}

ImFont* Theme::get_mono_font() noexcept {
  if (g_mono_font == nullptr && ImGui::GetCurrentContext() != nullptr &&
      ImGui::GetIO().Fonts->Fonts.Size > 2) {
    g_mono_font = ImGui::GetIO().Fonts->Fonts[2];
  }
  return g_mono_font;
}

ImFont* Theme::get_header_font() noexcept {
  if (g_header_font == nullptr && ImGui::GetCurrentContext() != nullptr &&
      ImGui::GetIO().Fonts->Fonts.Size > 3) {
    g_header_font = ImGui::GetIO().Fonts->Fonts[3];
  }
  return g_header_font;
}

} // namespace KanVerse::UI
