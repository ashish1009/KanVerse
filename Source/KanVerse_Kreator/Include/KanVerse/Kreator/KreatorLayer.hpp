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
#include <KanVerse/Math/Geometry.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Renderer/Camera/FlyCamera.hpp>
#include <KanVerse/Renderer/Camera/OrbitCamera.hpp>
#include <KanVerse/Renderer/Metal/MetalBuffer.hpp>
#include <KanVerse/Renderer/Metal/MetalDepthState.hpp>
#include <KanVerse/Renderer/Metal/MetalDevice.hpp>
#include <KanVerse/Renderer/Metal/MetalPipeline.hpp>
#include <KanVerse/Renderer/Metal/MetalRenderer.hpp>
#include <KanVerse/Renderer/Metal/MetalSwapchain.hpp>

#include <array>
#include <cstdint>

namespace KanVerse::Kreator {

/**
 * @struct TestEntity
 * @brief Lightweight spatial test entity pairing a world position with an AABB.
 */
struct TestEntity {
  /// World-space entity center position.
  KanVerse::Math::Vec3 position{KanVerse::Math::Vec3::zero()};

  /// World-space axis-aligned bounding box for frustum culling.
  KanVerse::Math::AABB aabb{};
};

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
  ~KreatorLayer() override = default;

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
   * @brief Handles WindowResizeEvent and input events.
   *
   * @param event Stack-allocated Event reference.
   */
  void on_event(KanVerse::Core::Events::Event& event) override;

private:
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

  /// Cube vertex buffer.
  KanVerse::Renderer::Metal::MetalBuffer m_vertex_buffer;

  /// Cube index buffer.
  KanVerse::Renderer::Metal::MetalBuffer m_index_buffer;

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

  /// Test scene entities evaluated against the active camera frustum.
  std::array<TestEntity, 5> m_test_entities{};

  /// Number of test entities visible in the most recent rendered frame.
  std::uint32_t m_visible_count{0};

  /// Number of test entities culled in the most recent rendered frame.
  std::uint32_t m_culled_count{0};
};

} // namespace KanVerse::Kreator
