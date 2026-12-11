/**
 * @file UndoStack.hpp
 * @brief Command Pattern Undo/Redo history (200-depth ring buffer) and concrete commands.
 *
 * Defines IEditorCommand, CommandHistory, TransformCommand, TagCommand,
 * PropertyCommand<T>, CreateEntityCommand, DeleteEntityCommand, and
 * ReparentEntityCommand under KanVerse::Kreator.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include "ViewportPicker.hpp"

#include <KanVerse/ECS/Components.hpp>
#include <KanVerse/ECS/EntityID.hpp>
#include <KanVerse/ECS/Registry.hpp>
#include <KanVerse/ECS/SceneGraph.hpp>
#include <KanVerse/Math/Quat.hpp>
#include <KanVerse/Math/Vec3.hpp>

#include <cstddef>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace KanVerse::Kreator {

/**
 * @class IEditorCommand
 * @brief Abstract undoable/redoable editor action interface.
 */
class IEditorCommand {
public:
  virtual ~IEditorCommand() = default;

  /**
   * @brief Applies (or reapplies on redo) the command's mutation.
   */
  virtual void execute() = 0;

  /**
   * @brief Reverts the command's mutation back to the captured prior state.
   */
  virtual void undo() = 0;

  /**
   * @brief Returns a short human-readable command title (e.g. "Transform").
   */
  [[nodiscard]] virtual const char* name() const noexcept = 0;

  /**
   * @brief Optional coalescing hook for consecutive compatible commands.
   *
   * @param other Subsequent command to attempt merging into *this.
   * @return true if `other` was absorbed into *this.
   */
  [[nodiscard]] virtual bool merge_with(const IEditorCommand& other) {
    (void)other;
    return false;
  }
};

/**
 * @class CommandHistory
 * @brief Bounded 200-depth Undo/Redo command ring buffer.
 */
class CommandHistory final {
public:
  /// Maximum number of undo steps retained before evicting the oldest entry.
  static constexpr std::size_t k_max_history_depth{200U};

  /**
   * @brief Executes a command, clears the redo stack, and pushes onto undo history.
   *
   * @param cmd Ownership of the command to execute and record.
   */
  void push_and_execute(std::unique_ptr<IEditorCommand> cmd);

  /**
   * @brief Records an already-applied command (e.g. gizmo/slider drag end).
   *
   * @param cmd Ownership of the completed command.
   */
  void push_executed(std::unique_ptr<IEditorCommand> cmd);

  /**
   * @brief Undoes the most recent command and moves it to the redo stack.
   *
   * @return true if a command was undone.
   */
  bool undo();

  /**
   * @brief Re-executes the most recently undone command.
   *
   * @return true if a command was redone.
   */
  bool redo();

  /**
   * @brief Queries whether at least one undo step is available.
   */
  [[nodiscard]] bool can_undo() const noexcept {
    return !m_undo_stack.empty();
  }

  /**
   * @brief Queries whether at least one redo step is available.
   */
  [[nodiscard]] bool can_redo() const noexcept {
    return !m_redo_stack.empty();
  }

  /**
   * @brief Returns the display name of the next command to undo, or nullptr.
   */
  [[nodiscard]] const char* get_undo_name() const noexcept;

  /**
   * @brief Returns the display name of the next command to redo, or nullptr.
   */
  [[nodiscard]] const char* get_redo_name() const noexcept;

  /**
   * @brief Clears both undo and redo stacks.
   */
  void clear() noexcept;

private:
  void push_to_undo_bounded(std::unique_ptr<IEditorCommand> cmd);

  /// Bounded FIFO/LIFO undo deque (front = oldest, back = most recent).
  std::deque<std::unique_ptr<IEditorCommand>> m_undo_stack;

  /// Redo stack cleared whenever a new command is pushed.
  std::vector<std::unique_ptr<IEditorCommand>> m_redo_stack;
};

/**
 * @struct TransformSnapshot
 * @brief Lightweight value snapshot of TransformComponent's TRS state.
 */
struct TransformSnapshot {
  Math::Vec3 translation{Math::Vec3::zero()};
  Math::Quat rotation{Math::Quat::identity()};
  Math::Vec3 scale{Math::Vec3::one()};
};

/**
 * @class TransformCommand
 * @brief Undoable single- or multi-entity TransformComponent mutation.
 */
class TransformCommand final : public IEditorCommand {
public:
  struct Entry {
    ECS::EntityID entity_id{ECS::k_null_entity};
    TransformSnapshot before{};
    TransformSnapshot after{};
  };

  TransformCommand(ECS::Registry& registry,
                   ECS::SceneGraph& scene_graph,
                   std::vector<Entry> entries,
                   const char* label = "Transform");

  void execute() override;
  void undo() override;
  [[nodiscard]] const char* name() const noexcept override {
    return m_label;
  }

private:
  ECS::Registry& m_registry;
  ECS::SceneGraph& m_scene_graph;
  std::vector<Entry> m_entries;
  const char* m_label{"Transform"};
};

/**
 * @class TagCommand
 * @brief Undoable TagComponent rename command.
 */
class TagCommand final : public IEditorCommand {
public:
  TagCommand(ECS::Registry& registry,
             ECS::EntityID entity_id,
             std::string before_tag,
             std::string after_tag);

  void execute() override;
  void undo() override;
  [[nodiscard]] const char* name() const noexcept override {
    return "Rename";
  }

private:
  ECS::Registry& m_registry;
  ECS::EntityID m_entity_id{ECS::k_null_entity};
  std::string m_before_tag;
  std::string m_after_tag;
};

/**
 * @class PropertyCommand
 * @brief Generic undoable component value edit command for InspectorPanel.
 *
 * @tparam TComponent Copyable ECS component type.
 */
template <typename TComponent>
class PropertyCommand final : public IEditorCommand {
public:
  PropertyCommand(ECS::Registry& registry,
                  ECS::EntityID entity_id,
                  TComponent before_value,
                  TComponent after_value,
                  const char* label = "Edit Property")
    : m_registry(registry)
    , m_entity_id(entity_id)
    , m_before_value(std::move(before_value))
    , m_after_value(std::move(after_value))
    , m_label(label) {}

  void execute() override {
    if (m_registry.is_valid(m_entity_id) && m_registry.has<TComponent>(m_entity_id)) {
      m_registry.get<TComponent>(m_entity_id) = m_after_value;
    }
  }

  void undo() override {
    if (m_registry.is_valid(m_entity_id) && m_registry.has<TComponent>(m_entity_id)) {
      m_registry.get<TComponent>(m_entity_id) = m_before_value;
    }
  }

  [[nodiscard]] const char* name() const noexcept override {
    return m_label;
  }

private:
  ECS::Registry& m_registry;
  ECS::EntityID m_entity_id{ECS::k_null_entity};
  TComponent m_before_value;
  TComponent m_after_value;
  const char* m_label{"Edit Property"};
};

/**
 * @struct EntitySubtreeSnapshot
 * @brief Serializable snapshot of an entity and its child subtree for undo/redo.
 */
struct EntitySubtreeSnapshot {
  std::string tag{"Entity"};
  std::optional<ECS::TransformComponent> transform;
  std::optional<ECS::MeshRendererComponent> mesh_renderer;
  std::optional<ECS::CameraComponent> camera;
  std::optional<ECS::DirectionalLightComponent> directional_light;
  std::optional<ECS::PointLightComponent> point_light;
  std::vector<EntitySubtreeSnapshot> children;
};

/**
 * @class CreateEntityCommand
 * @brief Records entity creation/duplication so undo destroys and redo recreates it.
 */
class CreateEntityCommand final : public IEditorCommand {
public:
  CreateEntityCommand(ECS::Registry& registry,
                      ECS::SceneGraph& scene_graph,
                      SelectionManager& selection,
                      ECS::EntityID created_entity,
                      ECS::EntityID parent_id = ECS::k_null_entity,
                      const char* label = "Create Entity");

  void execute() override;
  void undo() override;
  [[nodiscard]] const char* name() const noexcept override {
    return m_label;
  }

private:
  ECS::Registry& m_registry;
  ECS::SceneGraph& m_scene_graph;
  SelectionManager& m_selection;
  ECS::EntityID m_entity_id{ECS::k_null_entity};
  ECS::EntityID m_parent_id{ECS::k_null_entity};
  EntitySubtreeSnapshot m_snapshot{};
  const char* m_label{"Create Entity"};
};

/**
 * @class DeleteEntityCommand
 * @brief Snapshots an entity subtree before deletion so undo restores it cleanly.
 */
class DeleteEntityCommand final : public IEditorCommand {
public:
  DeleteEntityCommand(ECS::Registry& registry,
                      ECS::SceneGraph& scene_graph,
                      SelectionManager& selection,
                      ECS::EntityID entity_id);

  void execute() override;
  void undo() override;
  [[nodiscard]] const char* name() const noexcept override {
    return "Delete Entity";
  }

private:
  ECS::Registry& m_registry;
  ECS::SceneGraph& m_scene_graph;
  SelectionManager& m_selection;
  ECS::EntityID m_entity_id{ECS::k_null_entity};
  ECS::EntityID m_parent_id{ECS::k_null_entity};
  EntitySubtreeSnapshot m_snapshot{};
};

/**
 * @class ReparentEntityCommand
 * @brief Undoable SceneGraph::set_parent() operation.
 */
class ReparentEntityCommand final : public IEditorCommand {
public:
  ReparentEntityCommand(ECS::Registry& registry,
                        ECS::SceneGraph& scene_graph,
                        ECS::EntityID entity_id,
                        ECS::EntityID old_parent,
                        ECS::EntityID new_parent);

  void execute() override;
  void undo() override;
  [[nodiscard]] const char* name() const noexcept override {
    return "Reparent Entity";
  }

private:
  ECS::Registry& m_registry;
  ECS::SceneGraph& m_scene_graph;
  ECS::EntityID m_entity_id{ECS::k_null_entity};
  ECS::EntityID m_old_parent{ECS::k_null_entity};
  ECS::EntityID m_new_parent{ECS::k_null_entity};
};

} // namespace KanVerse::Kreator
