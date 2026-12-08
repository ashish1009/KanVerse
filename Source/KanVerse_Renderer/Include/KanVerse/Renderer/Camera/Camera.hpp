/**
 * @file Camera.hpp
 * @brief Abstract base camera holding the projection matrix.
 *
 * Defines KanVerse::Renderer::Camera::Camera, providing a uniform projection
 * contract for PerspectiveCamera and OrthographicCamera.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Geometry.hpp>
#include <KanVerse/Math/Mat4x4.hpp>

namespace KanVerse::Renderer::Camera {

/**
 * @class Camera
 * @brief Base class storing a column-major projection matrix.
 */
class Camera {
public:
  /**
   * @brief Default-constructs a Camera with an identity projection matrix.
   */
  Camera() noexcept = default;

  /**
   * @brief Constructs a Camera with an explicit projection matrix.
   *
   * @param projection Column-major 4x4 projection matrix.
   */
  explicit Camera(const Math::Mat4x4& projection) noexcept
    : m_projection(projection) {}

  /**
   * @brief Virtual destructor for safe polymorphic camera storage.
   */
  virtual ~Camera() = default;

  /**
   * @brief Returns the camera's column-major 4x4 projection matrix.
   *
   * @return Const reference to m_projection.
   */
  [[nodiscard]] const Math::Mat4x4& get_projection() const noexcept {
    return m_projection;
  }

  /**
   * @brief Extracts the 6-plane view frustum from the camera's active matrix.
   *
   * @return Frustum derived from the view-projection (or projection) matrix.
   */
  [[nodiscard]] virtual Math::Frustum get_frustum() const noexcept {
    return Math::Frustum::from_view_projection(m_projection);
  }

protected:
  /// Column-major 4x4 projection matrix (Metal [0, 1] NDC depth).
  Math::Mat4x4 m_projection{Math::Mat4x4::identity()};
};

} // namespace KanVerse::Renderer::Camera
