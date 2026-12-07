/**
 * @file MetalBuffer.mm
 * @brief Objective-C++ implementation of KanVerse::Renderer::Metal::MetalBuffer.
 *
 * Allocates MTLResourceStorageModeShared buffers on Apple Silicon unified
 * memory and performs bounds-checked CPU-to-GPU memory copies under ARC.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Renderer/Metal/MetalBuffer.hpp>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <cassert>
#include <cstring>

namespace KanVerse::Renderer::Metal {

/**
 * @struct MetalBuffer::Impl
 * @brief Internal Objective-C++ state owned by MetalBuffer.
 */
struct MetalBuffer::Impl {
  /// Strong ARC-managed reference to the Metal GPU buffer.
  id<MTLBuffer> buffer{nil};

  /// Allocated buffer size in bytes.
  std::size_t size{0};

  /// Semantic buffer usage type.
  BufferType type{BufferType::Vertex};
};

MetalBuffer::MetalBuffer(MetalDevice& device,
                         const void* data,
                         std::size_t size,
                         BufferType type) noexcept
  : m_impl(std::make_unique<Impl>()) {
  m_impl->size = size;
  m_impl->type = type;

  if (size == 0) {
    KV_LOG_ERROR("MetalBuffer allocation failed: requested size is 0 bytes.");
    return;
  }

  @autoreleasepool {
    id<MTLDevice> mtl_device = (__bridge id<MTLDevice>)device.get_native_device();
    if (mtl_device == nil) {
      KV_LOG_ERROR("MetalBuffer allocation failed: MetalDevice is null.");
      m_impl->size = 0;
      return;
    }

    id<MTLBuffer> gpu_buffer = nil;
    if (data != nullptr) {
      gpu_buffer = [mtl_device newBufferWithBytes:data
                                           length:size
                                          options:MTLResourceStorageModeShared];
    } else {
      gpu_buffer = [mtl_device newBufferWithLength:size
                                           options:MTLResourceStorageModeShared];
    }

    if (gpu_buffer == nil) {
      KV_LOG_ERROR("MetalBuffer failed to allocate {} bytes.", size);
      m_impl->size = 0;
      return;
    }

    m_impl->buffer = gpu_buffer;
  }
}

MetalBuffer::~MetalBuffer() noexcept {
  if (!m_impl) {
    return;
  }

  @autoreleasepool {
    m_impl->buffer = nil;
  }

  m_impl.reset();
}

MetalBuffer::MetalBuffer(MetalBuffer&& other) noexcept = default;
MetalBuffer& MetalBuffer::operator=(MetalBuffer&& other) noexcept = default;

void MetalBuffer::set_data(const void* data,
                           std::size_t size,
                           std::size_t offset) noexcept {
  if (!m_impl || m_impl->buffer == nil || data == nullptr || size == 0) {
    return;
  }

  if (offset > m_impl->size || size > (m_impl->size - offset)) {
    KV_LOG_ERROR("MetalBuffer::set_data out of bounds (offset {}, size {}, capacity {}).",
          offset,
          size,
          m_impl->size);
    assert(false && "MetalBuffer::set_data out of bounds");
    return;
  }

  auto* dst = static_cast<std::byte*>([m_impl->buffer contents]);
  if (dst == nullptr) {
    KV_LOG_ERROR("MetalBuffer::set_data failed: buffer contents pointer is null.");
    return;
  }

  std::memcpy(dst + offset, data, size);
}

void* MetalBuffer::get_native_buffer() const noexcept {
  if (!m_impl || m_impl->buffer == nil) {
    return nullptr;
  }
  return (__bridge void*)m_impl->buffer;
}

std::size_t MetalBuffer::get_size() const noexcept {
  return m_impl ? m_impl->size : 0UZ;
}

BufferType MetalBuffer::get_type() const noexcept {
  return m_impl ? m_impl->type : BufferType::Vertex;
}

} // namespace KanVerse::Renderer::Metal
