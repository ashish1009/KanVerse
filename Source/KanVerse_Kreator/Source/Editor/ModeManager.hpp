/**
 * @file ModeManager.hpp
 * @brief Multi-mode execution state machine (Editor, Simulator, Running).
 *
 * Defines EditorMode, ModeEntitySnapshot, SceneSnapshot, and ModeManager under
 * KanVerse::Kreator for Play/Pause/Step simulation control, in-memory pre-play
 * scene snapshot capture, chrome visibility gating, and exact state restoration
 * on Stop.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/ECS/EntityID.hpp>
#include <KanVerse/ECS/Registry.hpp>
#include <KanVerse/ECS/SceneGraph.hpp>
#include <KanVerse/Math/Quat.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Physics/ECS/PhysicsComponents.hpp>
#include <KanVerse/Physics/PhysicsWorld.hpp>

#include <optional>
#include <string>
#include <vector>

namespace KanVerse::Kreator {

/**
 * @enum EditorMode
 * @brief Active editor/runtime execution mode.
 */
enum class EditorMode : std::uint8_t {
  Editor = 0,
  Simulator,
  Running
};

/**
 * @struct ModeEntitySnapshot
 * @brief Pre-play in-memory snapshot of an entity's tag, transform, hierarchy, and physics.
 */
struct ModeEntitySnapshot {
  /// Entity identifier at snapshot capture time.
  ECS::EntityID entity_id{ECS::k_null_entity};

  /// Captured TagComponent display name.
  std::string tag{"Entity"};

  /// Captured local translation.
  Math::Vec3 position{Math::Vec3::zero()};

  /// Captured local unit orientation quaternion.
  Math::Quat rotation{Math::Quat::identity()};

  /// Captured local scale factors.
  Math::Vec3 scale{Math::Vec3::one()};

  /// True if the entity had a TransformComponent at capture time.
  bool has_transform{false};

  /// Captured parent EntityID from RelationshipComponent.
  ECS::EntityID parent_id{ECS::k_null_entity};

  /// Optional captured RigidBody3DComponent state.
  std::optional<Physics::RigidBody3DComponent> rigid_body;
};

/**
 * @struct SceneSnapshot
 * @brief In-memory snapshot of all scene entities captured prior to Play.
 */
struct SceneSnapshot {
  /// Captured entity snapshots.
  std::vector<ModeEntitySnapshot> entities;

  /**
   * @brief Clears all stored entity snapshots.
   */
  void clear() noexcept {
    entities.clear();
  }
};

/**
 * @class ModeManager
 * @brief Manages transitions between Editor, Simulator, and Running modes.
 */
class ModeManager final {
public:
  /**
   * @brief Returns the active EditorMode.
   */
  [[nodiscard]] EditorMode get_mode() const noexcept {
    return m_mode;
  }

  /**
   * @brief Queries whether simulation is currently paused.
   */
  [[nodiscard]] bool is_paused() const noexcept {
    return m_paused;
  }

  /**
   * @brief Queries whether the engine is in Simulator or Running mode.
   */
  [[nodiscard]] bool is_playing() const noexcept {
    return m_mode == EditorMode::Simulator || m_mode == EditorMode::Running;
  }

  /**
   * @brief Queries whether editor chrome panels and gizmos should be rendered.
   */
  [[nodiscard]] bool is_editor_chrome_visible() const noexcept {
    return m_mode != EditorMode::Running;
  }

  /**
   * @brief Captures pre-play state and enters SimulatorMode.
   *
   * @param registry Active ECS Registry.
   * @param physics_world Active PhysicsWorld.
   */
  void enter_simulator(ECS::Registry& registry,
                       Physics::PhysicsWorld& physics_world);

  /**
   * @brief Enters chrome-free RunningMode (capturing snapshot if from EditorMode).
   *
   * @param registry Active ECS Registry.
   * @param physics_world Active PhysicsWorld.
   */
  void enter_running(ECS::Registry& registry,
                     Physics::PhysicsWorld& physics_world);

  /**
   * @brief Restores the pre-play snapshot and returns to EditorMode.
   *
   * @param registry Active ECS Registry.
   * @param physics_world Active PhysicsWorld.
   * @param scene_graph Active SceneGraph to mark/flush dirty transforms.
   */
  void stop_and_restore(ECS::Registry& registry,
                        Physics::PhysicsWorld& physics_world,
                        ECS::SceneGraph& scene_graph);

  /**
   * @brief Toggles the paused state while in Simulator or Running mode.
   */
  void toggle_pause() noexcept;

  /**
   * @brief Sets the paused state explicitly while playing.
   *
   * @param paused True to pause simulation, false to resume.
   */
  void set_paused(bool paused) noexcept;

  /**
   * @brief Requests a single fixed-step tick while paused.
   */
  void request_single_step() noexcept;

  /**
   * @brief Consumes and returns the pending single-step request flag.
   *
   * @return true if one step should execute this frame.
   */
  [[nodiscard]] bool consume_single_step() noexcept;

  /**
   * @brief Returns a human-readable status label ("EDIT", "SIMULATE", "RUNNING", "PAUSED").
   */
  [[nodiscard]] const char* get_status_label() const noexcept;

private:
  void capture_snapshot(ECS::Registry& registry);

  EditorMode m_mode{EditorMode::Editor};
  bool m_paused{false};
  bool m_single_step_requested{false};
  SceneSnapshot m_pre_play_snapshot{};
};

} // namespace KanVerse::Kreator
