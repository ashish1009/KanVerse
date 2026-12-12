/**
 * @file FlyCamera.cpp
 * @brief Implementation of KanVerse::Renderer::Camera::FlyCamera.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Events/ApplicationEvent.hpp>
#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Platform/Input.hpp>
#include <KanVerse/Platform/KeyCodes.hpp>
#include <KanVerse/Platform/MouseCodes.hpp>
#include <KanVerse/Renderer/Camera/FlyCamera.hpp>

#include <cmath>

namespace KanVerse::Renderer::Camera {

namespace {

/// Maximum pitch magnitude in degrees to prevent gimbal lock at +/-90 deg.
constexpr float k_max_pitch_deg = 89.0f;

/// Speed multiplier applied while holding Shift.
constexpr float k_boost_multiplier = 2.5f;

} // namespace

FlyCamera::FlyCamera(float fov_rad,
                     float aspect_ratio,
                     float near_clip,
                     float far_clip) noexcept
  : m_fov(fov_rad)
  , m_aspect_ratio(aspect_ratio > Math::EPSILON ? aspect_ratio : (16.0f / 9.0f))
  , m_near_clip(near_clip)
  , m_far_clip(far_clip) {
  update_camera_vectors();
  recalculate_view();
  recalculate_projection();

  KV_LOG_INFO("FlyCamera initialized (FOV: {:.1f} deg, Near: {:.1f}, Far: {:.1f})",
              Math::degrees(m_fov),
              m_near_clip,
              m_far_clip);
}

void FlyCamera::on_update(Core::TimeStep ts) noexcept {
  using Platform::Input;
  using Platform::KeyCode;
  using Platform::MouseCode;

  const bool alt_pressed =
    Input::is_key_pressed(KeyCode::LeftAlt) ||
    Input::is_key_pressed(KeyCode::RightAlt);

  const bool wants_fly =
    Input::is_mouse_button_pressed(MouseCode::ButtonRight) && !alt_pressed;

  if (!wants_fly) {
    if (m_active) {
      m_active = false;
      Input::set_cursor_locked(false);
      KV_LOG_TRACE("Hardware cursor unlocked.");
    }
    return;
  }

  if (!m_active) {
    m_active = true;
    Input::set_cursor_locked(true);
    // Discard stale pre-lock mouse delta so the first right-click frame never jumps.
    (void)Input::get_mouse_delta();
    KV_LOG_TRACE("Hardware cursor locked for FlyCamera navigation.");
  }

  const auto [delta_x, delta_y] = Input::get_mouse_delta();
  const float max_pitch_rad = Math::radians(k_max_pitch_deg);

  m_yaw += delta_x * m_sensitivity;
  m_pitch = Math::clamp(m_pitch - delta_y * m_sensitivity,
                        -max_pitch_rad,
                        max_pitch_rad);
  update_camera_vectors();

  float speed = m_speed;
  if (Input::is_key_pressed(KeyCode::LeftShift) ||
      Input::is_key_pressed(KeyCode::RightShift)) {
    speed *= k_boost_multiplier;
  }

  Math::Vec3 move_dir = Math::Vec3::zero();
  if (Input::is_key_pressed(KeyCode::W)) {
    move_dir += m_forward;
  }
  if (Input::is_key_pressed(KeyCode::S)) {
    move_dir -= m_forward;
  }
  if (Input::is_key_pressed(KeyCode::D)) {
    move_dir += m_right;
  }
  if (Input::is_key_pressed(KeyCode::A)) {
    move_dir -= m_right;
  }
  if (Input::is_key_pressed(KeyCode::E)) {
    move_dir += Math::Vec3::up();
  }
  if (Input::is_key_pressed(KeyCode::Q)) {
    move_dir -= Math::Vec3::up();
  }

  if (move_dir.length_squared() > Math::EPSILON) {
    m_position += move_dir.normalized() * (speed * ts.get_seconds());
  }

  recalculate_view();
}

void FlyCamera::on_event(Core::Events::Event& e) noexcept {
  Core::Events::EventDispatcher dispatcher(e);
  dispatcher.dispatch<Core::Events::WindowResizeEvent>(
    [this](Core::Events::WindowResizeEvent& resize_event) {
      set_viewport_size(resize_event.get_width(), resize_event.get_height());
      return false;
    });
}

void FlyCamera::set_position(const Math::Vec3& position) noexcept {
  m_position = position;
  recalculate_view();
}

void FlyCamera::sync_from_view(const Math::Vec3& position,
                               const Math::Vec3& forward) noexcept {
  m_position = position;
  const Math::Vec3 f = (forward.length_squared() > Math::EPSILON)
    ? forward.normalized()
    : Math::Vec3{0.0f, 0.0f, -1.0f};
  const float max_pitch_rad = Math::radians(k_max_pitch_deg);
  m_pitch = Math::clamp(std::asin(Math::clamp(f.y, -0.999f, 0.999f)),
                        -max_pitch_rad,
                        max_pitch_rad);
  m_yaw = std::atan2(f.z, f.x);
  update_camera_vectors();
  recalculate_view();
}

void FlyCamera::set_speed(float speed) noexcept {
  m_speed = (speed > 0.0f) ? speed : 0.1f;
}

void FlyCamera::set_sensitivity(float sensitivity) noexcept {
  m_sensitivity = (sensitivity > 0.0f) ? sensitivity : 0.0001f;
}

void FlyCamera::set_viewport_size(std::uint32_t width,
                                  std::uint32_t height) noexcept {
  if (width == 0 || height == 0) {
    return;
  }

  m_aspect_ratio = static_cast<float>(width) / static_cast<float>(height);
  recalculate_projection();
}

const Math::Mat4x4& FlyCamera::get_view_matrix() const noexcept {
  return m_view_matrix;
}

const Math::Mat4x4& FlyCamera::get_view_projection() const noexcept {
  return m_view_projection;
}

Math::Frustum FlyCamera::get_frustum() const noexcept {
  return Math::Frustum::from_view_projection(m_view_projection);
}

const Math::Vec3& FlyCamera::get_position() const noexcept {
  return m_position;
}

const Math::Vec3& FlyCamera::get_forward() const noexcept {
  return m_forward;
}

bool FlyCamera::is_active() const noexcept {
  return m_active;
}

void FlyCamera::recalculate_view() noexcept {
  m_view_matrix = Math::Mat4x4::look_at(m_position, m_position + m_forward, m_up);
  m_view_projection = m_projection * m_view_matrix;
}

void FlyCamera::recalculate_projection() noexcept {
  m_projection = Math::Mat4x4::perspective(m_fov, m_aspect_ratio, m_near_clip, m_far_clip);
  m_view_projection = m_projection * m_view_matrix;
}

void FlyCamera::update_camera_vectors() noexcept {
  const float cos_pitch = std::cos(m_pitch);
  m_forward = Math::Vec3{
    std::cos(m_yaw) * cos_pitch,
    std::sin(m_pitch),
    std::sin(m_yaw) * cos_pitch
  }.normalized();
  m_right = Math::Vec3::cross(m_forward, Math::Vec3::up()).normalized();
  m_up = Math::Vec3::cross(m_right, m_forward).normalized();
}

} // namespace KanVerse::Renderer::Camera
