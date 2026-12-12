/**
 * @file PrefabSerializer.hpp
 * @brief Serializer for reusable .kanprefab entity hierarchy templates.
 *
 * Defines save_prefab() and instantiate_prefab() under KanVerse::Serialization,
 * remapping EntityIDs on instantiation so multiple prefab instances coexist cleanly.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/ECS/EntityID.hpp>
#include <KanVerse/ECS/Registry.hpp>
#include <KanVerse/Serialization/SerializationCommon.hpp>

#include <filesystem>

namespace KanVerse::Serialization {

/**
 * @brief Saves an entity and its descendant subtree to a `.kanprefab` JSON file.
 *
 * @param registry Source ECS Registry.
 * @param root_entity Root EntityID of the prefab subtree.
 * @param filepath Destination `.kanprefab` file path.
 * @param project_root Optional project root for `assets://` path relativization.
 * @return SerializationResult indicating success or error details.
 */
[[nodiscard]] SerializationResult save_prefab(
  const ECS::Registry& registry,
  ECS::EntityID root_entity,
  const std::filesystem::path& filepath,
  const std::filesystem::path& project_root = {});

/**
 * @brief Instantiates a `.kanprefab` subtree into `target_registry` with fresh EntityIDs.
 *
 * @param filepath Source `.kanprefab` file path.
 * @param target_registry Destination ECS Registry.
 * @param out_root_entity Receives the newly created root EntityID.
 * @param project_root Optional project root for `assets://` path resolution.
 * @return SerializationResult indicating success or error details.
 */
[[nodiscard]] SerializationResult instantiate_prefab(
  const std::filesystem::path& filepath,
  ECS::Registry& target_registry,
  ECS::EntityID& out_root_entity,
  const std::filesystem::path& project_root = {});

} // namespace KanVerse::Serialization
