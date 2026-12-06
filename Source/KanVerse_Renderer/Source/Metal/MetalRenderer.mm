/**
 * @file MetalRenderer.mm
 * @brief Objective-C++ implementation of KanVerse::Renderer::Metal::MetalRenderer.
 *
 * Implements per-frame MTLCommandBuffer allocation, MTLRenderPassDescriptor
 * configuration (MTLLoadActionClear / MTLStoreActionStore), render command
 * encoding, drawable presentation, GPU completion telemetry via
 * addCompletedHandler:, and CPU encode timing via mach_absolute_time().
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Renderer/Metal/MetalRenderer.hpp>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <mach/mach_time.h>
#include <mutex>

namespace KanVerse::Renderer::Metal {

namespace {

/**
 * @struct PipelineTelemetry
 * @brief Thread-safe rolling telemetry state shared with Metal completion handlers.
 */
struct PipelineTelemetry {
  /// Number of recent GPU frame timings averaged for rolling GPU execution time.
  static constexpr std::size_t SAMPLE_COUNT{60};

  /// Most recent GPU execution duration in milliseconds.
  std::atomic<double> last_gpu_exec_ms{0.0};

  /// Rolling average GPU execution duration in milliseconds.
  std::atomic<double> avg_gpu_exec_ms{0.0};

  /// Minimum observed GPU execution duration in milliseconds.
  double min_gpu_exec_ms{0.0};

  /// Maximum observed GPU execution duration in milliseconds.
  double max_gpu_exec_ms{0.0};

  /// Ring buffer of recent GPU execution samples in milliseconds.
  std::array<double, SAMPLE_COUNT> gpu_samples{};

  /// Current write cursor into gpu_samples.
  std::size_t sample_index{0};

  /// Number of populated samples (up to SAMPLE_COUNT).
  std::size_t sample_count{0};

  /// Running sum of gpu_samples for O(1) rolling average calculation.
  double sample_sum{0.0};

  /// Mutex protecting rolling sample buffer updates on the Metal driver thread.
  std::mutex sample_mutex;

  /**
   * @brief Records a completed GPU command buffer execution duration.
   *
   * @param duration_ms GPU execution duration in milliseconds.
   */
  void record_gpu_sample(double duration_ms) noexcept {
    last_gpu_exec_ms.store(duration_ms, std::memory_order_relaxed);

    std::lock_guard<std::mutex> lock(sample_mutex);
    if (sample_count == 0) {
      min_gpu_exec_ms = duration_ms;
      max_gpu_exec_ms = duration_ms;
    } else {
      min_gpu_exec_ms = std::min(min_gpu_exec_ms, duration_ms);
      max_gpu_exec_ms = std::max(max_gpu_exec_ms, duration_ms);
    }

    sample_sum -= gpu_samples[sample_index];
    gpu_samples[sample_index] = duration_ms;
    sample_sum += duration_ms;

    sample_index = (sample_index + 1) % SAMPLE_COUNT;
    if (sample_count < SAMPLE_COUNT) {
      ++sample_count;
    }

    if (sample_count > 0) {
      avg_gpu_exec_ms.store(
        sample_sum / static_cast<double>(sample_count),
        std::memory_order_release);
    }
  }
};

} // namespace

/**
 * @struct MetalRenderer::Impl
 * @brief Internal Objective-C++ per-frame command state owned by MetalRenderer.
 */
struct MetalRenderer::Impl {
  /// Non-owning reference to the active MetalDevice.
  MetalDevice& device;

  /// Non-owning reference to the active MetalSwapchain.
  MetalSwapchain& swapchain;

  /// Strong ARC-managed reference to the current frame's drawable.
  id<CAMetalDrawable> current_drawable{nil};

  /// Strong ARC-managed reference to the current frame's command buffer.
  id<MTLCommandBuffer> current_command_buffer{nil};

  /// Strong ARC-managed reference to the current frame's render encoder.
  id<MTLRenderCommandEncoder> current_encoder{nil};

  /// Conversion factor from Mach absolute ticks to milliseconds.
  double ms_per_tick{0.0};

  /// Mach tick captured at begin_frame().
  std::uint64_t cpu_encode_start_ticks{0};

  /// Last measured CPU encode duration in milliseconds.
  double last_cpu_encode_ms{0.0};

  /// Shared telemetry state safely captured by Metal completion handler blocks.
  std::shared_ptr<PipelineTelemetry> telemetry{std::make_shared<PipelineTelemetry>()};

  /**
   * @brief Constructs Impl with references to the device and swapchain.
   *
   * @param in_device Active MetalDevice.
   * @param in_swapchain Active MetalSwapchain.
   */
  Impl(MetalDevice& in_device, MetalSwapchain& in_swapchain) noexcept
    : device(in_device)
    , swapchain(in_swapchain) {
    mach_timebase_info_data_t timebase{};
    mach_timebase_info(&timebase);
    if (timebase.denom != 0) {
      ms_per_tick =
        (static_cast<double>(timebase.numer) / static_cast<double>(timebase.denom)) * 1e-6;
    }
  }
};

MetalRenderer::MetalRenderer(MetalDevice& device, MetalSwapchain& swapchain) noexcept
  : m_impl(std::make_unique<Impl>(device, swapchain)) {
#if defined(DEBUG)
  @autoreleasepool {
    NSDictionary<NSString*, NSString*>* env = [[NSProcessInfo processInfo] environment];
    const bool debug_layer = [env[@"MTL_DEBUG_LAYER"] isEqualToString:@"1"];
    const bool shader_validation = [env[@"MTL_SHADER_VALIDATION"] isEqualToString:@"1"];
    KV_LOG_INFO("MetalRenderer initialized (DebugValidation: {}, ShaderValidation: {}).",
          debug_layer,
          shader_validation);
  }
#else
  KV_LOG_INFO("MetalRenderer initialized.");
#endif
}

MetalRenderer::~MetalRenderer() noexcept {
  if (!m_impl) {
    return;
  }

  @autoreleasepool {
    if (m_impl->current_encoder != nil) {
      [m_impl->current_encoder endEncoding];
      m_impl->current_encoder = nil;
    }
    m_impl->current_command_buffer = nil;
    m_impl->current_drawable = nil;
  }

  m_impl.reset();
  KV_LOG_INFO("MetalRenderer destroyed cleanly.");
}

void MetalRenderer::begin_frame(double r, double g, double b, double a) noexcept {
  if (!m_impl) {
    return;
  }

  if (m_impl->current_encoder != nil || m_impl->current_command_buffer != nil) {
    KV_LOG_WARN("MetalRenderer::begin_frame called while a previous frame is still active.");
    return;
  }

  m_impl->cpu_encode_start_ticks = mach_absolute_time();

  id<MTLCommandQueue> queue =
    (__bridge id<MTLCommandQueue>)m_impl->device.get_native_command_queue();
  assert(queue != nil && "MetalDevice command queue must be valid");
  if (queue == nil) {
    return;
  }

  void* raw_drawable = m_impl->swapchain.acquire_next_drawable();
  if (raw_drawable == nullptr) {
    return;
  }

  id<CAMetalDrawable> drawable = (__bridge id<CAMetalDrawable>)raw_drawable;
  id<MTLCommandBuffer> command_buffer = [queue commandBuffer];
  assert(command_buffer != nil && "MTLCommandQueue failed to allocate MTLCommandBuffer");
  if (command_buffer == nil) {
    return;
  }

  MTLRenderPassDescriptor* pass_descriptor = [MTLRenderPassDescriptor renderPassDescriptor];
  pass_descriptor.colorAttachments[0].texture = drawable.texture;
  pass_descriptor.colorAttachments[0].loadAction = MTLLoadActionClear;
  pass_descriptor.colorAttachments[0].storeAction = MTLStoreActionStore;
  pass_descriptor.colorAttachments[0].clearColor = MTLClearColorMake(r, g, b, a);

  id<MTLRenderCommandEncoder> encoder =
    [command_buffer renderCommandEncoderWithDescriptor:pass_descriptor];
  assert(encoder != nil && "MTLCommandBuffer failed to create MTLRenderCommandEncoder");
  if (encoder == nil) {
    return;
  }

  m_impl->current_drawable = drawable;
  m_impl->current_command_buffer = command_buffer;
  m_impl->current_encoder = encoder;
}

void MetalRenderer::end_frame() noexcept {
  if (!m_impl) {
    return;
  }

  if (m_impl->current_encoder != nil) {
    [m_impl->current_encoder endEncoding];
    m_impl->current_encoder = nil;
  }

  if (m_impl->current_command_buffer != nil) {
    if (m_impl->current_drawable != nil) {
      [m_impl->current_command_buffer presentDrawable:m_impl->current_drawable];
    }

    std::shared_ptr<PipelineTelemetry> telemetry = m_impl->telemetry;
    [m_impl->current_command_buffer addCompletedHandler:^(id<MTLCommandBuffer> buffer) {
      if (buffer.status == MTLCommandBufferStatusCompleted) {
        const CFTimeInterval gpu_seconds = buffer.GPUEndTime - buffer.GPUStartTime;
        if (gpu_seconds >= 0.0 && telemetry != nullptr) {
          telemetry->record_gpu_sample(gpu_seconds * 1000.0);
        }
      } else if (buffer.status == MTLCommandBufferStatusError) {
        const char* error_desc =
          (buffer.error != nil && buffer.error.localizedDescription != nil)
            ? [buffer.error.localizedDescription UTF8String]
            : "Unknown Metal command buffer error";
        KV_LOG_ERROR("Metal command buffer execution error: {}", error_desc);
        assert(false && "Metal command buffer completed with error");
      }
    }];

    const std::uint64_t encode_end_ticks = mach_absolute_time();
    m_impl->last_cpu_encode_ms =
      static_cast<double>(encode_end_ticks - m_impl->cpu_encode_start_ticks) * m_impl->ms_per_tick;

    [m_impl->current_command_buffer commit];
    m_impl->current_command_buffer = nil;
  }

  m_impl->current_drawable = nil;
}

void* MetalRenderer::get_current_command_buffer() const noexcept {
  if (!m_impl || m_impl->current_command_buffer == nil) {
    return nullptr;
  }
  return (__bridge void*)m_impl->current_command_buffer;
}

void* MetalRenderer::get_current_encoder() const noexcept {
  if (!m_impl || m_impl->current_encoder == nil) {
    return nullptr;
  }
  return (__bridge void*)m_impl->current_encoder;
}

double MetalRenderer::get_last_cpu_encode_time_ms() const noexcept {
  return m_impl ? m_impl->last_cpu_encode_ms : 0.0;
}

double MetalRenderer::get_last_gpu_execution_time_ms() const noexcept {
  if (!m_impl || !m_impl->telemetry) {
    return 0.0;
  }
  return m_impl->telemetry->last_gpu_exec_ms.load(std::memory_order_acquire);
}

double MetalRenderer::get_avg_gpu_execution_time_ms() const noexcept {
  if (!m_impl || !m_impl->telemetry) {
    return 0.0;
  }
  return m_impl->telemetry->avg_gpu_exec_ms.load(std::memory_order_acquire);
}

} // namespace KanVerse::Renderer::Metal
