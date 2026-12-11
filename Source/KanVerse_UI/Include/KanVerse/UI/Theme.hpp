/**
 * @file Theme.hpp
 * @brief Obsidian DCC color palette, spacing geometry, and studio typography.
 *
 * Defines KanVerse::UI::Theme for applying the dark Obsidian DCC ImGui style
 * (#121212 void, #1A1A1A panels, #242424 surfaces, #2E2E2E 1px borders,
 * #3A82F6 accent) and querying loaded UI and monospace fonts.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

struct ImFont;

namespace KanVerse::UI {

/**
 * @class Theme
 * @brief Static theme and typography manager for KanVerse_UI.
 */
class Theme final {
public:
  Theme() = delete;

  /**
   * @brief Applies the Obsidian DCC palette and crisp 1px border geometry.
   */
  static void apply_obsidian_theme() noexcept;

  /**
   * @brief Loads primary UI and monospace fonts if not already registered.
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
