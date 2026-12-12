/**
 * @file Theme.hpp
 * @brief Centralized 3-theme color system, ImGui styling, and studio typography.
 *
 * Defines ThemePreset (SciFiNeon, ObsidianAmber, StudioLight), ThemePalette
 * semantic tokens, ThemeManager singleton with `editor_state.ini` persistence,
 * and backward-compatible Theme typography helpers under KanVerse::UI.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <imgui.h>

#include <cstdint>
#include <string_view>

namespace KanVerse::UI {

/**
 * @enum ThemePreset
 * @brief Built-in studio theme presets selectable at runtime.
 */
enum class ThemePreset : std::uint8_t {
  /// Deep obsidian/slate-black with glowing cyan/teal sci-fi accents.
  SciFiNeon = 0,
  /// Rich neutral charcoal-obsidian with warm amber-orange accents.
  ObsidianAmber = 1,
  /// Crisp studio off-white/cool-gray light theme with high-contrast slate text.
  StudioLight = 2
};

/**
 * @struct ThemePalette
 * @brief Semantic color and effect tokens shared across all KanVerse_Kreator panels.
 */
struct ThemePalette {
  /// Root application / viewport background.
  ImVec4 bgWindow{};
  /// Primary floating card or panel surface.
  ImVec4 bgCard{};
  /// Left split-pane card background (e.g. Welcome Screen brand column).
  ImVec4 bgCardLeft{};
  /// Right split-pane card background (e.g. Welcome Screen recent projects column).
  ImVec4 bgCardRight{};
  /// Elevated control / secondary button / popup background.
  ImVec4 bgElevated{};
  /// Text input / search field background.
  ImVec4 bgInput{};
  /// Subtle hover highlight surface.
  ImVec4 bgHover{};
  /// Active / pressed surface.
  ImVec4 bgActive{};

  /// Hairline subtle border color.
  ImVec4 borderSubtle{};
  /// Accent / focused outline border color.
  ImVec4 borderAccent{};
  /// Vertical/horizontal 1px divider color.
  ImVec4 divider{};

  /// High-contrast primary body and heading text.
  ImVec4 textPrimary{};
  /// Secondary label text.
  ImVec4 textSecondary{};
  /// Muted path, timestamp, and disabled hint text.
  ImVec4 textMuted{};
  /// Text rendered on top of `accentPrimary` filled buttons.
  ImVec4 textOnAccent{};

  /// Primary brand / CTA accent color.
  ImVec4 accentPrimary{};
  /// Hovered primary accent color.
  ImVec4 accentPrimaryHover{};
  /// Pressed primary accent color.
  ImVec4 accentPrimaryActive{};
  /// Radial halo / glow tint color.
  ImVec4 accentGlow{};

  /// Recent-project / active status dot color.
  ImVec4 statusDot{};
  /// Destructive / error indicator color.
  ImVec4 danger{};
  /// Warning indicator color.
  ImVec4 warning{};
  /// Success indicator color.
  ImVec4 success{};

  /// Effect strength multiplier (1.0f SciFiNeon, 0.25f ObsidianAmber, 0.0f StudioLight).
  float glowIntensity{1.0f};
  /// Enables animated concentric rings, reticles, and multi-pass rect glow.
  bool enableSciFiEffects{true};
};

/**
 * @class ThemeManager
 * @brief Centralized singleton managing the active ThemePreset and ImGuiStyle.
 */
class ThemeManager final {
public:
  /**
   * @brief Returns the global ThemeManager singleton instance.
   */
  [[nodiscard]] static ThemeManager& Get() noexcept;

  ThemeManager(const ThemeManager&) = delete;
  ThemeManager& operator=(const ThemeManager&) = delete;

  /**
   * @brief Switches the active theme preset, applies ImGuiStyle, and persists to disk.
   *
   * @param preset Target ThemePreset.
   */
  void SetPreset(ThemePreset preset) noexcept;

  /**
   * @brief Returns the currently active ThemePreset.
   */
  [[nodiscard]] ThemePreset GetPreset() const noexcept {
    return m_preset;
  }

  /**
   * @brief Returns the semantic ThemePalette for the active preset.
   */
  [[nodiscard]] const ThemePalette& GetPalette() const noexcept {
    return m_palette;
  }

  /**
   * @brief Returns the human-readable display name for a ThemePreset.
   */
  [[nodiscard]] static std::string_view GetPresetDisplayName(ThemePreset preset) noexcept;

  /**
   * @brief Applies `m_palette` colors, rounding, borders, and spacing to ImGuiStyle.
   */
  void ApplyImGuiStyle() const noexcept;

  /**
   * @brief Loads the persisted ThemePreset from `editor_state.ini`.
   */
  void LoadState();

  /**
   * @brief Saves the active ThemePreset to `editor_state.ini`.
   */
  void SaveState() const;

private:
  ThemeManager();
  [[nodiscard]] static ThemePalette BuildPalette(ThemePreset preset) noexcept;

  /// Currently selected theme preset.
  ThemePreset m_preset{ThemePreset::SciFiNeon};

  /// Cached semantic palette corresponding to `m_preset`.
  ThemePalette m_palette{};
};

/**
 * @class Theme
 * @brief Static theme and typography helper facade for KanVerse_UI.
 */
class Theme final {
public:
  Theme() = delete;

  /**
   * @brief Applies the active ThemeManager preset (loading `editor_state.ini` on first call).
   */
  static void apply_obsidian_theme() noexcept;

  /**
   * @brief Loads primary UI, bold, monospace, and header fonts if not already registered.
   */
  static void load_fonts();

  /**
   * @brief Returns the primary UI font (Inter / OpenSans Regular), or nullptr.
   */
  [[nodiscard]] static ImFont* get_ui_font() noexcept;

  /**
   * @brief Returns the bold UI font, or nullptr if unavailable.
   */
  [[nodiscard]] static ImFont* get_bold_font() noexcept;

  /**
   * @brief Returns the monospace font (JetBrains Mono / HfMonorita), or nullptr.
   */
  [[nodiscard]] static ImFont* get_mono_font() noexcept;

  /**
   * @brief Returns the large header font, or nullptr if unavailable.
   */
  [[nodiscard]] static ImFont* get_header_font() noexcept;
};

} // namespace KanVerse::UI
