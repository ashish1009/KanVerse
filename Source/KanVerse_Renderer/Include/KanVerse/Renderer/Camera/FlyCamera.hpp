/**
 * @file FlyCamera.hpp
 * @brief First-person 6-DOF noclip camera controller with hardware cursor lock.
 *
 * Defines KanVerse::Renderer::Camera::FlyCamera, enabling right-click mouse
 * look with CGAssociateMouseAndMouseCursorPosition locking, WASD/QE flight
 * movement, and Shift speed boost.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Events/Event.hpp>
#include <KanVerse/Core/TimeStep.hpp>
#include <KanVerse/Math/Mat4x4.hpp>
#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Math/Vec2.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Renderer/Camera/Camera.hpp>

#include <cstdint>

namespace KanVerse::Renderer::Camera {

/**
 * @class FlyCamera
 * @brief First-person free-flight camera controller with cursor locking.
 */
class FlyCamera final : public Camera {
public:
  /**
   * @brief Default-constructs an unconfigured FlyCamera placeholder.
   */
  FlyCamera() noexcept = default;

  /**
   * @brief Constructs a FlyCamera with explicit perspective frustum parameters.
   *
   * @param fov_rad Vertical field of view in radians.
   * @param aspect_ratio Viewport width divided by height.
   * @param near_clip Positive distance to the near clipping plane.
   * @param far_clip Positive distance to the far clipping plane.
   */
  FlyCamera(float fov_rad,
            float aspect_ratio,
            float near_clip = 0.1f,
            float far_clip = 1000.0f) noexcept;

  /**
   * @brief Polls right-click mouse deltas and WASD/QE/Shift movement each frame.
   *
   * @param ts Frame delta duration.
   */
  void on_update(Core::TimeStep ts) noexcept;

  /**
   * @brief Handles WindowResizeEvent to update the camera's aspect ratio.
   *
   * @param e Stack-allocated Event reference.
   */
  void on_event(Core::Events::Event& e) noexcept;

  /**
   * @brief Sets the camera's world-space eye position and updates the view matrix.
   *
   * @param position New world-space eye position.
   */
  void set_position(const Math::Vec3& position) noexcept;

  /**
   * @brief Aligns FlyCamera position and orientation to match an external camera view.
   *
   * @param position World-space eye position.
   * @param forward World-space forward look direction.
   */
  void sync_from_view(const Math::Vec3& position, const Math::Vec3& forward) noexcept;

  /**
   * @brief Sets the base linear flight speed in meters per second.
   *
   * @param speed Base movement speed in m/s.
   */
  void set_speed(float speed) noexcept;

  /**
   * @brief Sets the mouse look angular sensitivity in radians per delta unit.
   *
   * @param sensitivity Mouse look sensitivity.
   */
  void set_sensitivity(float sensitivity) noexcept;

  /**
   * @brief Updates the aspect ratio from viewport dimensions and refreshes projection.
   *
   * @param width Viewport width in pixels/points (> 0).
   * @param height Viewport height in pixels/points (> 0).
   */
  void set_viewport_size(std::uint32_t width, std::uint32_t height) noexcept;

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
   * @brief Returns the camera's current world-space eye position.
   *
   * @return Const reference to m_position.
   */
  [[nodiscard]] const Math::Vec3& get_position() const noexcept;

  /**
   * @brief Returns the camera's normalized forward look direction.
   *
   * @return Const reference to m_forward.
   */
  [[nodiscard]] const Math::Vec3& get_forward() const noexcept;

  /**
   * @brief Queries whether FlyCamera free-look mode is currently engaged.
   *
   * @return true while right-click look mode is active, false otherwise.
   */
  [[nodiscard]] bool is_active() const noexcept;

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
   * @brief Recomputes m_forward, m_right, and m_up basis vectors from yaw/pitch.
   */
  void update_camera_vectors() noexcept;

  /// Vertical field of view in radians.
  float m_fov{Math::radians(60.0f)};

  /// Viewport aspect ratio (width / height).
  float m_aspect_ratio{16.0f / 9.0f};

  /// Near clipping plane distance.
  float m_near_clip{0.1f};

  /// Far clipping plane distance.
  float m_far_clip{1000.0f};

  /// World-space eye position.
  Math::Vec3 m_position{0.0f, 2.5f, 6.0f};

  /// Normalized forward look vector.
  Math::Vec3 m_forward{0.0f, 0.0f, -1.0f};

  /// Normalized local right vector.
  Math::Vec3 m_right{1.0f, 0.0f, 0.0f};

  /// Normalized local up vector.
  Math::Vec3 m_up{0.0f, 1.0f, 0.0f};

  /// Horizontal Euler yaw angle in radians (-90 deg faces -Z).
  float m_yaw{-Math::HALF_PI};

  /// Vertical Euler pitch angle in radians, clamped to [-89 deg, +89 deg].
  float m_pitch{Math::radians(-20.0f)};

  /// Base flight movement speed in meters per second.
  float m_speed{5.0f};

  /// Mouse look sensitivity in radians per hardware delta unit.
  float m_sensitivity{0.003f};

  /// True while right-click free-look and cursor lock are active.
  bool m_active{false};

  /// Cached LookAt view matrix.
  Math::Mat4x4 m_view_matrix{Math::Mat4x4::identity()};

  /// Cached Projection * View matrix.
  Math::Mat4x4 m_view_projection{Math::Mat4x4::identity()};
};

} // namespace KanVerse::Renderer::Camera
