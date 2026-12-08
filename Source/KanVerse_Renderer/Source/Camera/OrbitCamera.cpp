/**
 * @file OrbitCamera.cpp
 * @brief Implementation of KanVerse::Renderer::Camera::OrbitCamera.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Platform/Input.hpp>
#include <KanVerse/Platform/KeyCodes.hpp>
#include <KanVerse/Platform/MouseCodes.hpp>
#include <KanVerse/Renderer/Camera/OrbitCamera.hpp>

#include <cmath>

namespace KanVerse::Renderer::Camera {

namespace {

/// Minimum allowed orbital distance from focal point (meters).
constexpr float k_min_distance = 0.5f;

/// Maximum allowed orbital distance from focal point (meters).
constexpr float k_max_distance = 500.0f;

/// Maximum pitch magnitude in degrees to prevent gimbal inversion.
constexpr float k_max_pitch_deg = 89.0f;

/// Angular sensitivity for Alt + Left Mouse Drag orbiting (radians per point).
constexpr float k_orbit_speed = 0.005f;

/// Base pan sensitivity scaled by current orbital distance.
constexpr float k_pan_speed = 0.0015f;

/// Zoom sensitivity for Alt + Right Mouse Drag.
constexpr float k_drag_zoom_speed = 0.01f;

/// Zoom sensitivity for MouseScrolledEvent.
constexpr float k_scroll_zoom_speed = 0.1f;

} // namespace

OrbitCamera::OrbitCamera(float fov_rad,
                         float aspect_ratio,
                         float near_clip,
                         float far_clip) noexcept
  : m_fov(fov_rad)
  , m_aspect_ratio(aspect_ratio > Math::EPSILON ? aspect_ratio : (16.0f / 9.0f))
  , m_near_clip(near_clip)
  , m_far_clip(far_clip) {
  recalculate_view();
  recalculate_projection();

  KV_LOG_INFO(
    "OrbitCamera initialized (FOV: {:.1f} deg, Distance: {:.1f}m, FocalPoint: [{:.1f}, {:.1f}, {:.1f}])",
    Math::degrees(m_fov),
    m_distance,
    m_focal_point.x,
    m_focal_point.y,
    m_focal_point.z);
}

void OrbitCamera::on_update(Core::TimeStep /*ts*/) noexcept {
  using Platform::Input;
  using Platform::KeyCode;
  using Platform::MouseCode;

  const auto [mouse_x, mouse_y] = Input::get_mouse_position();
  const Math::Vec2 mouse_pos{mouse_x, mouse_y};

  if (!m_has_initial_mouse) {
    m_initial_mouse_position = mouse_pos;
    m_has_initial_mouse = true;
    return;
  }

  const Math::Vec2 delta = mouse_pos - m_initial_mouse_position;
  m_initial_mouse_position = mouse_pos;

  const bool alt_pressed =
    Input::is_key_pressed(KeyCode::LeftAlt) ||
    Input::is_key_pressed(KeyCode::RightAlt);

  if (!alt_pressed) {
    return;
  }

  const bool shift_pressed =
    Input::is_key_pressed(KeyCode::LeftShift) ||
    Input::is_key_pressed(KeyCode::RightShift);

  if (Input::is_mouse_button_pressed(MouseCode::ButtonMiddle) ||
      (shift_pressed && Input::is_mouse_button_pressed(MouseCode::ButtonLeft))) {
    mouse_pan(delta);
  } else if (Input::is_mouse_button_pressed(MouseCode::ButtonLeft)) {
    mouse_orbit(delta);
  } else if (Input::is_mouse_button_pressed(MouseCode::ButtonRight)) {
    mouse_zoom(-delta.y * k_drag_zoom_speed);
  }
}

void OrbitCamera::on_event(Core::Events::Event& e) noexcept {
  Core::Events::EventDispatcher dispatcher(e);
  dispatcher.dispatch<Core::Events::MouseScrolledEvent>(
    [this](Core::Events::MouseScrolledEvent& scroll_event) {
      return on_mouse_scroll(scroll_event);
    });
  dispatcher.dispatch<Core::Events::WindowResizeEvent>(
    [this](Core::Events::WindowResizeEvent& resize_event) {
      return on_window_resize(resize_event);
    });
}

void OrbitCamera::set_viewport_size(std::uint32_t width,
                                    std::uint32_t height) noexcept {
  if (width == 0 || height == 0) {
    return;
  }

  m_aspect_ratio = static_cast<float>(width) / static_cast<float>(height);
  recalculate_projection();
}

void OrbitCamera::set_distance(float distance) noexcept {
  m_distance = Math::clamp(distance, k_min_distance, k_max_distance);
  recalculate_view();
}

void OrbitCamera::set_focal_point(const Math::Vec3& point) noexcept {
  m_focal_point = point;
  recalculate_view();
}

void OrbitCamera::frame_target(const Math::Vec3& target,
                               float distance) noexcept {
  m_focal_point = target;
  m_distance = Math::clamp(distance, k_min_distance, k_max_distance);
  recalculate_view();

  KV_LOG_TRACE("OrbitCamera framing target: [{:.1f}, {:.1f}, {:.1f}]",
               target.x,
               target.y,
               target.z);
}

const Math::Mat4x4& OrbitCamera::get_view_matrix() const noexcept {
  return m_view_matrix;
}

const Math::Mat4x4& OrbitCamera::get_view_projection() const noexcept {
  return m_view_projection;
}

Math::Frustum OrbitCamera::get_frustum() const noexcept {
  return Math::Frustum::from_view_projection(m_view_projection);
}

Math::Vec3 OrbitCamera::get_up_direction() const noexcept {
  return Math::Vec3::cross(get_right_direction(), get_forward_direction()).normalized();
}

Math::Vec3 OrbitCamera::get_right_direction() const noexcept {
  return Math::Vec3::cross(get_forward_direction(), Math::Vec3::up()).normalized();
}

Math::Vec3 OrbitCamera::get_forward_direction() const noexcept {
  const float cos_pitch = std::cos(m_pitch);
  return Math::Vec3{
    cos_pitch * std::sin(m_yaw),
    -std::sin(m_pitch),
    -cos_pitch * std::cos(m_yaw)
  }.normalized();
}

Math::Vec3 OrbitCamera::get_position() const noexcept {
  return m_focal_point - get_forward_direction() * m_distance;
}

void OrbitCamera::recalculate_view() noexcept {
  m_view_matrix = Math::Mat4x4::look_at(get_position(), m_focal_point, Math::Vec3::up());
  m_view_projection = m_projection * m_view_matrix;
}

void OrbitCamera::recalculate_projection() noexcept {
  m_projection = Math::Mat4x4::perspective(m_fov, m_aspect_ratio, m_near_clip, m_far_clip);
  m_view_projection = m_projection * m_view_matrix;
}

void OrbitCamera::mouse_orbit(const Math::Vec2& delta) noexcept {
  const float max_pitch_rad = Math::radians(k_max_pitch_deg);
  m_yaw += delta.x * k_orbit_speed;
  m_pitch = Math::clamp(m_pitch + delta.y * k_orbit_speed,
                        -max_pitch_rad,
                        max_pitch_rad);
  recalculate_view();
}

void OrbitCamera::mouse_pan(const Math::Vec2& delta) noexcept {
  const float speed = k_pan_speed * m_distance;
  m_focal_point -= get_right_direction() * (delta.x * speed);
  m_focal_point += get_up_direction() * (delta.y * speed);
  recalculate_view();
}

void OrbitCamera::mouse_zoom(float delta) noexcept {
  m_distance = Math::clamp(m_distance * std::exp(-delta),
                           k_min_distance,
                           k_max_distance);
  recalculate_view();
}

bool OrbitCamera::on_mouse_scroll(Core::Events::MouseScrolledEvent& e) noexcept {
  mouse_zoom(e.get_y_offset() * k_scroll_zoom_speed);
  return true;
}

bool OrbitCamera::on_window_resize(Core::Events::WindowResizeEvent& e) noexcept {
  set_viewport_size(e.get_width(), e.get_height());
  return false;
}

} // namespace KanVerse::Renderer::Camera
