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
#include <vector>

namespace KanVerse::ECS {
class Entity;
class Registry;
class SceneGraph;
} // namespace KanVerse::ECS

namespace KanVerse::Renderer::Camera {
class Camera;
} // namespace KanVerse::Renderer::Camera

namespace KanVerse::Kreator {

class CommandHistory;
struct HierarchyCreationMeshes;
class SelectionManager;
class TransformGizmo;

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
              std::uint32_t& in_out_shading_mode,
              TransformGizmo* gizmo = nullptr,
              ECS::Registry* registry = nullptr,
              const std::vector<ECS::Entity>* selection = nullptr,
              const Renderer::Camera::Camera* camera = nullptr,
              ECS::SceneGraph* scene_graph = nullptr,
              CommandHistory* command_history = nullptr,
              SelectionManager* selection_manager = nullptr,
              const HierarchyCreationMeshes* creation_meshes = nullptr);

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
   * @brief Returns the top-left screen-space origin of the rendered viewport image.
   */
  [[nodiscard]] Math::Vec2 get_image_origin() const noexcept {
    return m_image_origin;
  }

  /**
   * @brief Consumes a pending left-click entity picking request if triggered this frame.
   *
   * @param out_mouse_pos Screen-space mouse coordinates at click release.
   * @param out_multi_select True if Shift or Cmd was held during the click.
   * @return true if a pick request was pending and consumed.
   */
  [[nodiscard]] bool consume_pick_request(Math::Vec2& out_mouse_pos,
                                          bool& out_multi_select) noexcept;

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
                            std::uint32_t& in_out_shading_mode,
                            TransformGizmo* gizmo);

  void draw_orientation_cube(const Math::Vec2& top_right,
                             const Math::Mat4x4& view_matrix);

  Math::Vec2 m_content_size{1280.0f, 720.0f};
  Math::Vec2 m_image_origin{0.0f, 0.0f};
  Math::Vec2 m_pending_pick_mouse_pos{0.0f, 0.0f};
  Math::Vec2 m_right_press_pos{0.0f, 0.0f};
  AspectMode m_aspect_mode{AspectMode::Free};
  bool m_hovered{false};
  bool m_focused{false};
  bool m_show_grid{true};
  bool m_image_hovered{false};
  bool m_overlay_hovered{false};
  bool m_pick_requested{false};
  bool m_pick_multi_select{false};
  bool m_right_pressed_in_viewport{false};
};

} // namespace KanVerse::Kreator
