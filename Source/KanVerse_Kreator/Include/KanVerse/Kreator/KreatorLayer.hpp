/**
 * @file KreatorLayer.hpp
 * @brief Primary editor/viewport layer rendering the 3D Metal scene.
 *
 * Declares KanVerse::Kreator::KreatorLayer, a pure C++23 Layer owning the
 * Metal device, swapchain, renderer, shader pipeline, depth state, and
 * 3D cube geometry buffers.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Events/Event.hpp>
#include <KanVerse/Core/Layer.hpp>
#include <KanVerse/Core/TimeStep.hpp>
#include <KanVerse/ECS/ECS.hpp>
#include <KanVerse/ECS/RelationshipComponent.hpp>
#include <KanVerse/ECS/SceneGraph.hpp>
#include <KanVerse/Math/Geometry.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Renderer/Camera/FlyCamera.hpp>
#include <KanVerse/Renderer/Camera/OrbitCamera.hpp>
#include <KanVerse/Renderer/Lighting/LightData.hpp>
#include <KanVerse/Renderer/Mesh/Mesh.hpp>
#include <KanVerse/Renderer/Metal/MetalBuffer.hpp>
#include <KanVerse/Renderer/Metal/MetalDepthState.hpp>
#include <KanVerse/Renderer/Metal/MetalDevice.hpp>
#include <KanVerse/Renderer/Metal/MetalFramebuffer.hpp>
#include <KanVerse/Renderer/Metal/MetalPipeline.hpp>
#include <KanVerse/Renderer/Metal/MetalRenderer.hpp>
#include <KanVerse/Renderer/Metal/MetalSwapchain.hpp>
#include <KanVerse/Renderer/Metal/MetalTexture.hpp>
#include <KanVerse/Renderer/Metal/ShadowPass.hpp>
#include <KanVerse/Renderer/Renderer2D.hpp>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace KanVerse::Platform {
class IWindow;
} // namespace KanVerse::Platform

namespace KanVerse::UI {
class ImGuiLayer;
} // namespace KanVerse::UI

namespace KanVerse::Physics {
class PhysicsWorld;
} // namespace KanVerse::Physics

namespace KanVerse::Kreator {

class CommandHistory;
class ConsolePanel;
class InspectorPanel;
class ModeManager;
class NodeEditorPanel;
class ProfilerPanel;
struct ProjectMetadata;
class SceneHierarchyPanel;
class SelectionManager;
class TransformGizmo;
class ViewportPanel;

namespace UI {
class EditorTitleBar;
class WelcomeScreen;
} // namespace UI

/**
 * @class KreatorLayer
 * @brief Primary viewport layer driving 3D Metal rendering and telemetry.
 */
class KreatorLayer final : public KanVerse::Core::Layer {
public:
  /**
   * @brief Constructs KreatorLayer bound to the host window's native handle.
   *
   * @param native_window_handle Opaque NSWindow* handle from IWindow::get_native_handle().
   */
  explicit KreatorLayer(void* native_window_handle);

  /**
   * @brief Default destructor releasing owned Metal resources via RAII.
   */
  ~KreatorLayer() override;

  /**
   * @brief Logs layer attachment.
   */
  void on_attach() override;

  /**
   * @brief Logs layer detachment.
   */
  void on_detach() override;

  /**
   * @brief Emplaces transient frame data and logs 1-second telemetry.
   *
   * @param ts Frame delta duration.
   */
  void on_update(KanVerse::Core::TimeStep ts) override;

  /**
   * @brief Encodes and submits the rotating 3D cube render pass.
   */
  void on_render() override;

  /**
   * @brief Renders Dear ImGui engine telemetry and demo window toggle.
   */
  void on_imgui_render() override;

  /**
   * @brief Binds the overlay ImGuiLayer used to bracket UI draw submission.
   *
   * @param imgui_layer Non-owning pointer to the active ImGuiLayer.
   */
  void set_imgui_layer(KanVerse::UI::ImGuiLayer* imgui_layer) noexcept {
    m_imgui_layer = imgui_layer;
  }

  /**
   * @brief Binds the host OS window used by the custom borderless title bar.
   *
   * @param window Non-owning pointer to the active IWindow.
   */
  void set_window(KanVerse::Platform::IWindow* window) noexcept {
    m_window = window;
  }

  /**
   * @brief Returns the opaque Metal device handle for UI backend setup.
   *
   * @return Opaque id<MTLDevice> pointer.
   */
  [[nodiscard]] void* get_native_metal_device() const noexcept {
    return m_device.get_native_device();
  }

  /**
   * @brief Handles WindowResizeEvent and input events.
   *
   * @param event Stack-allocated Event reference.
   */
  void on_event(KanVerse::Core::Events::Event& event) override;

private:
  void clear_active_scene();
  void populate_physics_playground_scene();
  void rebind_loaded_meshes();
  void open_project(const ProjectMetadata& project);
  void save_scene();
  void save_scene_as();
  void open_scene_dialog();
  void sync_ecs_to_physics();
  void sync_physics_to_ecs();

  /// Metal GPU device and master command queue.
  KanVerse::Renderer::Metal::MetalDevice m_device;

  /// CAMetalLayer swapchain bound to MacWindow.
  KanVerse::Renderer::Metal::MetalSwapchain m_swapchain;

  /// Metal render pass encoder and telemetry tracker.
  KanVerse::Renderer::Metal::MetalRenderer m_renderer;

  /// Compiled MSL basic shader PSO.
  KanVerse::Renderer::Metal::MetalPipeline m_pipeline;

  /// Depth-stencil state for 3D occlusion.
  KanVerse::Renderer::Metal::MetalDepthState m_depth_state;

  /// Offscreen 2048x2048 directional shadow map pass.
  KanVerse::Renderer::ShadowPass m_shadow_pass;

  /// Off-screen BGRA8Unorm + Depth32Float viewport framebuffer.
  KanVerse::Renderer::MetalFramebuffer m_viewport_framebuffer;

  /// Procedural cube mesh shared by hierarchy entities.
  std::shared_ptr<KanVerse::Renderer::Mesh::Mesh> m_cube_mesh;

  /// Procedural ground plane mesh.
  std::shared_ptr<KanVerse::Renderer::Mesh::Mesh> m_plane_mesh;

  /// Procedural sphere mesh.
  std::shared_ptr<KanVerse::Renderer::Mesh::Mesh> m_sphere_mesh;

  /// Procedural torus mesh.
  std::shared_ptr<KanVerse::Renderer::Mesh::Mesh> m_torus_mesh;

  /// Procedural cylinder mesh.
  std::shared_ptr<KanVerse::Renderer::Mesh::Mesh> m_cylinder_mesh;

  /// 1x1 white fallback Texture2D for untextured meshes.
  std::shared_ptr<KanVerse::Renderer::Texture2D> m_white_texture;

  /// 256x256 procedural checkerboard Texture2D.
  std::shared_ptr<KanVerse::Renderer::Texture2D> m_checkerboard_texture;

  /// Active ECS scene registry managing entities and component pools.
  KanVerse::ECS::Registry m_registry;

  /// Hierarchical parent-child scene graph and dirty-flag transform solver.
  KanVerse::ECS::SceneGraph m_scene_graph{m_registry};

  /// Active DCC-style orbit camera driving the viewport projection and view.
  KanVerse::Renderer::Camera::OrbitCamera m_camera;

  /// First-person 6-DOF noclip camera for right-click free-flight navigation.
  KanVerse::Renderer::Camera::FlyCamera m_fly_camera;

  /// Selects which camera provides the active view-projection matrix.
  bool m_use_fly_camera{false};

  /// Accumulator for 1-second console telemetry logging.
  double m_log_accumulator_seconds{0.0};

  /// Current accumulated rotation angle of the 3D cube in radians.
  float m_cube_angle{0.0f};

  /// Current cube angular velocity multiplier (modulated by Input polling).
  float m_rotation_speed{1.0f};

  /// Edge-trigger state for the F-key target framing shortcut.
  bool m_frame_key_was_pressed{false};

  /// Number of scene entities rendered in the most recent frame.
  std::uint32_t m_visible_count{0};

  /// Number of scene entities culled in the most recent frame.
  std::uint32_t m_culled_count{0};

  /// Viewport shading debug mode (0: Shaded, 1: Normals, 2: Unlit, 3: Shadow Depth).
  std::uint32_t m_render_debug_mode{0};

  /// Non-owning pointer to the active Dear ImGui overlay layer.
  KanVerse::UI::ImGuiLayer* m_imgui_layer{nullptr};

  /// Non-owning pointer to the host OS window for title bar drag/zoom.
  KanVerse::Platform::IWindow* m_window{nullptr};

  /// Custom 38px borderless obsidian title bar.
  std::unique_ptr<UI::EditorTitleBar> m_title_bar;

  /// Studio Welcome Screen modal shown when no project is loaded.
  std::unique_ptr<UI::WelcomeScreen> m_welcome_screen;

  /// Dockable center 3D Viewport panel hosting the off-screen framebuffer.
  std::unique_ptr<ViewportPanel> m_viewport_panel;

  /// Dockable Entity Inspector panel.
  std::unique_ptr<InspectorPanel> m_inspector_panel;

  /// Dockable visual node graph editor panel.
  std::unique_ptr<NodeEditorPanel> m_node_editor_panel;

  /// Dockable telemetry profiler panel.
  std::unique_ptr<ProfilerPanel> m_profiler_panel;

  /// Dockable severity-filtered console log panel.
  std::unique_ptr<ConsolePanel> m_console_panel;

  /// Dockable Scene Hierarchy outliner panel.
  std::unique_ptr<SceneHierarchyPanel> m_scene_hierarchy_panel;

  /// Active editor entity selection state shared across Viewport, Hierarchy, and Inspector.
  std::unique_ptr<SelectionManager> m_selection_manager;

  /// Bounded 200-depth Undo/Redo command history.
  std::unique_ptr<CommandHistory> m_command_history;

  /// Multi-mode execution state machine (Editor, Simulator, Running).
  std::unique_ptr<ModeManager> m_mode_manager;

  /// 3D rigid body physics simulation world.
  std::unique_ptr<KanVerse::Physics::PhysicsWorld> m_physics_world;

  /// Interactive 3D Translate/Rotate/Scale gizmo controller.
  std::unique_ptr<TransformGizmo> m_transform_gizmo;

  /// CPU-side MeshData cache keyed by vertex buffer pointer for narrow-phase ray picking.
  std::vector<std::pair<const KanVerse::Renderer::Metal::MetalBuffer*,
                        KanVerse::Renderer::Mesh::MeshData>> m_mesh_data_cache;

  /// Active project display name shown in EditorTitleBar.
  std::string m_active_project_name{"KanVerse Kreator"};

  /// Active project root directory on disk.
  std::filesystem::path m_active_project_root{};

  /// Active `.kan` scene path on disk (empty if unsaved).
  std::filesystem::path m_active_scene_path{};

  /// Active scene display filename shown in EditorTitleBar.
  std::string m_active_scene_name{"MainScene.kan"};

  /// True when the active scene has unsaved edits.
  bool m_is_scene_dirty{false};

  /// Suppresses dirty-flag marking while clearing or deserializing scenes.
  bool m_suppress_dirty_tracking{false};

  /// Controls whether the Studio Welcome Screen modal is displayed.
  bool m_show_welcome_screen{true};

  /// Toggles Dear ImGui's built-in demo window.
  bool m_show_demo_window{false};

  /// Controls visibility of the dockable Profiler panel.
  bool m_show_profiler_panel{true};

  /// Controls visibility of the dockable Console panel.
  bool m_show_console_panel{true};

  /// Tracks previous EditorTitleBar Play/Pause states to sync ModeManager transitions.
  bool m_prev_title_playing{false};
  bool m_prev_title_paused{false};
};

} // namespace KanVerse::Kreator
