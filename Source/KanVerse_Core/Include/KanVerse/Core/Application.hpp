/**
 * @file Application.hpp
 * @brief Core Application singleton, CLI arguments, and main loop orchestrator.
 *
 * Defines KanVerse::Core::ApplicationCommandLineArgs, ApplicationSpecification,
 * and Application, encapsulating EngineContext, LayerStack, OS signal trapping,
 * reverse event routing, and frame-paced update/render loops.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/EngineContext.hpp>
#include <KanVerse/Core/Events/Event.hpp>
#include <KanVerse/Core/LayerStack.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

namespace KanVerse::Core {

/**
 * @struct ApplicationCommandLineArgs
 * @brief Wrapper around standard C `argc` / `argv` command-line arguments.
 */
struct ApplicationCommandLineArgs final {
  /// Number of command-line arguments.
  int count{0};

  /// Array of null-terminated argument strings.
  char** args{nullptr};

  /**
   * @brief Safely retrieves the argument string at `index`.
   *
   * @param index Zero-based argument index.
   * @return Null-terminated argument string, or nullptr if out of bounds.
   */
  [[nodiscard]] const char* get_arg(int index) const noexcept {
    if (args == nullptr || index < 0 || index >= count) {
      return nullptr;
    }
    return args[index];
  }
};

/**
 * @struct ApplicationSpecification
 * @brief Startup specification passed to Application::Application().
 */
struct ApplicationSpecification final {
  /// Display name of the application.
  std::string name{"KanVerse App"};

  /// Initial logical window width in points.
  std::uint32_t window_width{1280};

  /// Initial logical window height in points.
  std::uint32_t window_height{720};

  /// Target frame rate for Clock frame pacing.
  double target_fps{60.0};

  /// Transient per-frame LinearArena capacity in bytes (64 MiB default).
  std::size_t transient_arena_size{64UZ * 1024UZ * 1024UZ};

  /// Command-line arguments forwarded from main().
  ApplicationCommandLineArgs command_line_args{};
};

/**
 * @class Application
 * @brief Singleton base class driving the KanVerse engine run loop and LayerStack.
 *
 * Subclasses (such as KreatorApp) override platform polling hooks and push
 * domain layers onto the LayerStack while remaining decoupled from OS details
 * inside KanVerse_Core.
 */
class Application {
public:
  /**
   * @brief Returns the active Application singleton instance.
   *
   * @return Mutable reference to the singleton Application.
   */
  [[nodiscard]] static Application& get() noexcept;

  /**
   * @brief Constructs the Application singleton, EngineContext, and signal traps.
   *
   * @param spec Startup application specification.
   */
  explicit Application(const ApplicationSpecification& spec);

  /**
   * @brief Tears down LayerStack, EngineContext, and clears the singleton pointer.
   */
  virtual ~Application();

  /// Non-copyable singleton application.
  Application(const Application&) = delete;
  /// Non-copyable singleton application.
  Application& operator=(const Application&) = delete;
  /// Non-movable singleton application.
  Application(Application&&) = delete;
  /// Non-movable singleton application.
  Application& operator=(Application&&) = delete;

  /**
   * @brief Executes the main frame-paced update, render, and arena reset loop.
   */
  void run();

  /**
   * @brief Signals the main run loop to exit cleanly after the current frame.
   */
  void close() noexcept;

  /**
   * @brief Routes a transient Event to Application handlers and reverse LayerStack.
   *
   * @param event Stack-allocated Event reference.
   */
  void on_event(Events::Event& event);

  /**
   * @brief Pushes a standard Layer onto the LayerStack.
   *
   * @param layer Heap-allocated Layer owned by the Application's LayerStack.
   */
  void push_layer(Layer* layer);

  /**
   * @brief Pushes an overlay Layer onto the top of the LayerStack.
   *
   * @param overlay Heap-allocated overlay Layer owned by the LayerStack.
   */
  void push_overlay(Layer* overlay);

  /**
   * @brief Returns a mutable reference to the managed LayerStack.
   *
   * @return Reference to LayerStack.
   */
  [[nodiscard]] LayerStack& get_layer_stack() noexcept;

  /**
   * @brief Returns a mutable reference to the owned EngineContext.
   *
   * @return Reference to EngineContext.
   */
  [[nodiscard]] EngineContext& get_engine_context() noexcept;

  /**
   * @brief Returns the immutable startup ApplicationSpecification.
   *
   * @return Const reference to ApplicationSpecification.
   */
  [[nodiscard]] const ApplicationSpecification& get_specification() const noexcept;

protected:
  /**
   * @brief Platform hook invoked each frame to poll OS window/input events.
   */
  virtual void on_poll_events() {}

  /**
   * @brief Hook invoked once right after the run loop exits before teardown.
   */
  virtual void on_shutdown() {}

private:
  /// Startup specification.
  ApplicationSpecification m_specification;

  /// Core subsystem orchestrator (Clock, LinearArena, PoolAllocator).
  EngineContext m_engine_context;

  /// Ordered stack of application layers and overlays.
  LayerStack m_layer_stack;

  /// Main loop running flag.
  bool m_running{true};

  /// True while the host window is minimized/zero-sized (pauses rendering).
  bool m_minimized{false};

  /// Global singleton pointer to the active Application.
  static Application* s_instance;
};

} // namespace KanVerse::Core
