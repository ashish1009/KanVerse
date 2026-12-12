/**
 * @file AssetCommands.hpp
 * @brief Undo/Redo CommandHistory actions for asset slot assignment and prefab spawning.
 *
 * Defines AssignAssetHandleCommand and SpawnPrefabCommand implementing
 * KanVerse::Kreator::IEditorCommand.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include "UndoStack.hpp"

#include <KanVerse/Asset/AssetTypes.hpp>
#include <KanVerse/ECS/EntityID.hpp>
#include <KanVerse/ECS/Registry.hpp>
#include <KanVerse/ECS/SceneGraph.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Physics/PhysicsWorld.hpp>

#include <filesystem>
#include <functional>
#include <string>

namespace KanVerse::Kreator {

/**
 * @class AssignAssetHandleCommand
 * @brief Undoable command assigning an AssetHandle to an InspectorPanel slot.
 */
class AssignAssetHandleCommand final : public IEditorCommand {
public:
  /// Callback applying a handle to the target entity's component slot.
  using SetterFn = std::function<void(ECS::EntityID entity, Asset::AssetHandle handle)>;

  /**
   * @brief Constructs an AssignAssetHandleCommand.
   *
   * @param entity Target EntityID.
   * @param slotName Descriptive slot label for diagnostics.
   * @param oldHandle Previous AssetHandle value.
   * @param newHandle Newly assigned AssetHandle value.
   * @param setter Callback writing the handle onto the entity.
   */
  AssignAssetHandleCommand(ECS::EntityID entity,
                           std::string slotName,
                           Asset::AssetHandle oldHandle,
                           Asset::AssetHandle newHandle,
                           SetterFn setter);

  void execute() override;
  void undo() override;

  [[nodiscard]] const char* name() const noexcept override {
    return "Assign Asset";
  }

private:
  ECS::EntityID m_entity{ECS::k_null_entity};
  std::string m_slot_name{};
  Asset::AssetHandle m_old_handle{Asset::kInvalidAssetHandle};
  Asset::AssetHandle m_new_handle{Asset::kInvalidAssetHandle};
  SetterFn m_setter{};
};

/**
 * @class SpawnPrefabCommand
 * @brief Undoable command instantiating a `.kanprefab` subtree into the active scene.
 */
class SpawnPrefabCommand final : public IEditorCommand {
public:
  /**
   * @brief Constructs a SpawnPrefabCommand.
   *
   * @param registry Active ECS Registry.
   * @param sceneGraph Active SceneGraph for dirty transform propagation.
   * @param physicsWorld Optional PhysicsWorld to clean up rigid bodies on Undo.
   * @param prefabHandle Registered AssetHandle of the `.kanprefab`.
   * @param prefabPath Resolved disk path to `.kanprefab`.
   * @param projectRoot Active project root for `assets://` resolution.
   * @param spawnPosition World-space position applied to the spawned root entity.
   */
  SpawnPrefabCommand(ECS::Registry& registry,
                     ECS::SceneGraph& sceneGraph,
                     Physics::PhysicsWorld* physicsWorld,
                     Asset::AssetHandle prefabHandle,
                     std::filesystem::path prefabPath,
                     std::filesystem::path projectRoot,
                     const Math::Vec3& spawnPosition = Math::Vec3::zero());

  void execute() override;
  void undo() override;

  [[nodiscard]] const char* name() const noexcept override {
    return "Spawn Prefab";
  }

  /**
   * @brief Returns the currently instantiated root EntityID (or k_null_entity).
   */
  [[nodiscard]] ECS::EntityID get_spawned_entity() const noexcept {
    return m_spawned_entity;
  }

private:
  void destroy_subtree_recursive(ECS::EntityID entity);

  ECS::Registry& m_registry;
  ECS::SceneGraph& m_scene_graph;
  Physics::PhysicsWorld* m_physics_world{nullptr};
  Asset::AssetHandle m_prefab_handle{Asset::kInvalidAssetHandle};
  std::filesystem::path m_prefab_path{};
  std::filesystem::path m_project_root{};
  Math::Vec3 m_spawn_position{Math::Vec3::zero()};
  ECS::EntityID m_spawned_entity{ECS::k_null_entity};
};

} // namespace KanVerse::Kreator
