/**
 * @file MetalDepthState.mm
 * @brief Objective-C++ implementation of KanVerse::Renderer::Metal::MetalDepthState.
 *
 * Allocates an MTLDepthStencilDescriptor with MTLCompareFunctionLess and
 * creates id<MTLDepthStencilState> under Automatic Reference Counting (-fobjc-arc).
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Renderer/Metal/MetalDepthState.hpp>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

namespace KanVerse::Renderer::Metal {

/**
 * @struct MetalDepthState::Impl
 * @brief Internal Objective-C++ state owned by MetalDepthState.
 */
struct MetalDepthState::Impl {
  /// Strong ARC-managed reference to the Metal depth-stencil state.
  id<MTLDepthStencilState> depth_state{nil};
};

MetalDepthState::MetalDepthState(MetalDevice& device, bool depth_write) noexcept
  : m_impl(std::make_unique<Impl>()) {
  @autoreleasepool {
    id<MTLDevice> mtl_device = (__bridge id<MTLDevice>)device.get_native_device();
    if (mtl_device == nil) {
      KV_LOG_ERROR("MetalDepthState creation failed: MetalDevice is null.");
      return;
    }

    MTLDepthStencilDescriptor* desc = [[MTLDepthStencilDescriptor alloc] init];
    desc.depthCompareFunction = MTLCompareFunctionLess;
    desc.depthWriteEnabled = depth_write ? YES : NO;

    id<MTLDepthStencilState> state = [mtl_device newDepthStencilStateWithDescriptor:desc];
    if (state == nil) {
      KV_LOG_ERROR("MetalDepthState failed to create MTLDepthStencilState.");
      return;
    }

    m_impl->depth_state = state;
    KV_LOG_INFO("MetalDepthState initialized (Compare: Less, DepthWrite: {}).", depth_write);
  }
}

MetalDepthState::~MetalDepthState() noexcept {
  if (!m_impl) {
    return;
  }

  @autoreleasepool {
    m_impl->depth_state = nil;
  }

  m_impl.reset();
}

void* MetalDepthState::get_native_depth_state() const noexcept {
  if (!m_impl || m_impl->depth_state == nil) {
    return nullptr;
  }
  return (__bridge void*)m_impl->depth_state;
}

} // namespace KanVerse::Renderer::Metal
