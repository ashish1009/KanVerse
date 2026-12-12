/**
 * @file WelcomeScreen.hpp
 * @brief Studio Welcome Screen modal with 3-theme styling and layered emblem glow.
 *
 * Defines KanVerse::Kreator::UI::WelcomeScreen, rendering a centered 820x490
 * two-column dialog driven by KanVerse::UI::ThemeManager, featuring a glowing
 * `IKan.png` emblem, live ThemePreset switcher, recent projects list with
 * context menu, and project scaffolding wizard.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include "../Project/ProjectManager.hpp"

#include <KanVerse/Platform/Window.hpp>
#include <KanVerse/Renderer/Metal/MetalDevice.hpp>
#include <KanVerse/Renderer/Metal/MetalTexture.hpp>

#include <imgui.h>

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace KanVerse::Kreator::UI {

/**
 * @class WelcomeScreen
 * @brief Centered two-column Studio Welcome Screen modal for opening and creating projects.
 */
class WelcomeScreen final {
public:
  /// Callback invoked when the user opens or creates a project.
  using ProjectSelectedCallback = std::function<void(const ProjectMetadata&)>;

  /// Callback invoked when the user chooses "Show in Finder" on a recent project.
  using RevealInFinderCallback = std::function<void(const std::filesystem::path&)>;

  /**
   * @brief Loads the brand logo texture and recent projects list.
   *
   * @param device Initialized MetalDevice for loading `IKan.png`.
   * @param on_project_selected Callback invoked when a project is chosen.
   */
  void init(KanVerse::Renderer::Metal::MetalDevice& device,
            ProjectSelectedCallback on_project_selected);

  /**
   * @brief Registers an optional OS-specific callback for "Show in Finder".
   *
   * @param callback Callback receiving the `.kanproj` path to reveal.
   */
  void set_reveal_in_finder_callback(RevealInFinderCallback callback) {
    m_on_reveal_in_finder = std::move(callback);
  }

  /**
   * @brief Binds the host OS window for native dragging from empty card background.
   *
   * @param window Non-owning pointer to the active IWindow.
   */
  void set_window(KanVerse::Platform::IWindow* window) noexcept {
    m_window = window;
  }

  /**
   * @brief Renders the centered 820x490 two-column Studio Welcome Screen modal.
   */
  void render();

  /**
   * @brief Queries whether the "Show on startup" toggle is enabled.
   */
  [[nodiscard]] bool get_show_on_startup() const noexcept {
    return m_show_on_startup;
  }

private:
  void refresh_recent_projects();
  void draw_glowing_emblem(const ImVec2& center, float icon_size) const;

  std::shared_ptr<KanVerse::Renderer::Texture2D> m_logo_texture;
  std::vector<ProjectMetadata> m_recent_projects;
  ProjectSelectedCallback m_on_project_selected;
  RevealInFinderCallback m_on_reveal_in_finder;
  KanVerse::Platform::IWindow* m_window{nullptr};

  char m_search_buffer[128]{};
  char m_new_project_name[128]{"MySandbox"};
  char m_new_project_dir[512]{};
  int m_selected_template{0};
  bool m_show_new_project_wizard{false};
  bool m_show_on_startup{true};
};

} // namespace KanVerse::Kreator::UI
