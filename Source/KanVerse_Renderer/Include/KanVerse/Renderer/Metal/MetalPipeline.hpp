/**
 * @file MetalPipeline.hpp
 * @brief Runtime Metal shader compiler and Render Pipeline State Object (PSO) wrapper.
 *
 * Declares KanVerse::Renderer::Metal::PipelineConfig and
 * KanVerse::Renderer::Metal::MetalPipeline, compiling Metal Shading Language
 * (MSL) source strings at runtime into an MTLRenderPipelineState behind an
 * opaque PIMPL boundary.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Renderer/Metal/MetalDevice.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

namespace KanVerse::Renderer::Metal {

/**
 * @struct PipelineConfig
 * @brief Configuration parameters for compiling a Metal render pipeline.
 */
struct PipelineConfig final {
  /// Entry-point function name for the vertex shader stage.
  std::string vertex_entry_point{"vertex_main"};

  /// Entry-point function name for the fragment shader stage.
  std::string fragment_entry_point{"fragment_main"};

  /// Target color attachment pixel format (80 == MTLPixelFormatBGRA8Unorm).
  std::uint32_t color_pixel_format{80};

  /// Target depth attachment pixel format (252 == MTLPixelFormatDepth32Float, 0 == None).
  std::uint32_t depth_pixel_format{252};
};

/**
 * @class MetalPipeline
 * @brief RAII wrapper around Metal's MTLLibrary and MTLRenderPipelineState.
 *
 * Compiles MSL shader source at runtime, resolves vertex/fragment MTLFunction
 * entry points, and builds an MTLRenderPipelineState targeting the configured
 * pixel format.
 */
class MetalPipeline final {
public:
  /**
   * @brief Compiles MSL source and builds an MTLRenderPipelineState.
   *
   * @param device Initialized MetalDevice used to compile the shader library and PSO.
   * @param msl_source UTF-8 Metal Shading Language source code.
   * @param config Pipeline entry points and color attachment pixel format.
   */
  explicit MetalPipeline(MetalDevice& device,
                         std::string_view msl_source,
                         const PipelineConfig& config = PipelineConfig{}) noexcept;

  /**
   * @brief Releases the compiled MTLRenderPipelineState and shader library via RAII.
   */
  ~MetalPipeline() noexcept;

  /// Non-copyable pipeline state resource.
  MetalPipeline(const MetalPipeline&) = delete;
  /// Non-copyable pipeline state resource.
  MetalPipeline& operator=(const MetalPipeline&) = delete;
  /// Non-movable pipeline state resource.
  MetalPipeline(MetalPipeline&&) = delete;
  /// Non-movable pipeline state resource.
  MetalPipeline& operator=(MetalPipeline&&) = delete;

  /**
   * @brief Returns the underlying id<MTLRenderPipelineState> handle.
   *
   * @return Opaque pointer bridged from id<MTLRenderPipelineState>, or nullptr if invalid.
   */
  [[nodiscard]] void* get_native_pipeline_state() const noexcept;

  /**
   * @brief Checks whether shader compilation and PSO creation succeeded.
   *
   * @return true if the pipeline state is valid and ready for binding, false otherwise.
   */
  [[nodiscard]] bool is_valid() const noexcept;

private:
  /// Forward-declared Objective-C++ pipeline state.
  struct Impl;

  /// RAII-owned pointer to the Objective-C++ Metal library and PSO.
  std::unique_ptr<Impl> m_impl;
};

} // namespace KanVerse::Renderer::Metal
