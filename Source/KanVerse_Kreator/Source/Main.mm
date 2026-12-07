/**
 * @file Main.mm
 * @brief Programmatic macOS application entry point for KanVerse_Kreator.
 *
 * Bootstraps NSApplication without Storyboard or XIB resources, creates the
 * primary 1280x720 KanVerse::Platform::MacWindow viewport, and delegates
 * all Phase 1 engine subsystems to KanVerse::Core::EngineContext.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#import <Cocoa/Cocoa.h>

#include <KanVerse/Core/Assert.hpp>
#include <KanVerse/Core/EngineContext.hpp>
#include <KanVerse/Core/Events/ApplicationEvent.hpp>
#include <KanVerse/Core/Events/Event.hpp>
#include <KanVerse/Core/Events/KeyEvent.hpp>
#include <KanVerse/Core/Events/MouseEvent.hpp>
#include <KanVerse/Core/Layer.hpp>
#include <KanVerse/Core/LayerStack.hpp>
#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Core/TimeStep.hpp>
#include <KanVerse/Core/UUID.hpp>
#include <KanVerse/Core/Version.hpp>
#include <KanVerse/Math/Math.hpp>
#include <KanVerse/Platform/Mac/MacWindow.hpp>
#include <KanVerse/Platform/Window.hpp>
#include <KanVerse/Renderer/Metal/MetalBuffer.hpp>
#include <KanVerse/Renderer/Metal/MetalDepthState.hpp>
#include <KanVerse/Renderer/Metal/MetalDevice.hpp>
#include <KanVerse/Renderer/Metal/MetalPipeline.hpp>
#include <KanVerse/Renderer/Metal/MetalRenderer.hpp>
#include <KanVerse/Renderer/Metal/MetalSwapchain.hpp>
#include <KanVerse/Renderer/Shaders/BasicShaderSource.hpp>
#include <KanVerse/Renderer/VertexLayout.hpp>

#include <cassert>
#include <cmath>
#include <cstdint>
#include <memory>
#include <unordered_set>

/**
 * @class KanVerseAppDelegate
 * @brief Cocoa NSApplicationDelegate managing the Kreator application lifecycle.
 *
 * Owns the main viewport window via RAII and configures clean process
 * termination when the last window closes.
 */
@interface KanVerseAppDelegate : NSObject <NSApplicationDelegate> {
@private
  /// RAII-owned primary viewport window instance.
  std::unique_ptr<KanVerse::Platform::IWindow> m_window;
}

/**
 * @brief Initializes the main menu, startup logs, and primary viewport window.
 */
- (void)initializeViewport;

/**
 * @brief Returns a non-owning pointer to the primary viewport window.
 *
 * @return Non-owning IWindow* managed by the application delegate.
 */
- (KanVerse::Platform::IWindow*)mainWindow;

@end

@implementation KanVerseAppDelegate

- (KanVerse::Platform::IWindow*)mainWindow {
  return m_window.get();
}

/**
 * @brief Constructs and assigns the programmatic Cocoa main menu bar.
 *
 * Creates the root NSMenu and application submenu with a "Quit KanVerse Kreator"
 * item bound to Cmd+Q (@selector(terminate:)) without Storyboard or XIB resources.
 */
- (void)setupMainMenu {
  NSMenu* mainMenu = [[NSMenu alloc] init];
  NSMenuItem* appMenuItem = [[NSMenuItem alloc] init];
  NSMenu* appMenu = [[NSMenu alloc] init];

  NSMenuItem* quitMenuItem = [[NSMenuItem alloc] initWithTitle:@"Quit KanVerse Kreator"
                                                        action:@selector(terminate:)
                                                 keyEquivalent:@"q"];
  [appMenu addItem:quitMenuItem];

  [appMenuItem setSubmenu:appMenu];
  [mainMenu addItem:appMenuItem];
  [NSApp setMainMenu:mainMenu];
}

- (void)initializeViewport {
  if (m_window != nullptr) {
    return;
  }

  [self setupMainMenu];

  KV_LOG_INFO("Starting {} v{}",
        KanVerse::Core::get_engine_name(),
        KanVerse::Core::get_version_string());

  m_window = std::make_unique<KanVerse::Platform::MacWindow>(
    "KanVerse Kreator - Viewport",
    1280,
    720);

  if (@available(macOS 14.0, *)) {
    [NSApp activate];
  } else {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    [NSApp activateIgnoringOtherApps:YES];
#pragma clang diagnostic pop
  }
}

- (void)applicationDidFinishLaunching:(NSNotification*)notification {
  (void)notification;
  [self initializeViewport];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender {
  (void)sender;
  return YES;
}

- (void)applicationWillTerminate:(NSNotification*)notification {
  (void)notification;
  KV_LOG_INFO("Shutting down {}", KanVerse::Core::get_engine_name());
  m_window.reset();
}

@end

/**
 * @brief Native macOS entry point for KanVerse_Kreator.
 *
 * Configures NSApplication, instantiates EngineContext, verifies allocator
 * invariants, and runs the frame-paced render loop until window close.
 *
 * @param argc Command-line argument count.
 * @param argv Command-line argument vector.
 * @return Process exit status code (0 on clean termination).
 */
int main(int argc, const char* argv[]) {
  (void)argc;
  (void)argv;

  @autoreleasepool {
    NSApplication* app = [NSApplication sharedApplication];
    [app setActivationPolicy:NSApplicationActivationPolicyRegular];

    KanVerseAppDelegate* delegate = [[KanVerseAppDelegate alloc] init];
    [app setDelegate:delegate];
    [app finishLaunching];
    [delegate initializeViewport];

    KanVerse::Platform::IWindow* window = [delegate mainWindow];
    if (window == nullptr) {
      return 1;
    }

    KanVerse::Core::EngineConfig config{};
    config.window_width = 1280;
    config.window_height = 720;
    config.window_title = "KanVerse Kreator - Interactive Event Loop";
    config.target_fps = 60.0;
    config.transient_arena_size = 64UZ * 1024UZ * 1024UZ;

    window->set_title(config.window_title);

    KanVerse::Core::EngineContext engine(config);

    KanVerse::Renderer::Metal::MetalDevice metal_device;
    KanVerse::Renderer::Metal::MetalSwapchain swapchain(
      metal_device,
      window->get_native_handle());
    KanVerse::Renderer::Metal::MetalRenderer renderer(metal_device, swapchain);

    window->set_event_callback([&](KanVerse::Core::Events::Event& e) {
      KanVerse::Core::Events::EventDispatcher dispatcher(e);
      dispatcher.dispatch<KanVerse::Core::Events::WindowCloseEvent>([&](auto&) {
        KV_LOG_INFO("WindowCloseEvent received. Exiting run loop.");
        engine.request_shutdown();
        return true;
      });
      dispatcher.dispatch<KanVerse::Core::Events::WindowResizeEvent>([&](auto& resize_event) {
        KV_LOG_TRACE("Window resized: {}x{}", resize_event.get_width(), resize_event.get_height());
        swapchain.resize(resize_event.get_width(), resize_event.get_height());
        return true;
      });
      dispatcher.dispatch<KanVerse::Core::Events::KeyPressedEvent>([&](auto& key_event) {
        KV_LOG_TRACE("Key pressed: {}", key_event.get_key_code());
        return false;
      });
    });
    KanVerse::Renderer::Metal::MetalPipeline pipeline(
      metal_device,
      KanVerse::Renderer::Shaders::k_basic_shader_source);
    assert(pipeline.is_valid());

    KanVerse::Renderer::Metal::MetalDepthState depth_state(metal_device, true);
    assert(depth_state.get_native_depth_state() != nullptr);

    /**
     * @struct TransformUniforms
     * @brief 64-byte MVP uniform payload bound to vertex shader buffer(1).
     */
    struct alignas(16) TransformUniforms {
      /// Combined Model-View-Projection matrix.
      KanVerse::Math::Mat4x4 mvp{};
    };
    static_assert(sizeof(TransformUniforms) == 64, "TransformUniforms must be 64 bytes");

    using KanVerse::Math::Vec3;
    using KanVerse::Math::Vec4;
    const KanVerse::Renderer::Vertex cube_vertices[] = {
      // Front face (+Z, Red)
      { Vec3{-0.5f, -0.5f,  0.5f}, Vec4{0.95f, 0.25f, 0.25f, 1.0f} },
      { Vec3{ 0.5f, -0.5f,  0.5f}, Vec4{0.95f, 0.35f, 0.25f, 1.0f} },
      { Vec3{ 0.5f,  0.5f,  0.5f}, Vec4{1.00f, 0.45f, 0.30f, 1.0f} },
      { Vec3{-0.5f,  0.5f,  0.5f}, Vec4{0.90f, 0.20f, 0.20f, 1.0f} },
      // Back face (-Z, Cyan)
      { Vec3{ 0.5f, -0.5f, -0.5f}, Vec4{0.15f, 0.80f, 0.90f, 1.0f} },
      { Vec3{-0.5f, -0.5f, -0.5f}, Vec4{0.15f, 0.85f, 0.95f, 1.0f} },
      { Vec3{-0.5f,  0.5f, -0.5f}, Vec4{0.25f, 0.90f, 1.00f, 1.0f} },
      { Vec3{ 0.5f,  0.5f, -0.5f}, Vec4{0.10f, 0.75f, 0.85f, 1.0f} },
      // Left face (-X, Green)
      { Vec3{-0.5f, -0.5f, -0.5f}, Vec4{0.20f, 0.85f, 0.35f, 1.0f} },
      { Vec3{-0.5f, -0.5f,  0.5f}, Vec4{0.25f, 0.90f, 0.40f, 1.0f} },
      { Vec3{-0.5f,  0.5f,  0.5f}, Vec4{0.35f, 0.95f, 0.45f, 1.0f} },
      { Vec3{-0.5f,  0.5f, -0.5f}, Vec4{0.15f, 0.80f, 0.30f, 1.0f} },
      // Right face (+X, Magenta)
      { Vec3{ 0.5f, -0.5f,  0.5f}, Vec4{0.85f, 0.25f, 0.85f, 1.0f} },
      { Vec3{ 0.5f, -0.5f, -0.5f}, Vec4{0.90f, 0.30f, 0.90f, 1.0f} },
      { Vec3{ 0.5f,  0.5f, -0.5f}, Vec4{0.95f, 0.40f, 0.95f, 1.0f} },
      { Vec3{ 0.5f,  0.5f,  0.5f}, Vec4{0.80f, 0.20f, 0.80f, 1.0f} },
      // Top face (+Y, Yellow)
      { Vec3{-0.5f,  0.5f,  0.5f}, Vec4{0.95f, 0.85f, 0.20f, 1.0f} },
      { Vec3{ 0.5f,  0.5f,  0.5f}, Vec4{1.00f, 0.90f, 0.25f, 1.0f} },
      { Vec3{ 0.5f,  0.5f, -0.5f}, Vec4{1.00f, 0.95f, 0.35f, 1.0f} },
      { Vec3{-0.5f,  0.5f, -0.5f}, Vec4{0.90f, 0.80f, 0.15f, 1.0f} },
      // Bottom face (-Y, Blue)
      { Vec3{-0.5f, -0.5f, -0.5f}, Vec4{0.20f, 0.40f, 0.95f, 1.0f} },
      { Vec3{ 0.5f, -0.5f, -0.5f}, Vec4{0.25f, 0.45f, 1.00f, 1.0f} },
      { Vec3{ 0.5f, -0.5f,  0.5f}, Vec4{0.35f, 0.55f, 1.00f, 1.0f} },
      { Vec3{-0.5f, -0.5f,  0.5f}, Vec4{0.15f, 0.35f, 0.90f, 1.0f} }
    };

    const std::uint16_t cube_indices[] = {
       0,  1,  2,   0,  2,  3, // Front
       4,  5,  6,   4,  6,  7, // Back
       8,  9, 10,   8, 10, 11, // Left
      12, 13, 14,  12, 14, 15, // Right
      16, 17, 18,  16, 18, 19, // Top
      20, 21, 22,  20, 22, 23  // Bottom
    };

    KanVerse::Renderer::Metal::MetalBuffer vertex_buffer(
      metal_device,
      cube_vertices,
      sizeof(cube_vertices),
      KanVerse::Renderer::Metal::BufferType::Vertex);
    assert(vertex_buffer.get_native_buffer() != nullptr);

    KanVerse::Renderer::Metal::MetalBuffer index_buffer(
      metal_device,
      cube_indices,
      sizeof(cube_indices),
      KanVerse::Renderer::Metal::BufferType::Index);
    assert(index_buffer.get_native_buffer() != nullptr);

    // Startup sanity check: 64-byte alignment, arena reset, and O(1) pool block reuse.
    {
      auto& arena = engine.get_frame_arena();
      auto& pool = engine.get_entity_pool();

      void* unaligned_probe = arena.allocate(1, 1);
      void* aligned_probe = arena.allocate(64, 64);
      assert(unaligned_probe != nullptr);
      assert(aligned_probe != nullptr);
      assert((reinterpret_cast<std::uintptr_t>(aligned_probe) % 64) == 0);
      arena.reset();
      assert(arena.get_allocated_bytes() == 0);

      void* block_a = pool.allocate_block();
      assert(block_a != nullptr);
      assert(pool.get_active_count() == 1);
      pool.free_block(block_a);
      assert(pool.get_active_count() == 0);
      void* block_b = pool.allocate_block();
      assert(block_b == block_a);
      pool.free_block(block_b);
      assert(pool.get_active_count() == 0);
    }

    // Startup verification: SIMD vector sizes, alignments, cross product, and normalization.
    {
      using namespace KanVerse::Math;
      static_assert(sizeof(Vec2) == 8, "Vec2 must be 8 bytes");
      static_assert(sizeof(Vec3) == 16, "Vec3 must be 16 bytes");
      static_assert(sizeof(Vec4) == 16, "Vec4 must be 16 bytes");
      static_assert(alignof(Vec4) == 16, "Vec4 must be 16-byte aligned");

      const Vec3 right = Vec3::right();
      const Vec3 up = Vec3::up();
      const Vec3 cross_result = Vec3::cross(right, up);
      assert(approx_equal(cross_result.x, 0.0f));
      assert(approx_equal(cross_result.y, 0.0f));
      assert(approx_equal(cross_result.z, 1.0f));

      const Vec3 norm_vec = Vec3{3.0f, 4.0f, 0.0f}.normalized();
      assert(approx_equal(norm_vec.length(), 1.0f));
      assert(approx_equal(Vec4::dot(Vec4{1.0f, 2.0f, 3.0f, 4.0f}, Vec4{2.0f, 3.0f, 4.0f, 5.0f}), 40.0f));

      KV_LOG_INFO("Vector math subsystem verified: Vec2, Vec3, Vec4 SIMD checks passed.");
    }

    // Startup verification: Mat4x4 layout, analytical inverse, perspective, and look_at.
    {
      using namespace KanVerse::Math;
      static_assert(sizeof(Mat4x4) == 64, "Mat4x4 must be exactly 64 bytes");
      static_assert(alignof(Mat4x4) == 16, "Mat4x4 must be 16-byte aligned");

      const Mat4x4 T = Mat4x4::translate(Vec3{10.0f, -5.0f, 2.5f});
      const Mat4x4 R = Mat4x4::rotate(radians(45.0f), Vec3::up());
      const Mat4x4 M = T * R;
      const Mat4x4 invM = M.inverse();
      const Mat4x4 result = M * invM;

      for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
          const float expected = (col == row) ? 1.0f : 0.0f;
          assert(approx_equal(result.m[col][row], expected, 1e-5f));
        }
      }

      const Mat4x4 proj = Mat4x4::perspective(radians(60.0f), 16.0f / 9.0f, 0.1f, 100.0f);
      const Vec4 near_pt = proj * Vec4{0.0f, 0.0f, -0.1f, 1.0f};
      const Vec4 far_pt = proj * Vec4{0.0f, 0.0f, -100.0f, 1.0f};
      assert(approx_equal(near_pt.z / near_pt.w, 0.0f, 1e-5f));
      assert(approx_equal(far_pt.z / far_pt.w, 1.0f, 1e-5f));

      const Mat4x4 view = Mat4x4::look_at(Vec3{0.0f, 0.0f, 5.0f}, Vec3::zero(), Vec3::up());
      const Vec3 view_origin = view.transform_point(Vec3::zero());
      assert(approx_equal(view_origin.z, -5.0f, 1e-5f));

      KV_LOG_INFO("Matrix math engine verified: 4x4 SIMD column-major checks passed.");
    }

    // Startup verification: Quat layout, Z-90 rotation, concatenation norm, and slerp.
    {
      using namespace KanVerse::Math;
      static_assert(sizeof(Quat) == 16, "Quat must be exactly 16 bytes");
      static_assert(alignof(Quat) == 16, "Quat must be 16-byte aligned");

      const Quat rot_z90 = Quat::from_axis_angle(Vec3{0.0f, 0.0f, 1.0f}, HALF_PI);
      const Vec3 rotated = rot_z90 * Vec3{1.0f, 0.0f, 0.0f};
      assert(approx_equal(rotated.x, 0.0f, 1e-5f));
      assert(approx_equal(rotated.y, 1.0f, 1e-5f));
      assert(approx_equal(rotated.z, 0.0f, 1e-5f));

      const Quat q1 = Quat::identity();
      const Quat q2 = Quat::from_axis_angle(Vec3{0.0f, 1.0f, 0.0f}, HALF_PI);
      const Quat concat = (rot_z90 * q2).normalized();
      assert(approx_equal(concat.length(), 1.0f, 1e-5f));

      const Quat half_turn = Quat::slerp(q1, q2, 0.5f);
      assert(approx_equal(half_turn.length(), 1.0f, 1e-5f));
      const Vec3 half_vec = half_turn * Vec3{0.0f, 0.0f, 1.0f};
      assert(approx_equal(half_vec.x, std::sin(HALF_PI * 0.5f), 1e-5f));
      assert(approx_equal(half_vec.z, std::cos(HALF_PI * 0.5f), 1e-5f));

      KV_LOG_INFO("Quaternion subsystem verified: gimbal-lock-free math checks passed.");
    }

    // Startup verification: Core assertions, TimeStep, and 10,000-UUID uniqueness.
    {
      static_assert(sizeof(KanVerse::Core::UUID) == 8, "UUID must be 64-bit");

      std::unordered_set<KanVerse::Core::UUID> uuid_set;
      uuid_set.reserve(10000);
      for (int i = 0; i < 10000; ++i) {
        KanVerse::Core::UUID id;
        KV_CORE_ASSERT(id.is_valid(), "Invalid zero UUID generated!");
        const bool inserted = uuid_set.insert(id).second;
        KV_CORE_ASSERT(inserted, "UUID collision detected!");
      }

      const KanVerse::Core::TimeStep ts(1.0f / 60.0f);
      KV_CORE_ASSERT(std::abs(ts.get_milliseconds() - 16.66667f) < 0.01f,
                     "TimeStep conversion mismatch!");
      KV_LOG_INFO("Core utilities verified: Assertions, TimeStep, and 64-bit UUID generator operational.");
    }

    // Startup verification: Zero-allocation stack events and EventDispatcher routing.
    {
      using namespace KanVerse::Core::Events;

      WindowResizeEvent resize_event(1920, 1080);
      EventDispatcher resize_dispatcher(resize_event);
      const bool resize_dispatched = resize_dispatcher.dispatch<WindowResizeEvent>(
        [](WindowResizeEvent& e) noexcept {
          KV_CORE_ASSERT(e.get_width() == 1920 && e.get_height() == 1080,
                         "WindowResizeEvent payload mismatch");
          return true;
        });
      KV_CORE_ASSERT(resize_dispatched && resize_event.handled,
                     "EventDispatcher failed to handle WindowResizeEvent");

      KeyPressedEvent key_event(65, 1);
      KV_CORE_ASSERT(key_event.is_in_category(EventCategory::Keyboard)
                     && key_event.is_in_category(EventCategory::Input),
                     "KeyPressedEvent category mismatch");

      MouseMovedEvent mouse_event(640.0f, 360.0f);
      EventDispatcher mouse_dispatcher(mouse_event);
      const bool wrong_type = mouse_dispatcher.dispatch<WindowResizeEvent>(
        [](WindowResizeEvent&) noexcept { return true; });
      KV_CORE_ASSERT(!wrong_type && !mouse_event.handled,
                     "EventDispatcher routed mismatched event type");

      KV_LOG_INFO("Event system verified: Zero-allocation stack events and dispatcher operational.");
    }

    // Startup verification: LayerStack ordering, update/render tick, and reverse event routing.
    {
      using namespace KanVerse::Core;
      LayerStack layer_stack;

      class SimulationLayer final : public Layer {
      public:
        SimulationLayer() : Layer("SimulationLayer") {}
        void on_update(TimeStep) override { updated = true; }
        void on_render() override { rendered = true; }
        void on_event(Events::Event& e) override {
          KV_CORE_ASSERT(!e.handled, "SimulationLayer received an already handled event!");
          received_event = true;
        }
        bool updated{false};
        bool rendered{false};
        bool received_event{false};
      };

      class DebugOverlay final : public Layer {
      public:
        DebugOverlay() : Layer("DebugOverlay") {}
        void on_update(TimeStep) override { updated = true; }
        void on_render() override { rendered = true; }
        void on_event(Events::Event& e) override {
          e.handled = true;
          received_event = true;
        }
        bool updated{false};
        bool rendered{false};
        bool received_event{false};
      };

      auto* sim_layer = new SimulationLayer();
      auto* debug_overlay = new DebugOverlay();
      layer_stack.push_layer(sim_layer);
      layer_stack.push_overlay(debug_overlay);

      for (Layer* layer : layer_stack) {
        layer->on_update(TimeStep{1.0f / 60.0f});
        layer->on_render();
      }

      Events::KeyPressedEvent test_key(65, 0);
      for (auto it = layer_stack.rbegin(); it != layer_stack.rend(); ++it) {
        (*it)->on_event(test_key);
        if (test_key.handled) {
          break;
        }
      }

      KV_CORE_ASSERT(sim_layer->updated && sim_layer->rendered, "SimulationLayer tick failed!");
      KV_CORE_ASSERT(debug_overlay->updated && debug_overlay->rendered, "DebugOverlay tick failed!");
      KV_CORE_ASSERT(debug_overlay->received_event, "Overlay did not receive event first!");
      KV_CORE_ASSERT(!sim_layer->received_event, "SimulationLayer received consumed event!");

      KV_LOG_INFO("Layer architecture verified: LayerStack ordering and reverse event routing operational.");
    }

    /**
     * @struct TransientFramePacket
     * @brief Per-frame scratch payload allocated from EngineContext::get_frame_arena().
     */
    struct alignas(64) TransientFramePacket {
      /// Monotonic frame counter.
      std::uint64_t frame_index{0};
      /// Frame delta time in seconds.
      double delta_seconds{0.0};
    };

    double log_accumulator_seconds = 0.0;

    while (!window->should_close() && engine.is_running()) {
      @autoreleasepool {
        window->poll_events();
        engine.begin_frame();

        auto& clock = engine.get_clock();
        auto& arena = engine.get_frame_arena();
        const double dt_seconds = clock.get_delta_time_seconds();
        const double t = clock.get_elapsed_seconds();

        const double r = std::sin(t) * std::sin(t);
        const double g = std::sin(t + 2.0) * std::sin(t + 2.0);
        const double b = std::sin(t + 4.0) * std::sin(t + 4.0);

        const std::uint32_t dw = swapchain.get_drawable_width();
        const std::uint32_t dh = swapchain.get_drawable_height();
        const float aspect_ratio = (dh > 0)
          ? (static_cast<float>(dw) / static_cast<float>(dh))
          : (16.0f / 9.0f);

        const KanVerse::Math::Mat4x4 projection = KanVerse::Math::Mat4x4::perspective(
          KanVerse::Math::radians(60.0f),
          aspect_ratio,
          0.1f,
          100.0f);
        const KanVerse::Math::Mat4x4 view = KanVerse::Math::Mat4x4::look_at(
          KanVerse::Math::Vec3{0.0f, 2.0f, -4.0f},
          KanVerse::Math::Vec3::zero(),
          KanVerse::Math::Vec3::up());
        const KanVerse::Math::Mat4x4 model = KanVerse::Math::Mat4x4::rotate(
          static_cast<float>(t),
          KanVerse::Math::Vec3{0.5f, 1.0f, 0.0f});

        const TransformUniforms uniforms{projection * view * model};

        renderer.begin_frame(r, g, b, 1.0);
        renderer.set_pipeline(pipeline);
        renderer.set_depth_state(depth_state);
        renderer.set_cull_mode(KanVerse::Renderer::CullMode::Back);
        renderer.set_vertex_buffer(vertex_buffer, 0, 0);
        renderer.set_vertex_uniform(&uniforms, sizeof(uniforms), 1);
        renderer.draw_indexed_primitives(
          KanVerse::Renderer::PrimitiveType::Triangle,
          36,
          index_buffer,
          0,
          false);

        TransientFramePacket* packet =
          arena.emplace<TransientFramePacket>(engine.get_frame_count(), dt_seconds);
        assert(packet != nullptr);
        assert((reinterpret_cast<std::uintptr_t>(packet) % 64) == 0);
        (void)packet;

        renderer.end_frame();
        engine.end_frame();

        log_accumulator_seconds += dt_seconds;
        if (log_accumulator_seconds >= 1.0) {
          KV_LOG_INFO("FPS: {:.1f} | CPU Encode: {:.3f}ms | GPU Exec: {:.3f}ms | Allocated: {}B / {}MB (Reset) | Peak: {}B",
                clock.get_smoothed_fps(),
                renderer.get_last_cpu_encode_time_ms(),
                renderer.get_last_gpu_execution_time_ms(),
                arena.get_allocated_bytes(),
                arena.get_capacity() / (1024UZ * 1024UZ),
                arena.get_peak_bytes());
          log_accumulator_seconds -= 1.0;
        }
      }
    }
  }

  return 0;
}
