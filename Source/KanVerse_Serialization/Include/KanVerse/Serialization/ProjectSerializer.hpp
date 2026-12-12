/**
 * @file ProjectSerializer.hpp
 * @brief Serializer for .kanproj project configuration files.
 *
 * Defines ProjectConfig, save_project(), and load_project() under
 * KanVerse::Serialization.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Serialization/SerializationCommon.hpp>

#include <filesystem>
#include <string>

namespace KanVerse::Serialization {

/**
 * @struct ProjectConfig
 * @brief Top-level project descriptor persisted in `.kanproj` JSON files.
 */
struct ProjectConfig {
  /// Display name of the project.
  std::string name{"Untitled"};

  /// Engine version string used to author the project.
  std::string engine_version{"0.1.0"};

  /// Virtual or relative path to the startup scene.
  std::string startup_scene{"assets://Scenes/Default.kan"};

  /// Relative directory containing source assets.
  std::string assets_directory{"Assets"};

  /// Relative directory containing `.kan` / `.kanbin` scene files.
  std::string scenes_directory{"Assets/Scenes"};

  /// Relative directory containing baked `.kancache` blobs.
  std::string cache_directory{".kancache"};
};

/**
 * @brief Serializes a ProjectConfig to a `.kanproj` JSON file.
 *
 * @param config ProjectConfig to save.
 * @param filepath Destination `.kanproj` file path.
 * @return SerializationResult indicating success or error details.
 */
[[nodiscard]] SerializationResult save_project(
  const ProjectConfig& config,
  const std::filesystem::path& filepath);

/**
 * @brief Loads a ProjectConfig from a `.kanproj` JSON file.
 *
 * @param filepath Source `.kanproj` file path.
 * @param out_config Populated ProjectConfig on success.
 * @return SerializationResult indicating success or error details.
 */
[[nodiscard]] SerializationResult load_project(
  const std::filesystem::path& filepath,
  ProjectConfig& out_config);

} // namespace KanVerse::Serialization
