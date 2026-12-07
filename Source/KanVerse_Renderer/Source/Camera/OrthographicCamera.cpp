/**
 * @file OrthographicCamera.cpp
 * @brief Implementation of KanVerse::Renderer::Camera::OrthographicCamera.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Renderer/Camera/OrthographicCamera.hpp>

namespace KanVerse::Renderer::Camera {

OrthographicCamera::OrthographicCamera(float left,
                                       float right,
                                       float bottom,
                                       float top,
                                       float near_clip,
                                       float far_clip) noexcept {
  set_projection(left, right, bottom, top, near_clip, far_clip);
}

void OrthographicCamera::set_projection(float left,
                                        float right,
                                        float bottom,
                                        float top,
                                        float near_clip,
                                        float far_clip) noexcept {
  m_projection = Math::Mat4x4::orthographic(left, right, bottom, top, near_clip, far_clip);
  m_view_projection = m_projection * m_view_matrix;
}

void OrthographicCamera::set_position(const Math::Vec3& position) noexcept {
  m_position = position;
  recalculate_view_matrix();
}

void OrthographicCamera::set_rotation(float rotation_rad) noexcept {
  m_rotation = rotation_rad;
  recalculate_view_matrix();
}

const Math::Vec3& OrthographicCamera::get_position() const noexcept {
  return m_position;
}

float OrthographicCamera::get_rotation() const noexcept {
  return m_rotation;
}

const Math::Mat4x4& OrthographicCamera::get_view_matrix() const noexcept {
  return m_view_matrix;
}

const Math::Mat4x4& OrthographicCamera::get_view_projection() const noexcept {
  return m_view_projection;
}

void OrthographicCamera::recalculate_view_matrix() noexcept {
  const Math::Mat4x4 transform =
    Math::Mat4x4::translate(m_position) *
    Math::Mat4x4::rotate(m_rotation, Math::Vec3{0.0f, 0.0f, 1.0f});

  m_view_matrix = transform.inverse();
  m_view_projection = m_projection * m_view_matrix;
}

} // namespace KanVerse::Renderer::Camera
