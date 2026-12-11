/**
 * @file UndoStack.cpp
 * @brief Implementation of CommandHistory and concrete editor undo/redo commands.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "UndoStack.hpp"

#include <KanVerse/ECS/Entity.hpp>
#include <KanVerse/ECS/RelationshipComponent.hpp>

#include <utility>

namespace KanVerse::Kreator {

namespace {

[[nodiscard]] EntitySubtreeSnapshot capture_subtree(
  const ECS::Registry& registry,
  const ECS::SceneGraph& scene_graph,
  ECS::EntityID entity_id) {
  EntitySubtreeSnapshot snap{};
  if (!registry.is_valid(entity_id)) {
    return snap;
  }

  if (registry.has<ECS::TagComponent>(entity_id)) {
    snap.tag = registry.get<ECS::TagComponent>(entity_id).tag;
  }
  if (registry.has<ECS::TransformComponent>(entity_id)) {
    snap.transform = registry.get<ECS::TransformComponent>(entity_id);
  }
  if (registry.has<ECS::MeshRendererComponent>(entity_id)) {
    snap.mesh_renderer = registry.get<ECS::MeshRendererComponent>(entity_id);
  }
  if (registry.has<ECS::CameraComponent>(entity_id)) {
    snap.camera = registry.get<ECS::CameraComponent>(entity_id);
  }
  if (registry.has<ECS::DirectionalLightComponent>(entity_id)) {
    snap.directional_light = registry.get<ECS::DirectionalLightComponent>(entity_id);
  }
  if (registry.has<ECS::PointLightComponent>(entity_id)) {
    snap.point_light = registry.get<ECS::PointLightComponent>(entity_id);
  }

  const std::vector<ECS::EntityID> children = scene_graph.get_children(entity_id);
  snap.children.reserve(children.size());
  for (ECS::EntityID child_id : children) {
    snap.children.push_back(capture_subtree(registry, scene_graph, child_id));
  }

  return snap;
}

[[nodiscard]] ECS::EntityID restore_subtree(
  ECS::Registry& registry,
  ECS::SceneGraph& scene_graph,
  const EntitySubtreeSnapshot& snap,
  ECS::EntityID parent_id) {
  ECS::Entity entity = registry.create_entity(snap.tag);
  if (snap.transform.has_value()) {
    auto& tr = entity.add<ECS::TransformComponent>(
      snap.transform->translation,
      snap.transform->rotation,
      snap.transform->scale);
    tr.is_dirty = true;
  }
  if (snap.mesh_renderer.has_value()) {
    entity.add<ECS::MeshRendererComponent>(*snap.mesh_renderer);
  }
  if (snap.camera.has_value()) {
    entity.add<ECS::CameraComponent>(*snap.camera);
  }
  if (snap.directional_light.has_value()) {
    entity.add<ECS::DirectionalLightComponent>(*snap.directional_light);
  }
  if (snap.point_light.has_value()) {
    entity.add<ECS::PointLightComponent>(*snap.point_light);
  }

  if (parent_id != ECS::k_null_entity && registry.is_valid(parent_id)) {
    scene_graph.set_parent(entity.get_id(), parent_id, false);
  }

  for (const EntitySubtreeSnapshot& child_snap : snap.children) {
    (void)restore_subtree(registry, scene_graph, child_snap, entity.get_id());
  }

  return entity.get_id();
}

void destroy_entity_subtree(ECS::Registry& registry,
                            ECS::SceneGraph& scene_graph,
                            SelectionManager& selection,
                            ECS::EntityID entity_id) {
  if (!registry.is_valid(entity_id)) {
    return;
  }

  const std::vector<ECS::EntityID> children = scene_graph.get_children(entity_id);
  for (ECS::EntityID child_id : children) {
    destroy_entity_subtree(registry, scene_graph, selection, child_id);
  }

  scene_graph.remove_parent(entity_id, false);
  if (selection.is_selected(entity_id)) {
    selection.select(ECS::Entity{entity_id, &registry}, true);
  }
  registry.destroy(entity_id);
}

} // namespace

void CommandHistory::push_and_execute(std::unique_ptr<IEditorCommand> cmd) {
  if (cmd == nullptr) {
    return;
  }
  m_redo_stack.clear();
  cmd->execute();
  push_to_undo_bounded(std::move(cmd));
}

void CommandHistory::push_executed(std::unique_ptr<IEditorCommand> cmd) {
  if (cmd == nullptr) {
    return;
  }
  m_redo_stack.clear();
  if (!m_undo_stack.empty() && m_undo_stack.back()->merge_with(*cmd)) {
    return;
  }
  push_to_undo_bounded(std::move(cmd));
}

bool CommandHistory::undo() {
  if (m_undo_stack.empty()) {
    return false;
  }
  std::unique_ptr<IEditorCommand> cmd = std::move(m_undo_stack.back());
  m_undo_stack.pop_back();
  cmd->undo();
  m_redo_stack.push_back(std::move(cmd));
  return true;
}

bool CommandHistory::redo() {
  if (m_redo_stack.empty()) {
    return false;
  }
  std::unique_ptr<IEditorCommand> cmd = std::move(m_redo_stack.back());
  m_redo_stack.pop_back();
  cmd->execute();
  push_to_undo_bounded(std::move(cmd));
  return true;
}

const char* CommandHistory::get_undo_name() const noexcept {
  return m_undo_stack.empty() ? nullptr : m_undo_stack.back()->name();
}

const char* CommandHistory::get_redo_name() const noexcept {
  return m_redo_stack.empty() ? nullptr : m_redo_stack.back()->name();
}

void CommandHistory::clear() noexcept {
  m_undo_stack.clear();
  m_redo_stack.clear();
}

void CommandHistory::push_to_undo_bounded(std::unique_ptr<IEditorCommand> cmd) {
  m_undo_stack.push_back(std::move(cmd));
  while (m_undo_stack.size() > k_max_history_depth) {
    m_undo_stack.pop_front();
  }
}

TransformCommand::TransformCommand(ECS::Registry& registry,
                                   ECS::SceneGraph& scene_graph,
                                   std::vector<Entry> entries,
                                   const char* label)
  : m_registry(registry)
  , m_scene_graph(scene_graph)
  , m_entries(std::move(entries))
  , m_label(label) {}

void TransformCommand::execute() {
  for (const Entry& entry : m_entries) {
    if (m_registry.is_valid(entry.entity_id) &&
        m_registry.has<ECS::TransformComponent>(entry.entity_id)) {
      auto& tr = m_registry.get<ECS::TransformComponent>(entry.entity_id);
      tr.set_translation(entry.after.translation);
      tr.set_rotation(entry.after.rotation);
      tr.set_scale(entry.after.scale);
    }
  }
  m_scene_graph.update_transforms();
}

void TransformCommand::undo() {
  for (const Entry& entry : m_entries) {
    if (m_registry.is_valid(entry.entity_id) &&
        m_registry.has<ECS::TransformComponent>(entry.entity_id)) {
      auto& tr = m_registry.get<ECS::TransformComponent>(entry.entity_id);
      tr.set_translation(entry.before.translation);
      tr.set_rotation(entry.before.rotation);
      tr.set_scale(entry.before.scale);
    }
  }
  m_scene_graph.update_transforms();
}

TagCommand::TagCommand(ECS::Registry& registry,
                       ECS::EntityID entity_id,
                       std::string before_tag,
                       std::string after_tag)
  : m_registry(registry)
  , m_entity_id(entity_id)
  , m_before_tag(std::move(before_tag))
  , m_after_tag(std::move(after_tag)) {}

void TagCommand::execute() {
  if (m_registry.is_valid(m_entity_id) && m_registry.has<ECS::TagComponent>(m_entity_id)) {
    m_registry.get<ECS::TagComponent>(m_entity_id).tag = m_after_tag;
  }
}

void TagCommand::undo() {
  if (m_registry.is_valid(m_entity_id) && m_registry.has<ECS::TagComponent>(m_entity_id)) {
    m_registry.get<ECS::TagComponent>(m_entity_id).tag = m_before_tag;
  }
}

CreateEntityCommand::CreateEntityCommand(ECS::Registry& registry,
                                         ECS::SceneGraph& scene_graph,
                                         SelectionManager& selection,
                                         ECS::EntityID created_entity,
                                         ECS::EntityID parent_id,
                                         const char* label)
  : m_registry(registry)
  , m_scene_graph(scene_graph)
  , m_selection(selection)
  , m_entity_id(created_entity)
  , m_parent_id(parent_id)
  , m_snapshot(capture_subtree(registry, scene_graph, created_entity))
  , m_label(label) {}

void CreateEntityCommand::execute() {
  if (m_registry.is_valid(m_entity_id)) {
    return;
  }
  m_entity_id = restore_subtree(m_registry, m_scene_graph, m_snapshot, m_parent_id);
  m_scene_graph.update_transforms();
  m_selection.select(ECS::Entity{m_entity_id, &m_registry}, false);
}

void CreateEntityCommand::undo() {
  if (!m_registry.is_valid(m_entity_id)) {
    return;
  }
  m_snapshot = capture_subtree(m_registry, m_scene_graph, m_entity_id);
  destroy_entity_subtree(m_registry, m_scene_graph, m_selection, m_entity_id);
  m_entity_id = ECS::k_null_entity;
  m_scene_graph.update_transforms();
}

DeleteEntityCommand::DeleteEntityCommand(ECS::Registry& registry,
                                         ECS::SceneGraph& scene_graph,
                                         SelectionManager& selection,
                                         ECS::EntityID entity_id)
  : m_registry(registry)
  , m_scene_graph(scene_graph)
  , m_selection(selection)
  , m_entity_id(entity_id)
  , m_snapshot(capture_subtree(registry, scene_graph, entity_id)) {
  if (registry.is_valid(entity_id) && registry.has<ECS::RelationshipComponent>(entity_id)) {
    m_parent_id = registry.get<ECS::RelationshipComponent>(entity_id).parent;
  }
}

void DeleteEntityCommand::execute() {
  if (!m_registry.is_valid(m_entity_id)) {
    return;
  }
  m_snapshot = capture_subtree(m_registry, m_scene_graph, m_entity_id);
  destroy_entity_subtree(m_registry, m_scene_graph, m_selection, m_entity_id);
  m_entity_id = ECS::k_null_entity;
  m_scene_graph.update_transforms();
}

void DeleteEntityCommand::undo() {
  if (m_registry.is_valid(m_entity_id)) {
    return;
  }
  m_entity_id = restore_subtree(m_registry, m_scene_graph, m_snapshot, m_parent_id);
  m_scene_graph.update_transforms();
  m_selection.select(ECS::Entity{m_entity_id, &m_registry}, false);
}

ReparentEntityCommand::ReparentEntityCommand(ECS::Registry& registry,
                                             ECS::SceneGraph& scene_graph,
                                             ECS::EntityID entity_id,
                                             ECS::EntityID old_parent,
                                             ECS::EntityID new_parent)
  : m_registry(registry)
  , m_scene_graph(scene_graph)
  , m_entity_id(entity_id)
  , m_old_parent(old_parent)
  , m_new_parent(new_parent) {}

void ReparentEntityCommand::execute() {
  if (m_registry.is_valid(m_entity_id)) {
    m_scene_graph.set_parent(m_entity_id, m_new_parent, true);
    m_scene_graph.update_transforms();
  }
}

void ReparentEntityCommand::undo() {
  if (m_registry.is_valid(m_entity_id)) {
    m_scene_graph.set_parent(m_entity_id, m_old_parent, true);
    m_scene_graph.update_transforms();
  }
}

} // namespace KanVerse::Kreator
