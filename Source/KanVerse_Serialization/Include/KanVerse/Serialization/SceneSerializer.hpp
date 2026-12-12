/**
 * @file SceneSerializer.hpp
 * @brief Serializer for .kan (JSON) and .kanbin (binary) scene files.
 *
 * Defines save_scene() and load_scene() under KanVerse::Serialization,
 * preserving entities, hierarchies, transforms, lights, and physics components
 * with NaN/Inf sanitization.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/ECS/Registry.hpp>
#include <KanVerse/Serialization/SerializationCommon.hpp>

#include <filesystem>

namespace KanVerse::Serialization {

/**
 * @brief Serializes an ECS::Registry to a `.kan` (JSON) or `.kanbin` (binary) file.
 *
 * Automatically selects binary format when the file extension is `.kanbin`,
 * otherwise writes formatted `.kan` JSON.
 *
 * @param registry Source ECS Registry.
 * @param filepath Destination scene file path.
 * @param project_root Optional project root for `assets://` path relativization.
 * @return SerializationResult indicating success or error details.
 */
[[nodiscard]] SerializationResult save_scene(
  const ECS::Registry& registry,
  const std::filesystem::path& filepath,
  const std::filesystem::path& project_root = {});

/**
 * @brief Deserializes a `.kan` (JSON) or `.kanbin` (binary) file into `out_registry`.
 *
 * Reconstructs entities, Tag, Transform, Relationship hierarchy, Lights,
 * RigidBody3D, and Collider components with NaN/Inf sanitization.
 *
 * @param filepath Source scene file path.
 * @param out_registry Target ECS Registry populated from the file.
 * @param project_root Optional project root for `assets://` path resolution.
 * @return SerializationResult indicating success or error details.
 */
[[nodiscard]] SerializationResult load_scene(
  const std::filesystem::path& filepath,
  ECS::Registry& out_registry,
  const std::filesystem::path& project_root = {});

} // namespace KanVerse::Serialization
