/**
 * @file EditorTitleBar.hpp
 * @brief Custom 40px theme-synced borderless editor title bar for KanVerse_Kreator.
 *
 * Defines KanVerse::Kreator::UI::EditorTitleBar, rendering the theme-synced
 * glowing `IKan.png` icon, menu bar, centered Project/Scene pill, live FPS +
 * `MTL : APPLE SILICON` telemetry badges, and custom vector `- [] x` controls
 * using KanVerse::UI::ThemeManager.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Platform/Window.hpp>
#include <KanVerse/Renderer/Metal/MetalDevice.hpp>
#include <KanVerse/Renderer/Metal/MetalTexture.hpp>

#include <functional>
#include <memory>
#include <string>

namespace KanVerse::Kreator {
class CommandHistory;
} // namespace KanVerse::Kreator

namespace KanVerse::Kreator::UI {

/**
 * @class EditorTitleBar
 * @brief Renders the custom 40px theme-synced top bar and native drag/window controls.
 */
class EditorTitleBar final {
public:
  /// Fixed vertical height of the custom title bar in logical points.
  static constexpr float k_title_bar_height{40.0f};

  /**
   * @brief Initializes title bar state, hides native traffic lights, and loads `IKan.png`.
   *
   * @param window Non-owning pointer to the host IWindow for drag/min/max/close.
   * @param device Optional MetalDevice fallback for loading `IKan.png`.
   */
  void init(KanVerse::Platform::IWindow* window = nullptr,
            KanVerse::Renderer::Metal::MetalDevice* device = nullptr) noexcept;

  /**
   * @brief Renders the full-width borderless title bar at the top of the viewport.
   *
   * @param project_name Active project name.
   * @param scene_name Active scene filename.
   * @param is_dirty True if unsaved changes exist (appends `*`).
   * @param fps Current smoothed frame rate.
   * @param command_history Optional CommandHistory for Edit -> Undo/Redo menu items.
   */
  void render(const std::string& project_name,
              const std::string& scene_name,
              bool is_dirty,
              double fps = 60.0,
              KanVerse::Kreator::CommandHistory* command_history = nullptr,
              const std::function<void()>& draw_scene_create_menu = nullptr);

  /**
   * @brief Queries whether simulation Play mode is currently toggled active.
   */
  [[nodiscard]] bool is_playing() const noexcept {
    return m_is_playing;
  }

  /**
   * @brief Queries whether simulation is currently paused.
   */
  [[nodiscard]] bool is_paused() const noexcept {
    return m_is_paused;
  }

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

  [[nodiscard]] int consume_create_entity_kind() noexcept {
    const int k = m_create_entity_kind;
    m_create_entity_kind = -1;
    return k;
  }

private:
  /// Non-owning pointer to the host OS window for native dragging & window controls.
  KanVerse::Platform::IWindow* m_window{nullptr};

  /// Fallback brand icon texture loaded from `IKan.png`.
  std::shared_ptr<KanVerse::Renderer::Texture2D> m_logo_texture;

  /// Simulation play/pause toggle states.
  bool m_is_playing{false};
  bool m_is_paused{false};

  /// One-shot File menu action flags consumed by KreatorLayer.
  bool m_new_scene_requested{false};
  bool m_open_scene_requested{false};
  bool m_save_scene_requested{false};
  bool m_save_scene_as_requested{false};
  int m_create_entity_kind{-1};
};

} // namespace KanVerse::Kreator::UI
