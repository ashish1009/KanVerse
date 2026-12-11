/**
 * @file TransformGizmo.hpp
 * @brief Interactive 3D Translate, Rotate, and Scale viewport gizmos.
 *
 * Defines GizmoMode, GizmoSpace, GizmoSnapSettings, and TransformGizmo under
 * KanVerse::Kreator for ImDrawList-based 3D handle rendering, ray-plane drag
 * manipulation, World/Local basis switching, and Ctrl snapping.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/ECS/Entity.hpp>
#include <KanVerse/ECS/Registry.hpp>
#include <KanVerse/Math/Mat4x4.hpp>
#include <KanVerse/Math/Quat.hpp>
#include <KanVerse/Math/Vec2.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Renderer/Camera/Camera.hpp>

#include <cstdint>
#include <vector>

namespace KanVerse::ECS {
class SceneGraph;
} // namespace KanVerse::ECS

namespace KanVerse::Kreator {

class CommandHistory;

/**
 * @enum GizmoMode
 * @brief Active 3D manipulation tool mode.
 */
enum class GizmoMode : std::uint8_t {
  None = 0,
  Translate,
  Rotate,
  Scale
};

/**
 * @enum GizmoSpace
 * @brief Coordinate frame used for gizmo axes.
 */
enum class GizmoSpace : std::uint8_t {
  World = 0,
  Local
};

/**
 * @struct GizmoSnapSettings
 * @brief Quantization increments applied when snapping is enabled or Ctrl is held.
 */
struct GizmoSnapSettings {
  /// Translation snap step in meters.
  float translate_step{1.0f};

  /// Rotation snap step in degrees.
  float rotate_step_deg{15.0f};

  /// Scale snap step multiplier.
  float scale_step{0.5f};
};

/**
 * @class TransformGizmo
 * @brief Renders interactive 3D transform handles and manipulates selected entities.
 */
class TransformGizmo final {
public:
  /**
   * @brief Sets the active manipulation mode (None, Translate, Rotate, Scale).
   *
   * @param mode Target GizmoMode.
   */
  void set_mode(GizmoMode mode) noexcept;

  /**
   * @brief Returns the active GizmoMode.
   */
  [[nodiscard]] GizmoMode get_mode() const noexcept {
    return m_mode;
  }

  /**
   * @brief Sets the gizmo coordinate space (World or Local).
   *
   * @param space Target GizmoSpace.
   */
  void set_space(GizmoSpace space) noexcept {
    m_space = space;
  }

  /**
   * @brief Returns the active GizmoSpace.
   */
  [[nodiscard]] GizmoSpace get_space() const noexcept {
    return m_space;
  }

  /**
   * @brief Enables or disables persistent grid/angle/scale snapping.
   *
   * @param enabled True to snap even without holding Ctrl.
   */
  void set_snap_enabled(bool enabled) noexcept {
    m_snap_enabled = enabled;
  }

  /**
   * @brief Queries whether persistent snapping is enabled.
   */
  [[nodiscard]] bool is_snap_enabled() const noexcept {
    return m_snap_enabled;
  }

  /**
   * @brief Updates snap increment settings.
   *
   * @param settings New GizmoSnapSettings.
   */
  void set_snap_settings(const GizmoSnapSettings& settings) noexcept {
    m_snap_settings = settings;
  }

  /**
   * @brief Returns current snap increment settings.
   */
  [[nodiscard]] const GizmoSnapSettings& get_snap_settings() const noexcept {
    return m_snap_settings;
  }

  /**
   * @brief Queries whether a gizmo handle is currently being dragged.
   */
  [[nodiscard]] bool is_using() const noexcept {
    return m_is_using;
  }

  /**
   * @brief Queries whether the mouse cursor is hovering any gizmo handle.
   */
  [[nodiscard]] bool is_hovered() const noexcept {
    return m_is_hovered;
  }

  /**
   * @brief Renders the active 3D gizmo into ImGui's Viewport draw list and applies drags.
   *
   * @param registry Active ECS Registry.
   * @param selection Currently selected entities.
   * @param camera Active Camera providing projection.
   * @param view_matrix Active camera column-major view matrix.
   * @param viewport_origin Top-left screen origin of the rendered viewport image.
   * @param viewport_size Rendered viewport image dimensions in points.
   */
  void render_and_manipulate(ECS::Registry& registry,
                             const std::vector<ECS::Entity>& selection,
                             const Renderer::Camera::Camera& camera,
                             const Math::Mat4x4& view_matrix,
                             const Math::Vec2& viewport_origin,
                             const Math::Vec2& viewport_size,
                             ECS::SceneGraph* scene_graph = nullptr,
                             CommandHistory* command_history = nullptr);

private:
  enum class HandleId : std::uint8_t {
    None = 0,
    AxisX,
    AxisY,
    AxisZ,
    PlaneXY,
    PlaneYZ,
    PlaneXZ,
    UniformXYZ
  };

  struct EntitySnapshot {
    ECS::Entity entity{};
    Math::Vec3 initial_translation{Math::Vec3::zero()};
    Math::Quat initial_rotation{Math::Quat::identity()};
    Math::Vec3 initial_scale{Math::Vec3::one()};
    Math::Mat4x4 inv_parent_world{Math::Mat4x4::identity()};
  };

  GizmoMode m_mode{GizmoMode::Translate};
  GizmoSpace m_space{GizmoSpace::World};
  GizmoSnapSettings m_snap_settings{};
  bool m_snap_enabled{false};
  bool m_is_using{false};
  bool m_is_hovered{false};
  HandleId m_hovered_handle{HandleId::None};
  HandleId m_active_handle{HandleId::None};

  Math::Vec3 m_drag_origin_world{Math::Vec3::zero()};
  Math::Vec3 m_drag_plane_normal{Math::Vec3::up()};
  Math::Vec3 m_drag_start_hit{Math::Vec3::zero()};
  Math::Vec3 m_drag_axes[3]{
    Math::Vec3::right(),
    Math::Vec3::up(),
    Math::Vec3::back()
  };
  Math::Vec2 m_drag_start_mouse{0.0f, 0.0f};
  std::vector<EntitySnapshot> m_snapshots;
};

} // namespace KanVerse::Kreator
