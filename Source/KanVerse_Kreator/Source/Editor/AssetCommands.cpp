/**
 * @file AssetCommands.cpp
 * @brief Implementation of AssignAssetHandleCommand and SpawnPrefabCommand.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "AssetCommands.hpp"

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/ECS/Components.hpp>
#include <KanVerse/ECS/RelationshipComponent.hpp>
#include <KanVerse/Serialization/PrefabSerializer.hpp>

#include <utility>
#include <vector>

namespace KanVerse::Kreator {

AssignAssetHandleCommand::AssignAssetHandleCommand(ECS::EntityID entity,
                                                   std::string slotName,
                                                   Asset::AssetHandle oldHandle,
                                                   Asset::AssetHandle newHandle,
                                                   SetterFn setter)
  : m_entity(entity)
  , m_slot_name(std::move(slotName))
  , m_old_handle(oldHandle)
  , m_new_handle(newHandle)
  , m_setter(std::move(setter)) {}

void AssignAssetHandleCommand::execute() {
  if (m_setter && m_entity != ECS::k_null_entity) {
    m_setter(m_entity, m_new_handle);
  }
}

void AssignAssetHandleCommand::undo() {
  if (m_setter && m_entity != ECS::k_null_entity) {
    m_setter(m_entity, m_old_handle);
  }
}

SpawnPrefabCommand::SpawnPrefabCommand(ECS::Registry& registry,
                                       ECS::SceneGraph& sceneGraph,
                                       Physics::PhysicsWorld* physicsWorld,
                                       Asset::AssetHandle prefabHandle,
                                       std::filesystem::path prefabPath,
                                       std::filesystem::path projectRoot,
                                       const Math::Vec3& spawnPosition)
  : m_registry(registry)
  , m_scene_graph(sceneGraph)
  , m_physics_world(physicsWorld)
  , m_prefab_handle(prefabHandle)
  , m_prefab_path(std::move(prefabPath))
  , m_project_root(std::move(projectRoot))
  , m_spawn_position(spawnPosition) {}

void SpawnPrefabCommand::execute() {
  ECS::EntityID rootEntity{ECS::k_null_entity};
  const auto res = Serialization::instantiate_prefab(
    m_prefab_path, m_registry, rootEntity, m_project_root);

  if (!res.success || rootEntity == ECS::k_null_entity) {
    KV_LOG_ERROR("SpawnPrefabCommand::execute failed for handle {}: {}",
                 m_prefab_handle,
                 res.error_message);
    m_spawned_entity = ECS::k_null_entity;
    return;
  }

  m_spawned_entity = rootEntity;
  if (m_registry.has<ECS::TransformComponent>(m_spawned_entity)) {
    auto& tf = m_registry.get<ECS::TransformComponent>(m_spawned_entity);
    tf.translation = m_spawn_position;
    tf.is_dirty = true;
    m_scene_graph.mark_dirty(m_spawned_entity);
  }
}

void SpawnPrefabCommand::destroy_subtree_recursive(ECS::EntityID entity) {
  if (entity == ECS::k_null_entity || !m_registry.is_valid(entity)) {
    return;
  }

  std::vector<ECS::EntityID> children;
  if (m_registry.has<ECS::RelationshipComponent>(entity)) {
    const auto& rel = m_registry.get<ECS::RelationshipComponent>(entity);
    ECS::EntityID child = rel.first_child;
    while (child != ECS::k_null_entity && m_registry.is_valid(child)) {
      children.push_back(child);
      if (m_registry.has<ECS::RelationshipComponent>(child)) {
        child = m_registry.get<ECS::RelationshipComponent>(child).next_sibling;
      } else {
        break;
      }
    }
  }

  for (const ECS::EntityID child : children) {
    destroy_subtree_recursive(child);
  }

  if (m_physics_world != nullptr) {
    m_physics_world->remove_body(entity);
  }
  m_registry.destroy(entity);
}

void SpawnPrefabCommand::undo() {
  if (m_spawned_entity == ECS::k_null_entity ||
      !m_registry.is_valid(m_spawned_entity)) {
    m_spawned_entity = ECS::k_null_entity;
    return;
  }

  destroy_subtree_recursive(m_spawned_entity);
  m_spawned_entity = ECS::k_null_entity;
}

} // namespace KanVerse::Kreator
