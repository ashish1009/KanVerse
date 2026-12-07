/**
 * @file OrthographicCamera.hpp
 * @brief 2D/isometric orthographic camera matching Metal [0, 1] depth bounds.
 *
 * Defines KanVerse::Renderer::Camera::OrthographicCamera for 2D rendering,
 * HUD overlays, and orthographic viewport projections.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Renderer/Camera/Camera.hpp>

namespace KanVerse::Renderer::Camera {

/**
 * @class OrthographicCamera
 * @brief Orthographic projection camera with 2D translation and Z-rotation.
 */
class OrthographicCamera final : public Camera {
public:
  /**
   * @brief Constructs an OrthographicCamera with explicit frustum bounds.
   *
   * @param left Left clipping plane coordinate.
   * @param right Right clipping plane coordinate.
   * @param bottom Bottom clipping plane coordinate.
   * @param top Top clipping plane coordinate.
   * @param near_clip Near clipping plane distance (defaults to -1.0f).
   * @param far_clip Far clipping plane distance (defaults to 1.0f).
   */
  OrthographicCamera(float left,
                     float right,
                     float bottom,
                     float top,
                     float near_clip = -1.0f,
                     float far_clip = 1.0f) noexcept;

  /**
   * @brief Updates the orthographic frustum bounds and recalculates projection.
   *
   * @param left Left clipping plane coordinate.
   * @param right Right clipping plane coordinate.
   * @param bottom Bottom clipping plane coordinate.
   * @param top Top clipping plane coordinate.
   * @param near_clip Near clipping plane distance.
   * @param far_clip Far clipping plane distance.
   */
  void set_projection(float left,
                      float right,
                      float bottom,
                      float top,
                      float near_clip = -1.0f,
                      float far_clip = 1.0f) noexcept;

  /**
   * @brief Sets the camera position and recalculates the view matrix.
   *
   * @param position World-space camera position.
   */
  void set_position(const Math::Vec3& position) noexcept;

  /**
   * @brief Sets the Z-axis roll rotation in radians and recalculates view.
   *
   * @param rotation_rad Rotation angle around Z in radians.
   */
  void set_rotation(float rotation_rad) noexcept;

  /**
   * @brief Returns the current camera world-space position.
   *
   * @return Const reference to m_position.
   */
  [[nodiscard]] const Math::Vec3& get_position() const noexcept;

  /**
   * @brief Returns the Z-axis rotation in radians.
   *
   * @return Rotation angle in radians.
   */
  [[nodiscard]] float get_rotation() const noexcept;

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
   * @brief Recomputes m_view_matrix and m_view_projection from position & rotation.
   */
  void recalculate_view_matrix() noexcept;

  /// World-space camera position.
  Math::Vec3 m_position{0.0f, 0.0f, 0.0f};

  /// Z-axis rotation angle in radians.
  float m_rotation{0.0f};

  /// Cached column-major view matrix.
  Math::Mat4x4 m_view_matrix{Math::Mat4x4::identity()};

  /// Cached combined Projection * View matrix.
  Math::Mat4x4 m_view_projection{Math::Mat4x4::identity()};
};

} // namespace KanVerse::Renderer::Camera
