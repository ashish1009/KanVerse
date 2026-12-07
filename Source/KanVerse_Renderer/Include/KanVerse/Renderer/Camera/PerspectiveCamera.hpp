/**
 * @file PerspectiveCamera.hpp
 * @brief 3D perspective camera with Metal [0, 1] depth and LookAt view matrix.
 *
 * Defines KanVerse::Renderer::Camera::PerspectiveCamera, managing vertical FOV,
 * aspect ratio, near/far clip planes, and cached view-projection matrices.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Renderer/Camera/Camera.hpp>

#include <cstdint>

namespace KanVerse::Renderer::Camera {

/**
 * @class PerspectiveCamera
 * @brief 3D perspective projection camera with LookAt view transform.
 */
class PerspectiveCamera final : public Camera {
public:
  /**
   * @brief Constructs a default 60-degree, 16:9 perspective camera (0.1 to 1000.0).
   */
  PerspectiveCamera() noexcept;

  /**
   * @brief Constructs a PerspectiveCamera with explicit frustum parameters.
   *
   * @param fov_rad Vertical field of view in radians.
   * @param aspect_ratio Viewport width divided by height.
   * @param near_clip Positive distance to the near clipping plane.
   * @param far_clip Positive distance to the far clipping plane.
   */
  PerspectiveCamera(float fov_rad,
                    float aspect_ratio,
                    float near_clip,
                    float far_clip) noexcept;

  /**
   * @brief Sets the camera world-space eye position and updates the view matrix.
   *
   * @param position New eye position.
   */
  void set_position(const Math::Vec3& position) noexcept;

  /**
   * @brief Sets the world-space look target and updates the view matrix.
   *
   * @param target New look-at target point.
   */
  void set_target(const Math::Vec3& target) noexcept;

  /**
   * @brief Sets the world-space up reference vector and updates the view matrix.
   *
   * @param up Normalized up direction vector.
   */
  void set_up(const Math::Vec3& up) noexcept;

  /**
   * @brief Orients the camera from `eye` toward `target` with `up` reference.
   *
   * @param eye Camera world-space position.
   * @param target World-space point to look at.
   * @param up World-space up vector (defaults to Vec3::up()).
   */
  void look_at(const Math::Vec3& eye,
               const Math::Vec3& target,
               const Math::Vec3& up = Math::Vec3::up()) noexcept;

  /**
   * @brief Updates the vertical field of view and recalculates projection.
   *
   * @param fov_rad Vertical field of view in radians.
   */
  void set_fov(float fov_rad) noexcept;

  /**
   * @brief Updates the near clipping plane distance and recalculates projection.
   *
   * @param near_clip Positive near clip distance.
   */
  void set_near_clip(float near_clip) noexcept;

  /**
   * @brief Updates the far clipping plane distance and recalculates projection.
   *
   * @param far_clip Positive far clip distance (> near_clip).
   */
  void set_far_clip(float far_clip) noexcept;

  /**
   * @brief Updates the aspect ratio from viewport pixel/point dimensions.
   *
   * @param width Viewport width (> 0).
   * @param height Viewport height (> 0).
   */
  void set_viewport_size(std::uint32_t width, std::uint32_t height) noexcept;

  /**
   * @brief Returns the current world-space eye position.
   *
   * @return Const reference to m_position.
   */
  [[nodiscard]] const Math::Vec3& get_position() const noexcept;

  /**
   * @brief Returns the vertical field of view in radians.
   *
   * @return Vertical FOV in radians.
   */
  [[nodiscard]] float get_fov() const noexcept;

  /**
   * @brief Returns the near clipping plane distance.
   *
   * @return Near clip distance.
   */
  [[nodiscard]] float get_near_clip() const noexcept;

  /**
   * @brief Returns the far clipping plane distance.
   *
   * @return Far clip distance.
   */
  [[nodiscard]] float get_far_clip() const noexcept;

  /**
   * @brief Returns the current aspect ratio (width / height).
   *
   * @return Viewport aspect ratio.
   */
  [[nodiscard]] float get_aspect_ratio() const noexcept;

  /**
   * @brief Returns the cached column-major 4x4 view matrix.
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

private:
  /**
   * @brief Recomputes m_projection and m_view_projection.
   */
  void recalculate_projection() noexcept;

  /**
   * @brief Recomputes m_view_matrix and m_view_projection.
   */
  void recalculate_view() noexcept;

  /// Vertical field of view in radians.
  float m_fov{Math::radians(60.0f)};

  /// Viewport aspect ratio (width / height).
  float m_aspect_ratio{16.0f / 9.0f};

  /// Near clipping plane distance.
  float m_near_clip{0.1f};

  /// Far clipping plane distance.
  float m_far_clip{1000.0f};

  /// World-space camera eye position.
  Math::Vec3 m_position{0.0f, 0.0f, 3.0f};

  /// World-space look-at target position.
  Math::Vec3 m_target{0.0f, 0.0f, 0.0f};

  /// World-space up reference vector.
  Math::Vec3 m_up{Math::Vec3::up()};

  /// Cached column-major view matrix.
  Math::Mat4x4 m_view_matrix{Math::Mat4x4::identity()};

  /// Cached combined Projection * View matrix.
  Math::Mat4x4 m_view_projection{Math::Mat4x4::identity()};
};

} // namespace KanVerse::Renderer::Camera
