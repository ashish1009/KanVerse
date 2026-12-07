/**
 * @file IRenderer.hpp
 * @brief Abstract rendering backend interface for the KanVerse engine.
 *
 * Defines KanVerse::Renderer::IRenderer, decoupling high-level rendering and
 * application loops from concrete graphics backends (Metal, Vulkan, etc.).
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <cstdint>

namespace KanVerse::Renderer {

/**
 * @enum PrimitiveType
 * @brief Backend-agnostic topology mode for draw calls.
 */
enum class PrimitiveType : std::uint8_t {
  /// Individual points.
  Point = 0,
  /// Independent line segments.
  Line,
  /// Connected line strip.
  LineStrip,
  /// Independent triangles.
  Triangle,
  /// Connected triangle strip.
  TriangleStrip
};

/**
 * @enum CullMode
 * @brief Backend-agnostic polygon face culling mode.
 */
enum class CullMode : std::uint8_t {
  /// Disable face culling (render both front and back faces).
  None = 0,
  /// Cull front-facing triangles.
  Front,
  /// Cull back-facing triangles.
  Back
};

/**
 * @class IRenderer
 * @brief Abstract interface for per-frame GPU rendering and telemetry.
 *
 * Enforces Dependency Inversion (DIP) within KanVerse_Renderer so editor and
 * runtime layers can drive frame passes without coupling to Metal types.
 */
class IRenderer {
public:
  /**
   * @brief Virtual destructor ensuring safe polymorphic destruction.
   */
  virtual ~IRenderer() = default;

  /**
   * @brief Begins a new render frame with the specified clear color.
   *
   * @param r Red clear component in [0.0, 1.0].
   * @param g Green clear component in [0.0, 1.0].
   * @param b Blue clear component in [0.0, 1.0].
   * @param a Alpha clear component in [0.0, 1.0].
   */
  virtual void begin_frame(double r, double g, double b, double a = 1.0) noexcept = 0;

  /**
   * @brief Ends command encoding and submits the rendered frame for presentation.
   */
  virtual void end_frame() noexcept = 0;

  /**
   * @brief Returns the CPU command encoding duration for the last frame.
   *
   * @return CPU encode duration in milliseconds.
   */
  [[nodiscard]] virtual double get_last_cpu_encode_time_ms() const noexcept = 0;

  /**
   * @brief Returns the GPU execution duration for the last completed frame.
   *
   * @return GPU execution duration in milliseconds.
   */
  [[nodiscard]] virtual double get_last_gpu_execution_time_ms() const noexcept = 0;

  /**
   * @brief Returns the rolling average GPU execution duration.
   *
   * @return Rolling average GPU execution duration in milliseconds.
   */
  [[nodiscard]] virtual double get_avg_gpu_execution_time_ms() const noexcept = 0;

protected:
  /**
   * @brief Protected default constructor for abstract interface.
   */
  IRenderer() = default;

  /// Non-copyable interface.
  IRenderer(const IRenderer&) = delete;
  /// Non-copyable interface.
  IRenderer& operator=(const IRenderer&) = delete;
  /// Non-movable interface.
  IRenderer(IRenderer&&) = delete;
  /// Non-movable interface.
  IRenderer& operator=(IRenderer&&) = delete;
};

} // namespace KanVerse::Renderer
