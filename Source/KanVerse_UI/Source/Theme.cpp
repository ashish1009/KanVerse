/**
 * @file Theme.cpp
 * @brief Implementation of ThemeManager 3-theme palette system and studio fonts.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/UI/Theme.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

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
bool g_state_loaded{false};

[[nodiscard]] std::filesystem::path get_editor_state_ini_path() {
  if (const char* home = std::getenv("HOME"); home != nullptr && home[0] != '\0') {
    return std::filesystem::path{home} / "Library/Application Support/KanVerse/editor_state.ini";
  }
  return std::filesystem::path{"Config/editor_state.ini"};
}

[[nodiscard]] std::string trim_ws(std::string_view sv) {
  while (!sv.empty() && (sv.front() == ' ' || sv.front() == '\t' || sv.front() == '\r')) {
    sv.remove_prefix(1);
  }
  while (!sv.empty() && (sv.back() == ' ' || sv.back() == '\t' || sv.back() == '\r')) {
    sv.remove_suffix(1);
  }
  return std::string{sv};
}

} // namespace

ThemeManager& ThemeManager::Get() noexcept {
  static ThemeManager instance;
  return instance;
}

ThemeManager::ThemeManager() {
  m_palette = BuildPalette(m_preset);
}

ThemePalette ThemeManager::BuildPalette(ThemePreset preset) noexcept {
  ThemePalette p{};
  switch (preset) {
    case ThemePreset::SciFiNeon: {
      p.bgWindow = rgba_hex(0x060A0F);
      p.bgCard = rgba_hex(0x080D14);
      p.bgCardLeft = rgba_hex(0x091019);
      p.bgCardRight = rgba_hex(0x070C12);
      p.bgElevated = rgba_hex(0x0E1722);
      p.bgInput = rgba_hex(0x0B121B);
      p.bgHover = rgba_hex(0x112233);
      p.bgActive = rgba_hex(0x163147);

      p.borderSubtle = rgba_hex(0x0E4B63, 0.70f);
      p.borderAccent = rgba_hex(0x1BA1C4, 0.90f);
      p.divider = rgba_hex(0x0E4B63, 0.65f);

      p.textPrimary = rgba_hex(0xF0F6FC);
      p.textSecondary = rgba_hex(0xB4C6D8);
      p.textMuted = rgba_hex(0x6E859C);
      p.textOnAccent = rgba_hex(0xFFFFFF);

      p.accentPrimary = rgba_hex(0x0A84A3);
      p.accentPrimaryHover = rgba_hex(0x14B8D4);
      p.accentPrimaryActive = rgba_hex(0x086B85);
      p.accentGlow = rgba_hex(0x14B8D4);

      p.statusDot = rgba_hex(0x14B8D4);
      p.danger = rgba_hex(0xEF4444);
      p.warning = rgba_hex(0xF59E0B);
      p.success = rgba_hex(0x10B981);

      p.glowIntensity = 1.0f;
      p.enableSciFiEffects = true;
      break;
    }

    case ThemePreset::ObsidianAmber: {
      p.bgWindow = rgba_hex(0x141517);
      p.bgCard = rgba_hex(0x1B1C20);
      p.bgCardLeft = rgba_hex(0x18191D);
      p.bgCardRight = rgba_hex(0x1D1E23);
      p.bgElevated = rgba_hex(0x25272D);
      p.bgInput = rgba_hex(0x131417);
      p.bgHover = rgba_hex(0x2A2D35);
      p.bgActive = rgba_hex(0x363A45);

      p.borderSubtle = rgba_hex(0x2D3038);
      p.borderAccent = rgba_hex(0x4A3B22);
      p.divider = rgba_hex(0x2D3038);

      p.textPrimary = rgba_hex(0xF2F3F5);
      p.textSecondary = rgba_hex(0xC5C8D0);
      p.textMuted = rgba_hex(0x888D99);
      p.textOnAccent = rgba_hex(0x141517);

      p.accentPrimary = rgba_hex(0xE59A1A);
      p.accentPrimaryHover = rgba_hex(0xFFB020);
      p.accentPrimaryActive = rgba_hex(0xC98212);
      p.accentGlow = rgba_hex(0xF59E0B);

      p.statusDot = rgba_hex(0xF59E0B);
      p.danger = rgba_hex(0xE5484D);
      p.warning = rgba_hex(0xF59E0B);
      p.success = rgba_hex(0x30A46C);

      p.glowIntensity = 0.25f;
      p.enableSciFiEffects = false;
      break;
    }

    case ThemePreset::StudioLight: {
      p.bgWindow = rgba_hex(0xF4F5F7);
      p.bgCard = rgba_hex(0xFFFFFF);
      p.bgCardLeft = rgba_hex(0xF9FAFB);
      p.bgCardRight = rgba_hex(0xFFFFFF);
      p.bgElevated = rgba_hex(0xF3F4F6);
      p.bgInput = rgba_hex(0xFFFFFF);
      p.bgHover = rgba_hex(0xE5E7EB);
      p.bgActive = rgba_hex(0xD1D5DB);

      p.borderSubtle = rgba_hex(0xD1D5DB);
      p.borderAccent = rgba_hex(0x9CA3AF);
      p.divider = rgba_hex(0xE5E7EB);

      p.textPrimary = rgba_hex(0x111827);
      p.textSecondary = rgba_hex(0x374151);
      p.textMuted = rgba_hex(0x6B7280);
      p.textOnAccent = rgba_hex(0xFFFFFF);

      p.accentPrimary = rgba_hex(0xD97706);
      p.accentPrimaryHover = rgba_hex(0xB45309);
      p.accentPrimaryActive = rgba_hex(0x92400E);
      p.accentGlow = rgba_hex(0xD97706);

      p.statusDot = rgba_hex(0xD97706);
      p.danger = rgba_hex(0xDC2626);
      p.warning = rgba_hex(0xD97706);
      p.success = rgba_hex(0x059669);

      p.glowIntensity = 0.0f;
      p.enableSciFiEffects = false;
      break;
    }
  }
  return p;
}

std::string_view ThemeManager::GetPresetDisplayName(ThemePreset preset) noexcept {
  switch (preset) {
    case ThemePreset::SciFiNeon:     return "Sci-Fi Neon";
    case ThemePreset::ObsidianAmber: return "Obsidian Amber";
    case ThemePreset::StudioLight:   return "Studio Light";
  }
  return "Sci-Fi Neon";
}

void ThemeManager::SetPreset(ThemePreset preset) noexcept {
  m_preset = preset;
  m_palette = BuildPalette(preset);
  ApplyImGuiStyle();
  SaveState();
}

void ThemeManager::ApplyImGuiStyle() const noexcept {
  if (ImGui::GetCurrentContext() == nullptr) {
    return;
  }

  ImGuiStyle& style = ImGui::GetStyle();
  ImVec4* colors = style.Colors;
  const ThemePalette& p = m_palette;

  colors[ImGuiCol_Text] = p.textPrimary;
  colors[ImGuiCol_TextDisabled] = p.textMuted;
  colors[ImGuiCol_WindowBg] = p.bgCard;
  colors[ImGuiCol_ChildBg] = p.bgWindow;
  colors[ImGuiCol_PopupBg] = p.bgElevated;
  colors[ImGuiCol_Border] = p.borderSubtle;
  colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

  colors[ImGuiCol_FrameBg] = p.bgInput;
  colors[ImGuiCol_FrameBgHovered] = p.bgHover;
  colors[ImGuiCol_FrameBgActive] = p.bgActive;

  colors[ImGuiCol_TitleBg] = p.bgWindow;
  colors[ImGuiCol_TitleBgActive] = p.bgCard;
  colors[ImGuiCol_TitleBgCollapsed] = p.bgWindow;
  colors[ImGuiCol_MenuBarBg] = p.bgCard;
  colors[ImGuiCol_ScrollbarBg] = p.bgWindow;
  colors[ImGuiCol_ScrollbarGrab] = p.bgHover;
  colors[ImGuiCol_ScrollbarGrabHovered] = p.bgActive;
  colors[ImGuiCol_ScrollbarGrabActive] = p.accentPrimary;

  colors[ImGuiCol_CheckMark] = p.accentPrimary;
  colors[ImGuiCol_SliderGrab] = p.accentPrimary;
  colors[ImGuiCol_SliderGrabActive] = p.accentPrimaryHover;

  colors[ImGuiCol_Button] = p.bgElevated;
  colors[ImGuiCol_ButtonHovered] = p.bgHover;
  colors[ImGuiCol_ButtonActive] = p.bgActive;

  colors[ImGuiCol_Header] = p.bgElevated;
  colors[ImGuiCol_HeaderHovered] = p.bgHover;
  colors[ImGuiCol_HeaderActive] = p.bgActive;

  colors[ImGuiCol_Separator] = p.divider;
  colors[ImGuiCol_SeparatorHovered] = p.accentPrimary;
  colors[ImGuiCol_SeparatorActive] = p.accentPrimaryHover;

  colors[ImGuiCol_ResizeGrip] = p.borderSubtle;
  colors[ImGuiCol_ResizeGripHovered] = p.accentPrimary;
  colors[ImGuiCol_ResizeGripActive] = p.accentPrimaryHover;

  colors[ImGuiCol_Tab] = p.bgWindow;
  colors[ImGuiCol_TabHovered] = p.bgHover;
  colors[ImGuiCol_TabSelected] = p.bgElevated;
  colors[ImGuiCol_TabSelectedOverline] = p.accentPrimary;
  colors[ImGuiCol_TabDimmed] = p.bgWindow;
  colors[ImGuiCol_TabDimmedSelected] = p.bgCard;

  colors[ImGuiCol_DockingPreview] = ImVec4(
    p.accentPrimary.x, p.accentPrimary.y, p.accentPrimary.z, 0.45f);
  colors[ImGuiCol_DockingEmptyBg] = p.bgWindow;

  style.WindowRounding = 0.0f;
  style.ChildRounding = 6.0f;
  style.FrameRounding = 5.0f;
  style.PopupRounding = 5.0f;
  style.ScrollbarRounding = 4.0f;
  style.GrabRounding = 3.0f;
  style.TabRounding = 4.0f;
  style.WindowBorderSize = 1.0f;
  style.ChildBorderSize = 1.0f;
  style.FrameBorderSize = 1.0f;
  style.TabBorderSize = 0.0f;
  style.WindowPadding = ImVec2(8.0f, 8.0f);
  style.FramePadding = ImVec2(8.0f, 5.0f);
  style.ItemSpacing = ImVec2(8.0f, 6.0f);
}

void ThemeManager::LoadState() {
  g_state_loaded = true;
  const std::filesystem::path iniPath = get_editor_state_ini_path();
  std::ifstream ifs(iniPath);
  if (!ifs.is_open()) {
    return;
  }

  std::string line;
  while (std::getline(ifs, line)) {
    const std::string trimmed = trim_ws(line);
    const std::size_t eq = trimmed.find('=');
    if (eq == std::string::npos) {
      continue;
    }
    const std::string key = trim_ws(std::string_view{trimmed}.substr(0, eq));
    const std::string val = trim_ws(std::string_view{trimmed}.substr(eq + 1U));
    if (key == "ThemePreset") {
      if (val == "SciFiNeon" || val == "0") {
        m_preset = ThemePreset::SciFiNeon;
      } else if (val == "ObsidianAmber" || val == "1") {
        m_preset = ThemePreset::ObsidianAmber;
      } else if (val == "StudioLight" || val == "2") {
        m_preset = ThemePreset::StudioLight;
      }
      m_palette = BuildPalette(m_preset);
    }
  }
}

void ThemeManager::SaveState() const {
  const std::filesystem::path iniPath = get_editor_state_ini_path();
  std::error_code ec;
  if (iniPath.has_parent_path()) {
    std::filesystem::create_directories(iniPath.parent_path(), ec);
  }
  std::ofstream ofs(iniPath, std::ios::trunc);
  if (!ofs.is_open()) {
    return;
  }

  const char* presetName = "SciFiNeon";
  if (m_preset == ThemePreset::ObsidianAmber) {
    presetName = "ObsidianAmber";
  } else if (m_preset == ThemePreset::StudioLight) {
    presetName = "StudioLight";
  }
  ofs << "ThemePreset = " << presetName << "\n";
}

void Theme::apply_obsidian_theme() noexcept {
  ThemeManager& mgr = ThemeManager::Get();
  if (!g_state_loaded) {
    mgr.LoadState();
  }
  mgr.ApplyImGuiStyle();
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
    fs::path("Source/KanVerse_Kreator/Assets/Fonts"),
    fs::path("/Users/ashish./IKanStorage/Code/Project/KanVerse_Game_BKP/"
             "KanVerse_App/KanVerse_Kreator/assets/fonts")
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
