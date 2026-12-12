/**
 * @file InspectorPanel.hpp
 * @brief Dockable Entity Inspector panel with Obsidian DCC component drawers.
 *
 * Defines KanVerse::Kreator::InspectorPanel for inspecting and live-editing
 * Tag, Transform, MeshRenderer, Camera, DirectionalLight, and PointLight
 * components on the primary selected entity, plus Add/Remove Component menus.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include "../Editor/UndoStack.hpp"
#include "../Editor/ViewportPicker.hpp"
#include "SceneHierarchyPanel.hpp"

#include <KanVerse/ECS/EntityID.hpp>
#include <KanVerse/ECS/Registry.hpp>
#include <KanVerse/ECS/SceneGraph.hpp>
#include <KanVerse/Math/Quat.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Physics/ECS/PhysicsComponents.hpp>

namespace KanVerse::Kreator {

/**
 * @class InspectorPanel
 * @brief Dockable property inspector synchronized with the active entity selection.
 */
class InspectorPanel final {
public:
  /**
   * @brief Renders the dockable `Inspector` window for the primary selected entity.
   *
   * @param registry Active ECS Registry.
   * @param scene_graph Active SceneGraph used to flush dirty transforms on edit.
   * @param selection Shared SelectionManager synchronized across editor panels.
   * @param creation_meshes Shared primitive meshes for + Add Component defaults.
   */
  void on_imgui_render(ECS::Registry& registry,
                       ECS::SceneGraph& scene_graph,
                       const SelectionManager& selection,
                       const HierarchyCreationMeshes& creation_meshes,
                       CommandHistory* command_history = nullptr);

private:
  /// EntityID whose Euler angles are currently cached in m_cached_euler_deg.
  ECS::EntityID m_cached_euler_entity{ECS::k_null_entity};

  /// Cached quaternion used to detect external rotation changes (e.g. TransformGizmo).
  Math::Quat m_cached_rotation{Math::Quat::identity()};

  /// Cached Euler angles in degrees (pitch, yaw, roll) for smooth Inspector dragging.
  Math::Vec3 m_cached_euler_deg{Math::Vec3::zero()};

  /// Tag edit undo snapshot captured on InputText activation.
  ECS::EntityID m_tag_editing_entity{ECS::k_null_entity};
  std::string m_tag_snapshot;

  /// Transform edit undo snapshot captured on slider activation or reset click.
  ECS::EntityID m_transform_editing_entity{ECS::k_null_entity};
  TransformSnapshot m_transform_snapshot{};

  /// Live search filter buffer for the + Add Component popup.
  char m_component_search[64]{};
};

} // namespace KanVerse::Kreator
