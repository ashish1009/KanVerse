/**
 * @file WelcomeScreen.hpp
 * @brief Studio Welcome Screen modal with recent projects and creation wizard.
 *
 * Defines KanVerse::Kreator::UI::WelcomeScreen, rendering the centered
 * 820x520 dark obsidian dialog with brand logo, recent projects filter,
 * project scaffolding wizard, and native OS file/folder pickers.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include "../Project/ProjectManager.hpp"

#include <KanVerse/Renderer/Metal/MetalDevice.hpp>
#include <KanVerse/Renderer/Metal/MetalTexture.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace KanVerse::Kreator::UI {

/**
 * @class WelcomeScreen
 * @brief Centered Studio Welcome Screen modal for opening and creating projects.
 */
class WelcomeScreen final {
public:
  /// Callback invoked when the user opens or creates a project.
  using ProjectSelectedCallback = std::function<void(const ProjectMetadata&)>;

  /**
   * @brief Loads the brand logo texture and recent projects list.
   *
   * @param device Initialized MetalDevice for loading `Assets/Logo/IKan.png`.
   * @param on_project_selected Callback invoked when a project is chosen.
   */
  void init(KanVerse::Renderer::Metal::MetalDevice& device,
            ProjectSelectedCallback on_project_selected);

  /**
   * @brief Renders the centered 820x520 Studio Welcome Screen modal.
   */
  void render();

private:
  void refresh_recent_projects();

  std::shared_ptr<KanVerse::Renderer::Texture2D> m_logo_texture;
  std::vector<ProjectMetadata> m_recent_projects;
  ProjectSelectedCallback m_on_project_selected;

  char m_search_buffer[128]{};
  char m_new_project_name[128]{"MySandbox"};
  char m_new_project_dir[512]{};
  int m_selected_template{0};
  bool m_show_new_project_wizard{false};
};

} // namespace KanVerse::Kreator::UI
