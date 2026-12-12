/**
 * @file SceneHierarchyPanel.hpp
 * @brief Dockable Scene Hierarchy outliner with ImGuiListClipper and drag-drop reparenting.
 *
 * Defines KanVerse::Kreator::HierarchyCreationMeshes and SceneHierarchyPanel,
 * providing flattened tree rendering for 10k+ entities, drag-and-drop
 * reparenting with cycle guards, inline rename, creation menus, Cmd+D
 * duplication, and safe subtree deletion.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include "../Editor/UndoStack.hpp"
#include "../Editor/ViewportPicker.hpp"

#include <KanVerse/ECS/EntityID.hpp>
#include <KanVerse/ECS/Registry.hpp>
#include <KanVerse/ECS/SceneGraph.hpp>
#include <KanVerse/Renderer/Mesh/Mesh.hpp>
#include <KanVerse/Renderer/Metal/MetalTexture.hpp>

#include <cstdint>
#include <memory>
#include <unordered_set>
#include <vector>

namespace KanVerse::Renderer::Metal {
class MetalDevice;
} // namespace KanVerse::Renderer::Metal

namespace KanVerse::Kreator {

/**
 * @struct HierarchyCreationMeshes
 * @brief Shared procedural meshes and fallback texture for context-menu entity spawning.
 */
struct HierarchyCreationMeshes {
  /// Procedural unit cube mesh.
  std::shared_ptr<Renderer::Mesh::Mesh> cube;

  /// Procedural UV sphere mesh.
  std::shared_ptr<Renderer::Mesh::Mesh> sphere;

  /// Procedural ground plane mesh.
  std::shared_ptr<Renderer::Mesh::Mesh> plane;

  /// Procedural torus mesh.
  std::shared_ptr<Renderer::Mesh::Mesh> torus;

  /// Procedural cylinder mesh.
  std::shared_ptr<Renderer::Mesh::Mesh> cylinder;

  /// Fallback 1x1 white albedo texture.
  std::shared_ptr<Renderer::Texture2D> white_texture;

  /// Non-owning MetalDevice pointer for loading PBR textures in InspectorPanel.
  Renderer::Metal::MetalDevice* metal_device{nullptr};
};

/**
 * @enum SceneEntityKind
 * @brief Built-in entity presets spawnable from Hierarchy, Viewport, and Scene menu.
 */
enum class SceneEntityKind : std::uint8_t {
  Empty = 0,
  Cube,
  Sphere,
  Plane,
  Cylinder,
  Torus,
  DirectionalLight,
  PointLight,
  Camera
};

/**
 * @class SceneHierarchyPanel
 * @brief Dockable entity outliner synchronized with ViewportPicker and TransformGizmo.
 */
class SceneHierarchyPanel final {
public:
  /**
   * @brief Renders the dockable `Scene Hierarchy` window and processes tree interactions.
   *
   * @param registry Active ECS Registry.
   * @param scene_graph Active SceneGraph managing RelationshipComponent links.
   * @param selection Shared SelectionManager synchronized with ViewportPicker.
   * @param creation_meshes Shared primitive meshes for context-menu creation.
   */
  void on_imgui_render(ECS::Registry& registry,
                       ECS::SceneGraph& scene_graph,
                       SelectionManager& selection,
                       const HierarchyCreationMeshes& creation_meshes,
                       bool viewport_focused = false,
                       CommandHistory* command_history = nullptr);

  /**
   * @brief Duplicates all currently selected entities (and their subtrees) and selects the copies.
   *
   * @param registry Active ECS Registry.
   * @param scene_graph Active SceneGraph.
   * @param selection Shared SelectionManager updated to the newly duplicated entities.
   * @param command_history Optional CommandHistory for undo/redo recording.
   */
  void duplicate_selected_entities(ECS::Registry& registry,
                                   ECS::SceneGraph& scene_graph,
                                   SelectionManager& selection,
                                   CommandHistory* command_history = nullptr);

  /**
   * @brief Spawns a preset entity, selects it, records undo history, and logs via KV_LOG_INFO.
   */
  static ECS::Entity spawn_scene_entity(SceneEntityKind kind,
                                          ECS::Registry& registry,
                                          ECS::SceneGraph& scene_graph,
                                          SelectionManager* selection,
                                          const HierarchyCreationMeshes& creation_meshes,
                                          CommandHistory* command_history = nullptr);

  /**
   * @brief Renders shared Create Empty / Create Primitive / Create Light / Create Camera menu items.
   */
  static void draw_entity_creation_menu_items(ECS::Registry& registry,
                                              ECS::SceneGraph& scene_graph,
                                              SelectionManager* selection,
                                              const HierarchyCreationMeshes& creation_meshes,
                                              CommandHistory* command_history = nullptr);

  /**
   * @brief Pushes the ThemeManager-synced rounded popup style for context menus.
   */
  static void push_context_menu_style();

  /**
   * @brief Pops the context menu popup style pushed by push_context_menu_style().
   */
  static void pop_context_menu_style();

private:
  struct FlattenedRow {
    ECS::EntityID entity_id{ECS::k_null_entity};
    std::uint32_t depth{0};
    bool has_children{false};
    bool is_expanded{true};
  };

  void rebuild_flattened_rows(ECS::Registry& registry);

  void append_subtree(ECS::Registry& registry,
                      ECS::EntityID entity_id,
                      std::uint32_t depth);

  void begin_rename(ECS::Registry& registry, ECS::EntityID entity_id);

  ECS::EntityID duplicate_subtree(ECS::Registry& registry,
                                  ECS::SceneGraph& scene_graph,
                                  ECS::EntityID source_id,
                                  ECS::EntityID target_parent,
                                  bool is_root_copy);

  void destroy_subtree(ECS::Registry& registry,
                       ECS::SceneGraph& scene_graph,
                       SelectionManager& selection,
                       ECS::EntityID entity_id);

  /// Reusable flattened visible row buffer for ImGuiListClipper.
  std::vector<FlattenedRow> m_rows;

  /// Set of explicitly collapsed parent EntityIDs (nodes default to expanded).
  std::unordered_set<ECS::EntityID> m_collapsed_entities;

  /// Entity currently undergoing inline rename, or k_null_entity.
  ECS::EntityID m_renaming_entity{ECS::k_null_entity};

  /// Fixed-size stack buffer for inline entity tag editing.
  char m_rename_buffer[128]{};

  /// Requests keyboard focus on the inline InputText on the next frame.
  bool m_focus_rename_input{false};
};

} // namespace KanVerse::Kreator
