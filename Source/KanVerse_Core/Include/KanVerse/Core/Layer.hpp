/**
 * @file Layer.hpp
 * @brief Abstract base class for modular engine and editor layers.
 *
 * Defines KanVerse::Core::Layer, providing deterministic attach/detach,
 * fixed/variable update, render, and event interception hooks for decoupled
 * subsystems managed by LayerStack.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Events/Event.hpp>
#include <KanVerse/Core/TimeStep.hpp>

#include <string>
#include <string_view>

namespace KanVerse::Core {

/**
 * @class Layer
 * @brief Base class for ordered world layers and UI/debug overlays.
 */
class Layer {
public:
  /**
   * @brief Constructs a Layer with an optional diagnostic name.
   *
   * @param name Debug identifier used for logging and profiling.
   */
  explicit Layer(std::string_view name = "Layer") noexcept;

  /**
   * @brief Virtual destructor ensuring safe polymorphic cleanup.
   */
  virtual ~Layer() = default;

  /// Non-copyable layer instance.
  Layer(const Layer&) = delete;
  /// Non-copyable layer instance.
  Layer& operator=(const Layer&) = delete;

  /// Movable layer instance.
  Layer(Layer&&) noexcept = default;
  /// Movable layer instance.
  Layer& operator=(Layer&&) noexcept = default;

  /**
   * @brief Invoked once when the layer is pushed onto a LayerStack.
   */
  virtual void on_attach() {}

  /**
   * @brief Invoked once when the layer is popped or the LayerStack is destroyed.
   */
  virtual void on_detach() {}

  /**
   * @brief Advances layer simulation logic by the current frame delta time.
   *
   * @param ts Frame delta duration.
   */
  virtual void on_update(TimeStep ts) {
    (void)ts;
  }

  /**
   * @brief Issues rendering commands for this layer.
   */
  virtual void on_render() {}

  /**
   * @brief Renders Dear ImGui widgets and panels for this layer.
   */
  virtual void on_imgui_render() {}

  /**
   * @brief Processes an incoming transient Event (may set `event.handled = true`).
   *
   * @param event Stack-allocated Event propagated in reverse LayerStack order.
   */
  virtual void on_event(Events::Event& event) {
    (void)event;
  }

  /**
   * @brief Returns the diagnostic debug name of this layer.
   *
   * @return Const reference to the layer name string.
   */
  [[nodiscard]] const std::string& get_name() const noexcept {
    return m_debug_name;
  }

protected:
  /// Diagnostic name for logging and editor debugging.
  std::string m_debug_name;
};

} // namespace KanVerse::Core
