/**
 * @file OrbitCamera.hpp
 * @brief DCC-style spherical orbit camera controller with pan, zoom, and framing.
 *
 * Defines KanVerse::Renderer::Camera::OrbitCamera, providing Maya/Blender-style
 * viewport navigation (Alt+Left Orbit, Alt+Middle / Shift+Alt+Left Pan,
 * Alt+Right / Scroll Zoom, and F-key target framing) with pitch clamping.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Events/ApplicationEvent.hpp>
#include <KanVerse/Core/Events/Event.hpp>
#include <KanVerse/Core/Events/MouseEvent.hpp>
#include <KanVerse/Core/TimeStep.hpp>
#include <KanVerse/Math/Mat4x4.hpp>
#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Math/Vec2.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Renderer/Camera/Camera.hpp>

#include <cstdint>

namespace KanVerse::Renderer::Camera {

/**
 * @class OrbitCamera
 * @brief Interactive spherical orbit camera controller for 3D editor viewports.
 */
class OrbitCamera final : public Camera {
public:
  /**
   * @brief Default-constructs an unconfigured OrbitCamera placeholder.
   */
  OrbitCamera() noexcept = default;

  /**
   * @brief Constructs an OrbitCamera with explicit perspective frustum parameters.
   *
   * @param fov_rad Vertical field of view in radians.
   * @param aspect_ratio Viewport width divided by height.
   * @param near_clip Positive distance to the near clipping plane.
   * @param far_clip Positive distance to the far clipping plane.
   */
  OrbitCamera(float fov_rad,
              float aspect_ratio,
              float near_clip = 0.1f,
              float far_clip = 1000.0f) noexcept;

  /**
   * @brief Polls Alt+Mouse drag inputs each frame to drive orbit, pan, and zoom.
   *
   * @param ts Frame delta duration.
   */
  void on_update(Core::TimeStep ts) noexcept;

  /**
   * @brief Dispatches scroll wheel and window resize events to the camera.
   *
   * @param e Stack-allocated Event reference.
   */
  void on_event(Core::Events::Event& e) noexcept;

  /**
   * @brief Updates the aspect ratio from viewport dimensions and refreshes projection.
   *
   * @param width Viewport width in pixels/points (> 0).
   * @param height Viewport height in pixels/points (> 0).
   */
  void set_viewport_size(std::uint32_t width, std::uint32_t height) noexcept;

  /**
   * @brief Sets the orbital radius from the focal point, clamped to [0.5, 500.0].
   *
   * @param distance Desired distance in meters.
   */
  void set_distance(float distance) noexcept;

  /**
   * @brief Sets the world-space focal pivot point and updates the view matrix.
   *
   * @param point New focal point.
   */
  void set_focal_point(const Math::Vec3& point) noexcept;

  /**
   * @brief Frames the camera onto a target world-space point at a given distance.
   *
   * @param target Target world-space focal position.
   * @param distance Framing distance from target (default 5.0m).
   */
  void frame_target(const Math::Vec3& target, float distance = 5.0f) noexcept;

  /**
   * @brief Returns the cached column-major view matrix.
   *
   * @return Const reference to m_view_matrix.
   */
  [[nodiscard]] const Math::Mat4x4& get_view_matrix() const noexcept;

  /**
   * @brief Returns the cached combined Projection * View matrix.
   *
   * @return Const reference to m_view_projection.
   */
  [[nodiscard]] const Math::Mat4x4& get_view_projection() const noexcept;

  /**
   * @brief Extracts the 6-plane view frustum from the cached view-projection matrix.
   *
   * @return Extracted Frustum for world-space visibility culling.
   */
  [[nodiscard]] Math::Frustum get_frustum() const noexcept override;

  /**
   * @brief Computes the camera's local unit up direction in world space.
   *
   * @return Normalized local up Vec3.
   */
  [[nodiscard]] Math::Vec3 get_up_direction() const noexcept;

  /**
   * @brief Computes the camera's local unit right direction in world space.
   *
   * @return Normalized local right Vec3.
   */
  [[nodiscard]] Math::Vec3 get_right_direction() const noexcept;

  /**
   * @brief Computes the camera's unit forward direction from yaw and pitch.
   *
   * @return Normalized forward Vec3 pointing toward the focal point.
   */
  [[nodiscard]] Math::Vec3 get_forward_direction() const noexcept;

  /**
   * @brief Computes the camera's Cartesian eye position in world space.
   *
   * @return World-space eye position: focal_point - forward * distance.
   */
  [[nodiscard]] Math::Vec3 get_position() const noexcept;

private:
  /**
   * @brief Recomputes the LookAt view matrix and combined view-projection matrix.
   */
  void recalculate_view() noexcept;

  /**
   * @brief Recomputes the Metal [0, 1] perspective projection and view-projection.
   */
  void recalculate_projection() noexcept;

  /**
   * @brief Applies spherical yaw and clamped pitch deltas from mouse drag.
   *
   * @param delta Cursor movement delta in points.
   */
  void mouse_orbit(const Math::Vec2& delta) noexcept;

  /**
   * @brief Translates the focal point along the camera's local right and up axes.
   *
   * @param delta Cursor movement delta in points.
   */
  void mouse_pan(const Math::Vec2& delta) noexcept;

  /**
   * @brief Scales orbital distance exponentially and clamps to [0.5m, 500.0m].
   *
   * @param delta Normalized zoom delta (positive zooms in, negative zooms out).
   */
  void mouse_zoom(float delta) noexcept;

  /**
   * @brief Handles MouseScrolledEvent for smooth wheel/trackpad zooming.
   *
   * @param e MouseScrolledEvent reference.
   * @return true if the event was consumed.
   */
  bool on_mouse_scroll(Core::Events::MouseScrolledEvent& e) noexcept;

  /**
   * @brief Handles WindowResizeEvent to update the camera's aspect ratio.
   *
   * @param e WindowResizeEvent reference.
   * @return false so downstream systems (e.g. swapchain) also process the resize.
   */
  bool on_window_resize(Core::Events::WindowResizeEvent& e) noexcept;

  /// Vertical field of view in radians.
  float m_fov{Math::radians(60.0f)};

  /// Viewport aspect ratio (width / height).
  float m_aspect_ratio{16.0f / 9.0f};

  /// Near clipping plane distance.
  float m_near_clip{0.1f};

  /// Far clipping plane distance.
  float m_far_clip{1000.0f};

  /// World-space orbital pivot point.
  Math::Vec3 m_focal_point{Math::Vec3::zero()};

  /// Scalar orbital distance from focal point in meters.
  float m_distance{7.0f};

  /// Latitude angle in radians, clamped to [-89 deg, +89 deg].
  float m_pitch{Math::radians(22.0f)};

  /// Longitude angle in radians.
  float m_yaw{Math::radians(25.0f)};

  /// Previous frame cursor position for frame-to-frame drag delta calculation.
  Math::Vec2 m_initial_mouse_position{Math::Vec2::zero()};

  /// Tracks whether m_initial_mouse_position has been seeded.
  bool m_has_initial_mouse{false};

  /// Cached LookAt view matrix.
  Math::Mat4x4 m_view_matrix{Math::Mat4x4::identity()};

  /// Cached Projection * View matrix.
  Math::Mat4x4 m_view_projection{Math::Mat4x4::identity()};
};

} // namespace KanVerse::Renderer::Camera
