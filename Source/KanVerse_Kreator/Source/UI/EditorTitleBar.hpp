/**
 * @file EditorTitleBar.hpp
 * @brief Custom 38px borderless obsidian editor title bar for KanVerse_Kreator.
 *
 * Defines KanVerse::Kreator::UI::EditorTitleBar, rendering the left traffic-light
 * inset, KV badge, compact menu strip, draggable center project/scene title with
 * dirty indicator, and right-aligned simulation, git, layout, and FPS controls.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Platform/Window.hpp>

#include <string>

namespace KanVerse::Kreator {
class CommandHistory;
} // namespace KanVerse::Kreator

namespace KanVerse::Kreator::UI {

/**
 * @class EditorTitleBar
 * @brief Renders the custom 38px borderless top bar and handles native dragging.
 */
class EditorTitleBar final {
public:
  /// Fixed vertical height of the custom title bar in logical points.
  static constexpr float k_title_bar_height{38.0f};

  /**
   * @brief Initializes title bar state and logs configuration.
   *
   * @param window Non-owning pointer to the host IWindow for drag/zoom actions.
   */
  void init(KanVerse::Platform::IWindow* window = nullptr) noexcept;

  /**
   * @brief Renders the full-width borderless title bar at the top of the viewport.
   *
   * @param project_name Active studio/project name.
   * @param scene_name Active scene filename.
   * @param is_dirty True if unsaved changes exist (appends `*`).
   * @param fps Current smoothed frame rate.
   */
  void render(const std::string& project_name,
              const std::string& scene_name,
              bool is_dirty,
              double fps = 60.0,
              KanVerse::Kreator::CommandHistory* command_history = nullptr);

  /**
   * @brief Queries whether simulation Play mode is currently toggled active.
   *
   * @return true if playing, false if stopped/paused.
   */
  [[nodiscard]] bool is_playing() const noexcept {
    return m_is_playing;
  }

  /**
   * @brief Queries whether simulation is currently paused.
   *
   * @return true if paused.
   */
  [[nodiscard]] bool is_paused() const noexcept {
    return m_is_paused;
  }

private:
  /// Non-owning pointer to the host OS window for native dragging.
  KanVerse::Platform::IWindow* m_window{nullptr};

  /// Active layout preset index (0: Default, 1: DCC Quad, 2: Compact).
  int m_layout_preset{0};

  /// Simulation play toggle state.
  bool m_is_playing{false};

  /// Simulation pause toggle state.
  bool m_is_paused{false};

  /// One-shot File menu action flags consumed by KreatorLayer.
  bool m_new_scene_requested{false};
  bool m_open_scene_requested{false};
  bool m_save_scene_requested{false};
  bool m_save_scene_as_requested{false};

public:
  [[nodiscard]] bool consume_new_scene_request() noexcept {
    const bool r = m_new_scene_requested;
    m_new_scene_requested = false;
    return r;
  }
  [[nodiscard]] bool consume_open_scene_request() noexcept {
    const bool r = m_open_scene_requested;
    m_open_scene_requested = false;
    return r;
  }
  [[nodiscard]] bool consume_save_scene_request() noexcept {
    const bool r = m_save_scene_requested;
    m_save_scene_requested = false;
    return r;
  }
  [[nodiscard]] bool consume_save_scene_as_request() noexcept {
    const bool r = m_save_scene_as_requested;
    m_save_scene_as_requested = false;
    return r;
  }
};

} // namespace KanVerse::Kreator::UI
