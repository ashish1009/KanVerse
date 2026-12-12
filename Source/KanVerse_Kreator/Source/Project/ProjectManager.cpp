/**
 * @file ProjectManager.cpp
 * @brief Implementation of KanVerse::Kreator::ProjectManager.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "ProjectManager.hpp"

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Core/Version.hpp>
#include <KanVerse/ECS/Registry.hpp>
#include "../../../KanVerse_Serialization/Include/KanVerse/Serialization/ProjectSerializer.hpp"
#include "../../../KanVerse_Serialization/Include/KanVerse/Serialization/SceneSerializer.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace KanVerse::Kreator {

namespace {

[[nodiscard]] std::string current_date_string() {
  const auto now = std::chrono::system_clock::now();
  const std::time_t now_c = std::chrono::system_clock::to_time_t(now);
  std::tm local_tm{};
  localtime_r(&now_c, &local_tm);
  std::ostringstream oss;
  oss << std::put_time(&local_tm, "%Y-%m-%d %H:%M");
  return oss.str();
}

[[nodiscard]] std::string trim_whitespace(std::string_view sv) {
  while (!sv.empty() && (sv.front() == ' ' || sv.front() == '\t' || sv.front() == '\r')) {
    sv.remove_prefix(1);
  }
  while (!sv.empty() && (sv.back() == ' ' || sv.back() == '\t' || sv.back() == '\r')) {
    sv.remove_suffix(1);
  }
  return std::string{sv};
}

void write_projects_ini(const std::filesystem::path& ini_path,
                        const std::vector<ProjectMetadata>& projects) {
  std::error_code ec;
  if (ini_path.has_parent_path()) {
    std::filesystem::create_directories(ini_path.parent_path(), ec);
  }

  std::ofstream file(ini_path, std::ios::trunc);
  if (!file.is_open()) {
    KV_LOG_WARN("ProjectManager: Unable to write '{}'.", ini_path.string());
    return;
  }

  for (std::size_t i = 0; i < projects.size(); ++i) {
    const auto& p = projects[i];
    file << "[Project_" << i << "]\n";
    file << "Name = " << p.name << "\n";
    file << "Path = " << p.path << "\n";
    file << "LastOpened = " << p.last_opened << "\n";
    file << "EngineVersion = " << p.engine_version << "\n\n";
  }
}

} // namespace

std::filesystem::path ProjectManager::get_projects_ini_path() {
  if (const char* home = std::getenv("HOME"); home != nullptr && home[0] != '\0') {
    return std::filesystem::path(home) / "Library/Application Support/KanVerse/projects.ini";
  }
  return std::filesystem::path("Config/projects.ini");
}

std::vector<ProjectMetadata> ProjectManager::load_recent_projects() {
  std::vector<ProjectMetadata> projects;
  const std::filesystem::path ini_path = get_projects_ini_path();

  std::ifstream file(ini_path);
  if (!file.is_open()) {
    KV_LOG_INFO("ProjectManager: Found 0 recent projects in projects.ini");
    return projects;
  }

  ProjectMetadata current{};
  bool in_section = false;
  std::string line;

  while (std::getline(file, line)) {
    const std::string trimmed = trim_whitespace(line);
    if (trimmed.empty() || trimmed[0] == '#') {
      continue;
    }

    if (trimmed.front() == '[' && trimmed.back() == ']') {
      if (in_section && !current.path.empty()) {
        projects.push_back(std::move(current));
        current = ProjectMetadata{};
      }
      in_section = true;
      continue;
    }

    const std::size_t eq = trimmed.find('=');
    if (eq == std::string::npos || !in_section) {
      continue;
    }

    const std::string key = trim_whitespace(std::string_view{trimmed}.substr(0, eq));
    const std::string val = trim_whitespace(std::string_view{trimmed}.substr(eq + 1U));

    if (key == "Name") {
      current.name = val;
    } else if (key == "Path") {
      current.path = val;
    } else if (key == "LastOpened") {
      current.last_opened = val;
    } else if (key == "EngineVersion") {
      current.engine_version = val;
    }
  }

  if (in_section && !current.path.empty()) {
    projects.push_back(std::move(current));
  }

  KV_LOG_INFO("ProjectManager: Found {} recent projects in projects.ini", projects.size());
  return projects;
}

void ProjectManager::save_recent_project(const ProjectMetadata& project) {
  std::vector<ProjectMetadata> projects = load_recent_projects();
  projects.erase(
    std::remove_if(projects.begin(), projects.end(), [&](const ProjectMetadata& p) {
      return p.path == project.path;
    }),
    projects.end());

  projects.insert(projects.begin(), project);
  if (projects.size() > 20U) {
    projects.resize(20U);
  }

  write_projects_ini(get_projects_ini_path(), projects);
}

void ProjectManager::remove_recent_project(const std::string& path) {
  std::vector<ProjectMetadata> projects = load_recent_projects();
  projects.erase(
    std::remove_if(projects.begin(), projects.end(), [&](const ProjectMetadata& p) {
      return p.path == path;
    }),
    projects.end());
  write_projects_ini(get_projects_ini_path(), projects);
}

std::optional<ProjectMetadata> ProjectManager::create_project(
  const std::string& name,
  const std::filesystem::path& parent_dir,
  ProjectTemplate template_type) {
  if (name.empty() || parent_dir.empty()) {
    return std::nullopt;
  }

  std::error_code ec;
  const std::filesystem::path project_root = parent_dir / name;
  std::filesystem::create_directories(project_root / "Assets", ec);
  std::filesystem::create_directories(project_root / "Scenes", ec);
  std::filesystem::create_directories(project_root / "Scripts", ec);
  std::filesystem::create_directories(project_root / "Cache", ec);
  if (ec) {
    KV_LOG_ERROR("ProjectManager: Failed to scaffold '{}': {}",
                 project_root.string(),
                 ec.message());
    return std::nullopt;
  }

  const std::filesystem::path kanproj_path = project_root / (name + ".kanproj");
  const std::filesystem::path main_scene = project_root / "Scenes" / "MainScene.kan";

  Serialization::ProjectConfig config{};
  config.name = name;
  config.engine_version = std::string{KanVerse::Core::get_version_string()};
  config.startup_scene = "Scenes/MainScene.kan";
  config.assets_directory = "Assets";
  config.scenes_directory = "Scenes";
  config.cache_directory = "Cache";

  if (const auto proj_res = Serialization::save_project(config, kanproj_path);
      !proj_res.success) {
    KV_LOG_ERROR("ProjectManager: Failed to write '{}': {}",
                 kanproj_path.string(),
                 proj_res.error_message);
    return std::nullopt;
  }

  ECS::Registry empty_registry;
  if (const auto scene_res = Serialization::save_scene(empty_registry, main_scene, project_root);
      !scene_res.success) {
    KV_LOG_ERROR("ProjectManager: Failed to write starter scene '{}': {}",
                 main_scene.string(),
                 scene_res.error_message);
    return std::nullopt;
  }

  ProjectMetadata meta{
    name,
    kanproj_path.string(),
    current_date_string(),
    config.engine_version,
    config.startup_scene,
    template_type,
    true
  };
  save_recent_project(meta);

  KV_LOG_INFO("ProjectManager: Created project '{}' at '{}' (starter scene '{}', 0 entities)",
              name,
              project_root.string(),
              main_scene.string());
  return meta;
}

std::optional<ProjectMetadata> ProjectManager::open_project(
  const std::filesystem::path& kanproj_path) {
  std::error_code ec;
  if (!std::filesystem::exists(kanproj_path, ec)) {
    KV_LOG_ERROR("ProjectManager: Project file '{}' not found; removing stale recent entry.",
                 kanproj_path.string());
    remove_recent_project(kanproj_path.string());
    return std::nullopt;
  }

  std::string name = kanproj_path.stem().string();
  std::string engine_version{KanVerse::Core::get_version_string()};
  std::string startup_scene{"Scenes/MainScene.kan"};

  Serialization::ProjectConfig config{};
  if (const auto res = Serialization::load_project(kanproj_path, config); res.success) {
    if (!config.name.empty()) {
      name = config.name;
    }
    if (!config.engine_version.empty()) {
      engine_version = config.engine_version;
    }
    if (!config.startup_scene.empty()) {
      startup_scene = config.startup_scene;
    }
  } else {
    // Legacy INI fallback for older `.kanproj` files.
    std::ifstream file(kanproj_path);
    std::string line;
    while (std::getline(file, line)) {
      const std::string trimmed = trim_whitespace(line);
      const std::size_t eq = trimmed.find('=');
      if (eq != std::string::npos) {
        const std::string key = trim_whitespace(std::string_view{trimmed}.substr(0, eq));
        const std::string val = trim_whitespace(std::string_view{trimmed}.substr(eq + 1U));
        if (key == "Name" && !val.empty()) {
          name = val;
        } else if (key == "StartScene" && !val.empty()) {
          startup_scene = val;
        }
      }
    }
  }

  ProjectMetadata meta{
    name,
    kanproj_path.string(),
    current_date_string(),
    engine_version,
    startup_scene,
    ProjectTemplate::Empty3D,
    false
  };
  save_recent_project(meta);
  return meta;
}

} // namespace KanVerse::Kreator
