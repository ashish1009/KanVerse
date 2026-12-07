/**
 * @file PerspectiveCamera.cpp
 * @brief Implementation of KanVerse::Renderer::Camera::PerspectiveCamera.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Renderer/Camera/PerspectiveCamera.hpp>

namespace KanVerse::Renderer::Camera {

PerspectiveCamera::PerspectiveCamera() noexcept
  : PerspectiveCamera(Math::radians(60.0f), 16.0f / 9.0f, 0.1f, 1000.0f) {}

PerspectiveCamera::PerspectiveCamera(float fov_rad,
                                     float aspect_ratio,
                                     float near_clip,
                                     float far_clip) noexcept
  : m_fov(fov_rad)
  , m_aspect_ratio(aspect_ratio > Math::EPSILON ? aspect_ratio : (16.0f / 9.0f))
  , m_near_clip(near_clip)
  , m_far_clip(far_clip) {
  recalculate_view();
  recalculate_projection();

  KV_LOG_INFO("PerspectiveCamera initialized (FOV: {:.1f} deg, Aspect: {:.3f}, Near: {:.1f}, Far: {:.1f})",
        Math::degrees(m_fov),
        m_aspect_ratio,
        m_near_clip,
        m_far_clip);
}

void PerspectiveCamera::set_position(const Math::Vec3& position) noexcept {
  m_position = position;
  recalculate_view();
}

void PerspectiveCamera::set_target(const Math::Vec3& target) noexcept {
  m_target = target;
  recalculate_view();
}

void PerspectiveCamera::set_up(const Math::Vec3& up) noexcept {
  m_up = up;
  recalculate_view();
}

void PerspectiveCamera::look_at(const Math::Vec3& eye,
                                const Math::Vec3& target,
                                const Math::Vec3& up) noexcept {
  m_position = eye;
  m_target = target;
  m_up = up;
  recalculate_view();
}

void PerspectiveCamera::set_fov(float fov_rad) noexcept {
  m_fov = fov_rad;
  recalculate_projection();
}

void PerspectiveCamera::set_near_clip(float near_clip) noexcept {
  m_near_clip = near_clip;
  recalculate_projection();
}

void PerspectiveCamera::set_far_clip(float far_clip) noexcept {
  m_far_clip = far_clip;
  recalculate_projection();
}

void PerspectiveCamera::set_viewport_size(std::uint32_t width,
                                          std::uint32_t height) noexcept {
  if (width == 0 || height == 0) {
    return;
  }

  m_aspect_ratio = static_cast<float>(width) / static_cast<float>(height);
  recalculate_projection();
  KV_LOG_TRACE("PerspectiveCamera aspect ratio updated: {:.3f}", m_aspect_ratio);
}

const Math::Vec3& PerspectiveCamera::get_position() const noexcept {
  return m_position;
}

float PerspectiveCamera::get_fov() const noexcept {
  return m_fov;
}

float PerspectiveCamera::get_near_clip() const noexcept {
  return m_near_clip;
}

float PerspectiveCamera::get_far_clip() const noexcept {
  return m_far_clip;
}

float PerspectiveCamera::get_aspect_ratio() const noexcept {
  return m_aspect_ratio;
}

const Math::Mat4x4& PerspectiveCamera::get_view_matrix() const noexcept {
  return m_view_matrix;
}

const Math::Mat4x4& PerspectiveCamera::get_view_projection() const noexcept {
  return m_view_projection;
}

void PerspectiveCamera::recalculate_projection() noexcept {
  m_projection = Math::Mat4x4::perspective(m_fov, m_aspect_ratio, m_near_clip, m_far_clip);
  m_view_projection = m_projection * m_view_matrix;
}

void PerspectiveCamera::recalculate_view() noexcept {
  m_view_matrix = Math::Mat4x4::look_at(m_position, m_target, m_up);
  m_view_projection = m_projection * m_view_matrix;
}

} // namespace KanVerse::Renderer::Camera
