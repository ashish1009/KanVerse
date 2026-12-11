/**
 * @file ModeManager.cpp
 * @brief Implementation of ModeManager state transitions and snapshot restore.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "ModeManager.hpp"

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/ECS/Components.hpp>
#include <KanVerse/ECS/RelationshipComponent.hpp>

namespace KanVerse::Kreator {

void ModeManager::capture_snapshot(ECS::Registry& registry) {
  m_pre_play_snapshot.clear();

  registry.view<ECS::TagComponent>().each(
    [&](ECS::EntityID id, const ECS::TagComponent& tag) {
      ModeEntitySnapshot snap{};
      snap.entity_id = id;
      snap.tag = tag.tag;

      if (registry.has<ECS::TransformComponent>(id)) {
        const auto& tr = registry.get<ECS::TransformComponent>(id);
        snap.has_transform = true;
        snap.position = tr.translation;
        snap.rotation = tr.rotation;
        snap.scale = tr.scale;
      }

      if (registry.has<ECS::RelationshipComponent>(id)) {
        snap.parent_id = registry.get<ECS::RelationshipComponent>(id).parent;
      }

      if (registry.has<Physics::RigidBody3DComponent>(id)) {
        snap.rigid_body = registry.get<Physics::RigidBody3DComponent>(id);
      }

      m_pre_play_snapshot.entities.push_back(std::move(snap));
    });
}

void ModeManager::enter_simulator(ECS::Registry& registry,
                                  Physics::PhysicsWorld& physics_world) {
  if (m_mode == EditorMode::Editor) {
    capture_snapshot(registry);
    physics_world.clear();
  }
  m_mode = EditorMode::Simulator;
  m_paused = false;
  m_single_step_requested = false;
  KV_LOG_INFO("ModeManager: Entered SimulatorMode ({} entities snapshotted).",
              m_pre_play_snapshot.entities.size());
}

void ModeManager::enter_running(ECS::Registry& registry,
                                Physics::PhysicsWorld& physics_world) {
  if (m_mode == EditorMode::Editor) {
    capture_snapshot(registry);
    physics_world.clear();
  }
  m_mode = EditorMode::Running;
  m_paused = false;
  m_single_step_requested = false;
  KV_LOG_INFO("ModeManager: Entered RunningMode (editor chrome hidden).");
}

void ModeManager::stop_and_restore(ECS::Registry& registry,
                                   Physics::PhysicsWorld& physics_world,
                                   ECS::SceneGraph& scene_graph) {
  if (m_mode == EditorMode::Editor) {
    return;
  }

  for (const ModeEntitySnapshot& snap : m_pre_play_snapshot.entities) {
    if (!registry.is_valid(snap.entity_id)) {
      continue;
    }

    if (registry.has<ECS::TagComponent>(snap.entity_id)) {
      registry.get<ECS::TagComponent>(snap.entity_id).tag = snap.tag;
    }

    if (snap.has_transform && registry.has<ECS::TransformComponent>(snap.entity_id)) {
      auto& tr = registry.get<ECS::TransformComponent>(snap.entity_id);
      tr.set_translation(snap.position);
      tr.set_rotation(snap.rotation);
      tr.set_scale(snap.scale);
    }

    ECS::EntityID current_parent = ECS::k_null_entity;
    if (registry.has<ECS::RelationshipComponent>(snap.entity_id)) {
      current_parent = registry.get<ECS::RelationshipComponent>(snap.entity_id).parent;
    }
    if (current_parent != snap.parent_id) {
      scene_graph.set_parent(snap.entity_id, snap.parent_id, false);
    }

    if (snap.rigid_body.has_value() &&
        registry.has<Physics::RigidBody3DComponent>(snap.entity_id)) {
      registry.get<Physics::RigidBody3DComponent>(snap.entity_id) = *snap.rigid_body;
    }
  }

  physics_world.clear();
  scene_graph.update_transforms();
  m_pre_play_snapshot.clear();
  m_mode = EditorMode::Editor;
  m_paused = false;
  m_single_step_requested = false;
  KV_LOG_INFO("ModeManager: Stopped simulation and restored pre-play snapshot.");
}

void ModeManager::toggle_pause() noexcept {
  if (!is_playing()) {
    return;
  }
  m_paused = !m_paused;
  m_single_step_requested = false;
}

void ModeManager::set_paused(bool paused) noexcept {
  if (!is_playing()) {
    return;
  }
  m_paused = paused;
  m_single_step_requested = false;
}

void ModeManager::request_single_step() noexcept {
  if (is_playing() && m_paused) {
    m_single_step_requested = true;
  }
}

bool ModeManager::consume_single_step() noexcept {
  if (!m_single_step_requested) {
    return false;
  }
  m_single_step_requested = false;
  return true;
}

const char* ModeManager::get_status_label() const noexcept {
  if (m_paused) {
    return "PAUSED";
  }
  switch (m_mode) {
    case EditorMode::Editor:    return "EDIT";
    case EditorMode::Simulator: return "SIMULATE";
    case EditorMode::Running:   return "RUNNING";
  }
  return "EDIT";
}

} // namespace KanVerse::Kreator
