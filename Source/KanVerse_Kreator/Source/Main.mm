/**
 * @file Main.mm
 * @brief Programmatic macOS application entry point for KanVerse_Kreator.
 *
 * Implements KreatorLayer (3D Metal cube rendering and telemetry) and
 * KreatorApp (subclassing KanVerse::Core::Application) with minimal main().
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#import <Cocoa/Cocoa.h>

#include <KanVerse/Core/Application.hpp>
#include <KanVerse/Core/Assert.hpp>
#include <KanVerse/Core/Events/ApplicationEvent.hpp>
#include <KanVerse/Core/Events/KeyEvent.hpp>
#include <KanVerse/Core/Layer.hpp>
#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Core/TimeStep.hpp>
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

#include <cmath>
#include <cstdint>
#include <memory>

/**
 * @class KanVerseAppDelegate
 * @brief Cocoa NSApplicationDelegate managing the programmatic app menu and window.
 */
@interface KanVerseAppDelegate : NSObject <NSApplicationDelegate> {
@private
  /// RAII-owned primary viewport window instance.
  std::unique_ptr<KanVerse::Platform::IWindow> m_window;
}

/**
 * @brief Initializes the main menu and primary viewport window.
 *
 * @param title UTF-8 window title string.
 * @param width Initial logical window width in points.
 * @param height Initial logical window height in points.
 */
- (void)initializeViewportWithTitle:(const char*)title
                              width:(std::uint32_t)width
                             height:(std::uint32_t)height;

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

- (void)initializeViewportWithTitle:(const char*)title
                              width:(std::uint32_t)width
                             height:(std::uint32_t)height {
  if (m_window != nullptr) {
    return;
  }

  [self setupMainMenu];

  KV_LOG_INFO("Starting {} v{}",
        KanVerse::Core::get_engine_name(),
        KanVerse::Core::get_version_string());

  m_window = std::make_unique<KanVerse::Platform::MacWindow>(
    title != nullptr ? title : "KanVerse Kreator",
    width,
    height);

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
  [self initializeViewportWithTitle:"KanVerse Kreator" width:1280 height:720];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender {
  (void)sender;
  return YES;
}

- (void)applicationWillTerminate:(NSNotification*)notification {
  (void)notification;
  m_window.reset();
}

@end

namespace {

/**
 * @struct TransformUniforms
 * @brief 64-byte MVP uniform payload bound to vertex shader buffer(1).
 */
struct alignas(16) TransformUniforms {
  /// Combined Model-View-Projection matrix.
  KanVerse::Math::Mat4x4 mvp{};
};
static_assert(sizeof(TransformUniforms) == 64, "TransformUniforms must be 64 bytes");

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

/**
 * @class KreatorLayer
 * @brief Primary editor/viewport layer rendering the 3D cube and telemetry.
 */
class KreatorLayer final : public KanVerse::Core::Layer {
public:
  /**
   * @brief Constructs KreatorLayer bound to the host window's native handle.
   *
   * @param native_window_handle Opaque NSWindow* handle from IWindow::get_native_handle().
   */
  explicit KreatorLayer(void* native_window_handle)
    : Layer("KreatorLayer")
    , m_swapchain(m_device, native_window_handle)
    , m_renderer(m_device, m_swapchain)
    , m_pipeline(m_device, KanVerse::Renderer::Shaders::k_basic_shader_source)
    , m_depth_state(m_device, true)
    , m_vertex_buffer(create_cube_vertex_buffer(m_device))
    , m_index_buffer(create_cube_index_buffer(m_device)) {
    KV_CORE_ASSERT(m_pipeline.is_valid(), "Basic shader pipeline failed to compile!");
    KV_CORE_ASSERT(m_depth_state.get_native_depth_state() != nullptr, "Depth state invalid!");
    KV_CORE_ASSERT(m_vertex_buffer.get_native_buffer() != nullptr, "Vertex buffer invalid!");
    KV_CORE_ASSERT(m_index_buffer.get_native_buffer() != nullptr, "Index buffer invalid!");
  }

  void on_attach() override {
    KV_LOG_INFO("Pushed Layer: '{}'", get_name());
  }

  void on_detach() override {
    KV_LOG_INFO("Detached Layer: '{}'", get_name());
  }

  void on_update(KanVerse::Core::TimeStep ts) override {
    auto& engine = KanVerse::Core::Application::get().get_engine_context();
    auto& arena = engine.get_frame_arena();
    auto& clock = engine.get_clock();

    TransientFramePacket* packet =
      arena.emplace<TransientFramePacket>(engine.get_frame_count(), ts.get_seconds());
    KV_CORE_ASSERT(packet != nullptr, "LinearArena failed to emplace TransientFramePacket!");
    KV_CORE_ASSERT((reinterpret_cast<std::uintptr_t>(packet) % 64) == 0,
                   "TransientFramePacket misaligned!");

    m_log_accumulator_seconds += static_cast<double>(ts.get_seconds());
    if (m_log_accumulator_seconds >= 1.0) {
      KV_LOG_INFO("FPS: {:.1f} | CPU Encode: {:.3f}ms | GPU Exec: {:.3f}ms | Allocated: {}B / {}MB (Reset)",
            clock.get_smoothed_fps(),
            m_renderer.get_last_cpu_encode_time_ms(),
            m_renderer.get_last_gpu_execution_time_ms(),
            arena.get_allocated_bytes(),
            arena.get_capacity() / (1024UZ * 1024UZ));
      m_log_accumulator_seconds -= 1.0;
    }
  }

  void on_render() override {
    const auto& clock = KanVerse::Core::Application::get().get_engine_context().get_clock();
    const double t = clock.get_elapsed_seconds();

    const double r = std::sin(t) * std::sin(t);
    const double g = std::sin(t + 2.0) * std::sin(t + 2.0);
    const double b = std::sin(t + 4.0) * std::sin(t + 4.0);

    const std::uint32_t dw = m_swapchain.get_drawable_width();
    const std::uint32_t dh = m_swapchain.get_drawable_height();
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

    m_renderer.begin_frame(r, g, b, 1.0);
    m_renderer.set_pipeline(m_pipeline);
    m_renderer.set_depth_state(m_depth_state);
    m_renderer.set_cull_mode(KanVerse::Renderer::CullMode::Back);
    m_renderer.set_vertex_buffer(m_vertex_buffer, 0, 0);
    m_renderer.set_vertex_uniform(&uniforms, sizeof(uniforms), 1);
    m_renderer.draw_indexed_primitives(
      KanVerse::Renderer::PrimitiveType::Triangle,
      36,
      m_index_buffer,
      0,
      false);
    m_renderer.end_frame();
  }

  void on_event(KanVerse::Core::Events::Event& event) override {
    KanVerse::Core::Events::EventDispatcher dispatcher(event);
    dispatcher.dispatch<KanVerse::Core::Events::WindowResizeEvent>(
      [this](KanVerse::Core::Events::WindowResizeEvent& e) {
        KV_LOG_TRACE("Window resized: {}x{}", e.get_width(), e.get_height());
        m_swapchain.resize(e.get_width(), e.get_height());
        return false;
      });
    dispatcher.dispatch<KanVerse::Core::Events::KeyPressedEvent>(
      [](KanVerse::Core::Events::KeyPressedEvent& e) {
        KV_LOG_TRACE("Key pressed: {}", e.get_key_code());
        return false;
      });
  }

private:
  /**
   * @brief Creates the GPU vertex buffer for the 24-vertex colored unit cube.
   */
  static KanVerse::Renderer::Metal::MetalBuffer create_cube_vertex_buffer(
    KanVerse::Renderer::Metal::MetalDevice& device) {
    using KanVerse::Math::Vec3;
    using KanVerse::Math::Vec4;

    const KanVerse::Renderer::Vertex cube_vertices[] = {
      // Front (+Z, Red)
      { Vec3{-0.5f, -0.5f,  0.5f}, Vec4{0.95f, 0.25f, 0.25f, 1.0f} },
      { Vec3{ 0.5f, -0.5f,  0.5f}, Vec4{0.95f, 0.35f, 0.25f, 1.0f} },
      { Vec3{ 0.5f,  0.5f,  0.5f}, Vec4{1.00f, 0.45f, 0.30f, 1.0f} },
      { Vec3{-0.5f,  0.5f,  0.5f}, Vec4{0.90f, 0.20f, 0.20f, 1.0f} },
      // Back (-Z, Cyan)
      { Vec3{ 0.5f, -0.5f, -0.5f}, Vec4{0.15f, 0.80f, 0.90f, 1.0f} },
      { Vec3{-0.5f, -0.5f, -0.5f}, Vec4{0.15f, 0.85f, 0.95f, 1.0f} },
      { Vec3{-0.5f,  0.5f, -0.5f}, Vec4{0.25f, 0.90f, 1.00f, 1.0f} },
      { Vec3{ 0.5f,  0.5f, -0.5f}, Vec4{0.10f, 0.75f, 0.85f, 1.0f} },
      // Left (-X, Green)
      { Vec3{-0.5f, -0.5f, -0.5f}, Vec4{0.20f, 0.85f, 0.35f, 1.0f} },
      { Vec3{-0.5f, -0.5f,  0.5f}, Vec4{0.25f, 0.90f, 0.40f, 1.0f} },
      { Vec3{-0.5f,  0.5f,  0.5f}, Vec4{0.35f, 0.95f, 0.45f, 1.0f} },
      { Vec3{-0.5f,  0.5f, -0.5f}, Vec4{0.15f, 0.80f, 0.30f, 1.0f} },
      // Right (+X, Magenta)
      { Vec3{ 0.5f, -0.5f,  0.5f}, Vec4{0.85f, 0.25f, 0.85f, 1.0f} },
      { Vec3{ 0.5f, -0.5f, -0.5f}, Vec4{0.90f, 0.30f, 0.90f, 1.0f} },
      { Vec3{ 0.5f,  0.5f, -0.5f}, Vec4{0.95f, 0.40f, 0.95f, 1.0f} },
      { Vec3{ 0.5f,  0.5f,  0.5f}, Vec4{0.80f, 0.20f, 0.80f, 1.0f} },
      // Top (+Y, Yellow)
      { Vec3{-0.5f,  0.5f,  0.5f}, Vec4{0.95f, 0.85f, 0.20f, 1.0f} },
      { Vec3{ 0.5f,  0.5f,  0.5f}, Vec4{1.00f, 0.90f, 0.25f, 1.0f} },
      { Vec3{ 0.5f,  0.5f, -0.5f}, Vec4{1.00f, 0.95f, 0.35f, 1.0f} },
      { Vec3{-0.5f,  0.5f, -0.5f}, Vec4{0.90f, 0.80f, 0.15f, 1.0f} },
      // Bottom (-Y, Blue)
      { Vec3{-0.5f, -0.5f, -0.5f}, Vec4{0.20f, 0.40f, 0.95f, 1.0f} },
      { Vec3{ 0.5f, -0.5f, -0.5f}, Vec4{0.25f, 0.45f, 1.00f, 1.0f} },
      { Vec3{ 0.5f, -0.5f,  0.5f}, Vec4{0.35f, 0.55f, 1.00f, 1.0f} },
      { Vec3{-0.5f, -0.5f,  0.5f}, Vec4{0.15f, 0.35f, 0.90f, 1.0f} }
    };

    return KanVerse::Renderer::Metal::MetalBuffer{
      device,
      cube_vertices,
      sizeof(cube_vertices),
      KanVerse::Renderer::Metal::BufferType::Vertex
    };
  }

  /**
   * @brief Creates the GPU index buffer for the 36-index unit cube.
   */
  static KanVerse::Renderer::Metal::MetalBuffer create_cube_index_buffer(
    KanVerse::Renderer::Metal::MetalDevice& device) {
    const std::uint16_t cube_indices[] = {
       0,  1,  2,   0,  2,  3,
       4,  5,  6,   4,  6,  7,
       8,  9, 10,   8, 10, 11,
      12, 13, 14,  12, 14, 15,
      16, 17, 18,  16, 18, 19,
      20, 21, 22,  20, 22, 23
    };

    return KanVerse::Renderer::Metal::MetalBuffer{
      device,
      cube_indices,
      sizeof(cube_indices),
      KanVerse::Renderer::Metal::BufferType::Index
    };
  }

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
  /// Accumulator for 1-second console telemetry logging.
  double m_log_accumulator_seconds{0.0};
};

/**
 * @class KreatorApp
 * @brief Concrete KanVerse::Core::Application subclass hosting Cocoa and KreatorLayer.
 */
class KreatorApp final : public KanVerse::Core::Application {
public:
  /**
   * @brief Bootstraps NSApplication, creates the native window, and pushes KreatorLayer.
   *
   * @param spec Application startup specification.
   */
  explicit KreatorApp(const KanVerse::Core::ApplicationSpecification& spec)
    : Application(spec) {
    NSApplication* ns_app = [NSApplication sharedApplication];
    [ns_app setActivationPolicy:NSApplicationActivationPolicyRegular];

    m_app_delegate = [[KanVerseAppDelegate alloc] init];
    [ns_app setDelegate:m_app_delegate];
    [ns_app finishLaunching];
    [m_app_delegate initializeViewportWithTitle:spec.name.c_str()
                                          width:spec.window_width
                                         height:spec.window_height];

    m_window = [m_app_delegate mainWindow];
    KV_CORE_ASSERT(m_window != nullptr, "Failed to initialize MacWindow!");

    m_window->set_event_callback([this](KanVerse::Core::Events::Event& event) {
      on_event(event);
    });

    push_layer(new KreatorLayer(m_window->get_native_handle()));
  }

protected:
  void on_poll_events() override {
    if (m_window == nullptr) {
      close();
      return;
    }

    m_window->poll_events();
    if (m_window->should_close()) {
      close();
    }
  }

  void on_shutdown() override {
    m_window = nullptr;
    m_app_delegate = nil;
  }

private:
  /// Strong ARC-managed Cocoa application delegate owning MacWindow.
  KanVerseAppDelegate* m_app_delegate{nil};

  /// Non-owning pointer to the active MacWindow managed by m_app_delegate.
  KanVerse::Platform::IWindow* m_window{nullptr};
};

} // namespace

/**
 * @brief Native macOS entry point for KanVerse_Kreator.
 *
 * @param argc Command-line argument count.
 * @param argv Command-line argument vector.
 * @return Process exit status code (0 on clean termination).
 */
int main(int argc, char** argv) {
  @autoreleasepool {
    KanVerse::Core::ApplicationSpecification spec;
    spec.name = "KanVerse Kreator";
    spec.window_width = 1280;
    spec.window_height = 720;
    spec.command_line_args = {argc, argv};

    auto app = std::make_unique<KreatorApp>(spec);
    app->run();
  }

  return 0;
}
