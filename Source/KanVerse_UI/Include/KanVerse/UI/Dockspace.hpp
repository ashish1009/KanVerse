/**
 * @file Dockspace.hpp
 * @brief Master 4-quadrant ImGui::DockBuilder workspace and bottom status bar.
 *
 * Defines KanVerse::UI::Dockspace managing the full-viewport dockspace framed
 * between the 38px EditorTitleBar and the 24px bottom status bar, `imgui.ini`
 * persistence, and **Window > Reset Layout**.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace KanVerse::UI {

/**
 * @class Dockspace
 * @brief Orchestrates the Maya/Blender-style 4-quadrant DCC dockspace.
 */
class Dockspace final {
public:
  /// Height of the bottom status bar in logical points.
  static constexpr float k_status_bar_height{24.0f};

  Dockspace() = delete;

  /**
   * @brief Begins the master dockspace host window and builds the 4-quadrant layout on first run.
   *
   * @param top_inset Top offset in points reserving space for EditorTitleBar (default 38.0f).
   */
  static void begin(float top_inset = 38.0f);

  /**
   * @brief Ends the master dockspace host window.
   */
  static void end();

  /**
   * @brief Triggers rebuilding the default 4-quadrant DockBuilder split on the next frame.
   */
  static void reset_layout() noexcept;

  /**
   * @brief Renders the 24px bottom status bar with telemetry and project badges.
   *
   * @param fps Smoothed frames per second.
   * @param frame_ms Frame delta time in milliseconds.
   * @param entity_count Active ECS entity count.
   * @param warning_count Logged warning count.
   * @param error_count Logged error count.
   * @param project_path Active project path or label.
   */
  static void render_status_bar(double fps,
                                double frame_ms,
                                std::size_t entity_count,
                                std::uint32_t warning_count,
                                std::uint32_t error_count,
                                const std::string& project_path);
};

} // namespace KanVerse::UI
