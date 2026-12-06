/**
 * @file MetalDevice.mm
 * @brief Objective-C++ implementation of KanVerse::Graphics::Metal::MetalDevice.
 *
 * Acquires MTLCreateSystemDefaultDevice(), caches GPU hardware properties
 * without runtime heap allocations, creates the root MTLCommandQueue, and logs
 * startup GPU telemetry.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Graphics/Metal/MetalDevice.hpp>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <array>
#include <cstdio>

namespace KanVerse::Graphics::Metal {

/**
 * @struct MetalDevice::Impl
 * @brief Internal Objective-C++ state owned by MetalDevice.
 */
struct MetalDevice::Impl {
  /// Strong ARC-managed reference to the default Metal GPU device.
  id<MTLDevice> device{nil};

  /// Strong ARC-managed reference to the master Metal command queue.
  id<MTLCommandQueue> command_queue{nil};

  /// Fixed stack/inline buffer storing the UTF-8 GPU device name.
  std::array<char, 256> device_name{};

  /// Length of the cached UTF-8 GPU device name in bytes.
  std::size_t device_name_length{0};

  /// Cached low-power GPU flag.
  bool low_power{false};

  /// Cached headless GPU flag.
  bool headless{false};

  /// Cached maximum MTLBuffer size in bytes.
  std::uint64_t max_buffer_length{0};
};

MetalDevice::MetalDevice() noexcept
  : m_impl(std::make_unique<Impl>()) {
  @autoreleasepool {
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();
    if (device == nil) {
      KV_LOG_FATAL("Failed to acquire default Metal GPU device.");
      return;
    }

    const char* utf8_name = [[device name] UTF8String];
    if (utf8_name != nullptr) {
      const int written = std::snprintf(
        m_impl->device_name.data(),
        m_impl->device_name.size(),
        "%s",
        utf8_name);
      if (written > 0) {
        const std::size_t max_len = m_impl->device_name.size() - 1;
        m_impl->device_name_length =
          static_cast<std::size_t>(written) < max_len
            ? static_cast<std::size_t>(written)
            : max_len;
      }
    }

    m_impl->low_power = ([device isLowPower] == YES);
    m_impl->headless = ([device isHeadless] == YES);
    m_impl->max_buffer_length = static_cast<std::uint64_t>([device maxBufferLength]);

    id<MTLCommandQueue> queue = [device newCommandQueue];
    if (queue == nil) {
      KV_LOG_ERROR("Failed to create MTLCommandQueue for Metal device.");
    }

    m_impl->device = device;
    m_impl->command_queue = queue;

    KV_LOG_INFO("Metal GPU Initialized: {} (LowPower: {}, Headless: {}, MaxBuffer: {} MB)",
          get_device_name(),
          m_impl->low_power,
          m_impl->headless,
          m_impl->max_buffer_length / (1024ULL * 1024ULL));
  }
}

MetalDevice::~MetalDevice() noexcept {
  if (!m_impl) {
    return;
  }

  @autoreleasepool {
    m_impl->command_queue = nil;
    m_impl->device = nil;
  }

  m_impl.reset();
  KV_LOG_INFO("MetalDevice destroyed cleanly.");
}

void* MetalDevice::get_native_device() const noexcept {
  if (!m_impl || m_impl->device == nil) {
    return nullptr;
  }
  return (__bridge void*)m_impl->device;
}

void* MetalDevice::get_native_command_queue() const noexcept {
  if (!m_impl || m_impl->command_queue == nil) {
    return nullptr;
  }
  return (__bridge void*)m_impl->command_queue;
}

std::string_view MetalDevice::get_device_name() const noexcept {
  if (!m_impl || m_impl->device_name_length == 0) {
    return "Unknown Metal Device";
  }
  return std::string_view{m_impl->device_name.data(), m_impl->device_name_length};
}

bool MetalDevice::is_low_power() const noexcept {
  return m_impl && m_impl->low_power;
}

bool MetalDevice::is_headless() const noexcept {
  return m_impl && m_impl->headless;
}

std::uint64_t MetalDevice::get_max_buffer_length() const noexcept {
  return m_impl ? m_impl->max_buffer_length : 0ULL;
}

} // namespace KanVerse::Graphics::Metal
