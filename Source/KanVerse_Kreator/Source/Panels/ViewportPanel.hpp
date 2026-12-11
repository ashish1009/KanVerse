/**
 * @file ViewportPanel.hpp
 * @brief Dockable 3D Viewport panel hosting the off-screen MetalFramebuffer.
 *
 * Defines KanVerse::Kreator::AspectMode and ViewportPanel, providing ImGui::Image
 * presentation, aspect-ratio lock letterboxing, hover/focus input gating,
 * an overlay shading/grid toolbar, and a camera-synced 3D orientation gizmo.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Mat4x4.hpp>
#include <KanVerse/Math/Vec2.hpp>

#include <cstdint>

namespace KanVerse::Kreator {

/**
 * @enum AspectMode
 * @brief Viewport aspect-ratio lock modes.
 */
enum class AspectMode : std::uint8_t {
  Free = 0,
  Aspect16x9,
  Aspect16x10,
  Aspect21x9,
  Aspect4x3
};

/**
 * @class ViewportPanel
 * @brief Center dockable 3D scene viewport with overlay toolbar and orientation cube.
 */
class ViewportPanel final {
public:
  /**
   * @brief Renders the dockable `Viewport` panel and updates hover/focus/size state.
   *
   * @param color_texture_id Opaque id<MTLTexture> from MetalFramebuffer::get_color_texture().
   * @param camera_view_matrix Active camera column-major view matrix for the orientation cube.
   * @param in_out_shading_mode Active shading mode (0: Lit, 1: Normals, 2: Unlit).
   */
  void render(void* color_texture_id,
              const Math::Mat4x4& camera_view_matrix,
              std::uint32_t& in_out_shading_mode);

  /**
   * @brief Queries whether the mouse cursor is currently hovering the Viewport panel.
   */
  [[nodiscard]] bool is_hovered() const noexcept {
    return m_hovered;
  }

  /**
   * @brief Queries whether the Viewport panel currently holds keyboard/ImGui focus.
   */
  [[nodiscard]] bool is_focused() const noexcept {
    return m_focused;
  }

  /**
   * @brief Returns the target draw dimensions in logical points.
   */
  [[nodiscard]] Math::Vec2 get_content_size() const noexcept {
    return m_content_size;
  }

  /**
   * @brief Queries whether the procedural infinite grid overlay is enabled.
   */
  [[nodiscard]] bool is_grid_enabled() const noexcept {
    return m_show_grid;
  }

  /**
   * @brief Returns the currently selected AspectMode.
   */
  [[nodiscard]] AspectMode get_aspect_mode() const noexcept {
    return m_aspect_mode;
  }

private:
  void draw_overlay_toolbar(const Math::Vec2& origin,
                            std::uint32_t& in_out_shading_mode);

  void draw_orientation_cube(const Math::Vec2& top_right,
                             const Math::Mat4x4& view_matrix);

  Math::Vec2 m_content_size{1280.0f, 720.0f};
  AspectMode m_aspect_mode{AspectMode::Free};
  bool m_hovered{false};
  bool m_focused{false};
  bool m_show_grid{true};
};

} // namespace KanVerse::Kreator
