/**
 * @file MetalDevice.hpp
 * @brief Apple Metal GPU device and master command queue abstraction.
 *
 * Declares KanVerse::Renderer::Metal::MetalDevice, which acquires the default
 * Apple Silicon/macOS MTLDevice, caches hardware capabilities, and owns the
 * root MTLCommandQueue behind an opaque PIMPL boundary.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <cstdint>
#include <memory>
#include <string_view>

namespace KanVerse::Renderer::Metal {

/**
 * @class MetalDevice
 * @brief RAII wrapper around Apple Metal's MTLDevice and root MTLCommandQueue.
 *
 * Isolates Objective-C Metal types from pure C++23 engine headers while
 * exposing opaque native handles and cached GPU capability queries.
 */
class MetalDevice final {
public:
  /**
   * @brief Acquires the system default Metal GPU and creates a command queue.
   *
   * Queries device name, low-power status, headless status, and maximum buffer
   * length, then logs GPU telemetry via KV_LOG_INFO.
   */
  explicit MetalDevice() noexcept;

  /**
   * @brief Releases the Metal command queue and device handle via RAII.
   */
  ~MetalDevice() noexcept;

  /// Non-copyable GPU device resource.
  MetalDevice(const MetalDevice&) = delete;
  /// Non-copyable GPU device resource.
  MetalDevice& operator=(const MetalDevice&) = delete;
  /// Non-movable GPU device resource.
  MetalDevice(MetalDevice&&) = delete;
  /// Non-movable GPU device resource.
  MetalDevice& operator=(MetalDevice&&) = delete;

  /**
   * @brief Returns the underlying id<MTLDevice> handle.
   *
   * @return Opaque pointer bridged from id<MTLDevice>, or nullptr if unavailable.
   */
  [[nodiscard]] void* get_native_device() const noexcept;

  /**
   * @brief Returns the underlying root id<MTLCommandQueue> handle.
   *
   * @return Opaque pointer bridged from id<MTLCommandQueue>, or nullptr if unavailable.
   */
  [[nodiscard]] void* get_native_command_queue() const noexcept;

  /**
   * @brief Returns the human-readable Metal GPU device name.
   *
   * @return Non-owning std::string_view of the cached GPU name.
   */
  [[nodiscard]] std::string_view get_device_name() const noexcept;

  /**
   * @brief Indicates whether the Metal device is a low-power GPU.
   *
   * @return true if the GPU is classified as low-power, false otherwise.
   */
  [[nodiscard]] bool is_low_power() const noexcept;

  /**
   * @brief Indicates whether the Metal device is headless (no display attached).
   *
   * @return true if the GPU is headless, false otherwise.
   */
  [[nodiscard]] bool is_headless() const noexcept;

  /**
   * @brief Returns the maximum supported MTLBuffer allocation size in bytes.
   *
   * @return Maximum buffer length in bytes.
   */
  [[nodiscard]] std::uint64_t get_max_buffer_length() const noexcept;

private:
  /// Forward-declared Objective-C++ Metal device state.
  struct Impl;

  /// RAII-owned pointer to the Objective-C++ Metal device and command queue.
  std::unique_ptr<Impl> m_impl;
};

} // namespace KanVerse::Renderer::Metal

namespace KanVerse::Graphics {
namespace Metal = ::KanVerse::Renderer::Metal;
} // namespace KanVerse::Graphics
