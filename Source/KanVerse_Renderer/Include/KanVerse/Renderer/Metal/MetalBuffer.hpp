/**
 * @file MetalBuffer.hpp
 * @brief Apple Metal GPU buffer abstraction for vertex, index, and uniform data.
 *
 * Declares KanVerse::Renderer::Metal::BufferType and
 * KanVerse::Renderer::Metal::MetalBuffer wrapping id<MTLBuffer> with
 * MTLResourceStorageModeShared for coherent Apple Silicon CPU-GPU memory
 * uploads behind a PIMPL boundary.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Renderer/Metal/MetalDevice.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

namespace KanVerse::Renderer::Metal {

/**
 * @enum BufferType
 * @brief Semantic usage classification for Metal GPU buffers.
 */
enum class BufferType : std::uint8_t {
  /// Interleaved or attribute-stream vertex buffer.
  Vertex = 0,
  /// Index buffer (16-bit or 32-bit unsigned indices).
  Index,
  /// Constant / uniform shader parameter buffer.
  Uniform
};

/**
 * @class MetalBuffer
 * @brief RAII wrapper around Metal's id<MTLBuffer> (MTLResourceStorageModeShared).
 *
 * Supports initial upload, dynamic CPU-to-GPU updates via set_data(), move
 * ownership transfer, and typed span construction.
 */
class MetalBuffer final {
public:
  /**
   * @brief Allocates a shared Metal GPU buffer and optionally uploads initial data.
   *
   * @param device Initialized MetalDevice owning the MTLDevice.
   * @param data Pointer to initial bytes to copy, or nullptr for uninitialized allocation.
   * @param size Total buffer size in bytes (must be > 0).
   * @param type Semantic buffer usage classification (defaults to BufferType::Vertex).
   */
  explicit MetalBuffer(MetalDevice& device,
                       const void* data,
                       std::size_t size,
                       BufferType type = BufferType::Vertex) noexcept;

  /**
   * @brief Releases the underlying id<MTLBuffer> via RAII.
   */
  ~MetalBuffer() noexcept;

  /// Non-copyable GPU buffer resource.
  MetalBuffer(const MetalBuffer&) = delete;
  /// Non-copyable GPU buffer resource.
  MetalBuffer& operator=(const MetalBuffer&) = delete;

  /**
   * @brief Move-constructs a MetalBuffer transferring GPU buffer ownership.
   *
   * @param other Source MetalBuffer to move from.
   */
  MetalBuffer(MetalBuffer&& other) noexcept;

  /**
   * @brief Move-assigns a MetalBuffer transferring GPU buffer ownership.
   *
   * @param other Source MetalBuffer to move from.
   * @return Reference to *this.
   */
  MetalBuffer& operator=(MetalBuffer&& other) noexcept;

  /**
   * @brief Creates a MetalBuffer initialized from a contiguous span of elements.
   *
   * @tparam T Element type.
   * @param device Initialized MetalDevice.
   * @param elements Contiguous span of elements to upload.
   * @param type Semantic buffer usage classification.
   * @return Newly constructed MetalBuffer owning the uploaded data.
   */
  template <typename T>
  [[nodiscard]] static MetalBuffer create(MetalDevice& device,
                                          std::span<const T> elements,
                                          BufferType type = BufferType::Vertex) noexcept {
    return MetalBuffer{device, elements.data(), elements.size_bytes(), type};
  }

  /**
   * @brief Copies CPU data into the shared GPU buffer at the given byte offset.
   *
   * @param data Source pointer to copy from (must not be nullptr).
   * @param size Number of bytes to copy (offset + size <= get_size()).
   * @param offset Byte offset into the destination buffer (defaults to 0).
   */
  void set_data(const void* data, std::size_t size, std::size_t offset = 0) noexcept;

  /**
   * @brief Returns the underlying id<MTLBuffer> handle.
   *
   * @return Opaque pointer bridged from id<MTLBuffer>, or nullptr if invalid.
   */
  [[nodiscard]] void* get_native_buffer() const noexcept;

  /**
   * @brief Returns the allocated capacity of the buffer in bytes.
   *
   * @return Buffer size in bytes.
   */
  [[nodiscard]] std::size_t get_size() const noexcept;

  /**
   * @brief Returns the semantic usage type of this buffer.
   *
   * @return BufferType value.
   */
  [[nodiscard]] BufferType get_type() const noexcept;

private:
  /// Forward-declared Objective-C++ Metal buffer state.
  struct Impl;

  /// RAII-owned pointer to the Objective-C++ Metal buffer state.
  std::unique_ptr<Impl> m_impl;
};

} // namespace KanVerse::Renderer::Metal
