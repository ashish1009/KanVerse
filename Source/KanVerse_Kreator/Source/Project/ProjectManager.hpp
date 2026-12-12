/**
 * @file ProjectManager.hpp
 * @brief Studio project metadata, `projects.ini` persistence, and scaffolding.
 *
 * Defines KanVerse::Kreator::ProjectMetadata, ProjectTemplate, and ProjectManager
 * for managing recent projects and creating disk project layouts.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace KanVerse::Kreator {

/**
 * @enum ProjectTemplate
 * @brief Starter project templates available in the Studio Welcome Screen.
 */
enum class ProjectTemplate : std::uint8_t {
  Empty3D = 0,
  PhysicsPlayground = 1
};

/**
 * @struct ProjectMetadata
 * @brief Persisted metadata describing a KanVerse project on disk.
 */
struct ProjectMetadata {
  /// Project display name.
  std::string name;

  /// Absolute path to the `.kanproj` descriptor file.
  std::string path;

  /// Human-readable timestamp of the last open date.
  std::string last_opened;

  /// KanVerse engine version string.
  std::string engine_version{"0.1.0"};

  /// Relative or virtual path to the startup scene (e.g. `Scenes/MainScene.kan`).
  std::string startup_scene{"Scenes/MainScene.kan"};

  /// Template selected when creating this project.
  ProjectTemplate template_type{ProjectTemplate::Empty3D};

  /// True only immediately after ProjectManager::create_project().
  bool is_newly_created{false};
};

/**
 * @class ProjectManager
 * @brief Manages `projects.ini` recent projects and disk project scaffolding.
 */
class ProjectManager final {
public:
  ProjectManager() = delete;

  /**
   * @brief Returns the resolved `projects.ini` file path.
   *
   * Prefers `~/Library/Application Support/KanVerse/projects.ini`, falling
   * back to `Config/projects.ini`.
   *
   * @return Filesystem path to `projects.ini`.
   */
  [[nodiscard]] static std::filesystem::path get_projects_ini_path();

  /**
   * @brief Loads the list of recently opened projects from `projects.ini`.
   *
   * @return Vector of ProjectMetadata entries ordered most-recent first.
   */
  [[nodiscard]] static std::vector<ProjectMetadata> load_recent_projects();

  /**
   * @brief Inserts or moves `project` to the top of `projects.ini`.
   *
   * @param project ProjectMetadata entry to persist.
   */
  static void save_recent_project(const ProjectMetadata& project);

  /**
   * @brief Removes any recent project entry matching `path`.
   *
   * @param path `.kanproj` path to remove.
   */
  static void remove_recent_project(const std::string& path);

  /**
   * @brief Scaffolds a new project folder (`Assets/`, `Scenes/`, `Scripts/`, `Config/`)
   *        and generates `<name>.kanproj` + starter scene.
   *
   * @param name Project name (must be non-empty).
   * @param parent_dir Parent directory in which `<name>/` is created.
   * @param template_type Starter template selection.
   * @return Created ProjectMetadata on success, std::nullopt on failure.
   */
  [[nodiscard]] static std::optional<ProjectMetadata> create_project(
    const std::string& name,
    const std::filesystem::path& parent_dir,
    ProjectTemplate template_type);

  /**
   * @brief Opens an existing `.kanproj` file and updates recent projects.
   *
   * @param kanproj_path Path to the `.kanproj` descriptor.
   * @return Loaded ProjectMetadata on success, std::nullopt if missing.
   */
  [[nodiscard]] static std::optional<ProjectMetadata> open_project(
    const std::filesystem::path& kanproj_path);
};

} // namespace KanVerse::Kreator
