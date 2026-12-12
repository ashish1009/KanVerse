/**
 * @file ProjectSerializer.cpp
 * @brief Implementation of `.kanproj` JSON project config serialization.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Serialization/ProjectSerializer.hpp>

#include <fstream>
#include <sstream>

namespace KanVerse::Serialization {

SerializationResult save_project(const ProjectConfig& config,
                                   const std::filesystem::path& filepath) {
  std::error_code ec;
  if (filepath.has_parent_path()) {
    std::filesystem::create_directories(filepath.parent_path(), ec);
  }

  JsonValue::Object root;
  root.emplace("name", JsonValue{config.name});
  root.emplace("engine_version", JsonValue{config.engine_version});
  root.emplace("startup_scene", JsonValue{config.startup_scene});
  root.emplace("assets_directory", JsonValue{config.assets_directory});
  root.emplace("scenes_directory", JsonValue{config.scenes_directory});
  root.emplace("cache_directory", JsonValue{config.cache_directory});

  std::ofstream file(filepath, std::ios::out | std::ios::trunc);
  if (!file.is_open()) {
    return SerializationResult::fail("Failed to open project file for writing: " + filepath.string());
  }

  file << dump_json(JsonValue{std::move(root)}, 2);
  if (!file.good()) {
    return SerializationResult::fail("I/O error while writing project file: " + filepath.string());
  }

  return SerializationResult::ok();
}

SerializationResult load_project(const std::filesystem::path& filepath,
                                   ProjectConfig& out_config) {
  std::ifstream file(filepath, std::ios::in);
  if (!file.is_open()) {
    return SerializationResult::fail("Failed to open project file: " + filepath.string());
  }

  std::ostringstream buffer;
  buffer << file.rdbuf();

  JsonValue root;
  std::string parse_error;
  if (!parse_json(buffer.str(), root, parse_error) || !root.is_object()) {
    return SerializationResult::fail("Invalid .kanproj JSON: " + parse_error);
  }

  ProjectConfig loaded{};
  if (const JsonValue* v = root.find("name")) {
    loaded.name = v->as_string(loaded.name);
  }
  if (const JsonValue* v = root.find("engine_version")) {
    loaded.engine_version = v->as_string(loaded.engine_version);
  }
  if (const JsonValue* v = root.find("startup_scene")) {
    loaded.startup_scene = v->as_string(loaded.startup_scene);
  }
  if (const JsonValue* v = root.find("assets_directory")) {
    loaded.assets_directory = v->as_string(loaded.assets_directory);
  }
  if (const JsonValue* v = root.find("scenes_directory")) {
    loaded.scenes_directory = v->as_string(loaded.scenes_directory);
  }
  if (const JsonValue* v = root.find("cache_directory")) {
    loaded.cache_directory = v->as_string(loaded.cache_directory);
  }

  out_config = std::move(loaded);
  return SerializationResult::ok();
}

} // namespace KanVerse::Serialization
