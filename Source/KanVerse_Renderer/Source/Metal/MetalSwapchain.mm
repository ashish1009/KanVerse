/**
 * @file MetalSwapchain.mm
 * @brief Objective-C++ implementation of KanVerse::Renderer::Metal::MetalSwapchain.
 *
 * Creates and configures CAMetalLayer on the target NSWindow's contentView,
 * tracks NSWindowDidResizeNotification for dynamic HiDPI drawable resizing,
 * and acquires CAMetalDrawable surfaces per frame.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Renderer/Metal/MetalSwapchain.hpp>

#import <AppKit/AppKit.h>
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>

#include <algorithm>

namespace KanVerse::Renderer::Metal {

/**
 * @struct MetalSwapchain::Impl
 * @brief Internal Objective-C++ state owned by MetalSwapchain.
 */
struct MetalSwapchain::Impl {
  /// Strong ARC-managed reference to the owning Metal GPU device.
  id<MTLDevice> device{nil};

  /// Weak non-owning reference to the host NSWindow.
  __weak NSWindow* window{nil};

  /// Strong ARC-managed reference to the QuartzCore Metal layer.
  CAMetalLayer* layer{nil};

  /// Strong ARC-managed 32-bit float depth buffer texture matching drawableSize.
  id<MTLTexture> depth_texture{nil};

  /// Opaque notification observer token for NSWindowDidResizeNotification.
  id resize_observer{nil};

  /// Cached physical drawable width in pixels.
  std::uint32_t drawable_width{0};

  /// Cached physical drawable height in pixels.
  std::uint32_t drawable_height{0};

  /**
   * @brief Allocates or recreates the private Depth32Float attachment texture.
   *
   * @param width Physical pixel width (>= 1).
   * @param height Physical pixel height (>= 1).
   */
  void rebuild_depth_texture(std::uint32_t width, std::uint32_t height) noexcept {
    if (device == nil || width == 0 || height == 0) {
      return;
    }

    MTLTextureDescriptor* depth_desc = [MTLTextureDescriptor
      texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float
                                   width:static_cast<NSUInteger>(width)
                                  height:static_cast<NSUInteger>(height)
                               mipmapped:NO];
    depth_desc.storageMode = MTLStorageModePrivate;
    depth_desc.usage = MTLTextureUsageRenderTarget;

    depth_texture = [device newTextureWithDescriptor:depth_desc];
  }
};

MetalSwapchain::MetalSwapchain(MetalDevice& device, void* native_window_handle) noexcept
  : m_impl(std::make_unique<Impl>()) {
  @autoreleasepool {
    id<MTLDevice> mtl_device = (__bridge id<MTLDevice>)device.get_native_device();
    NSWindow* window = (__bridge NSWindow*)native_window_handle;

    if (mtl_device == nil || window == nil) {
      KV_LOG_ERROR("MetalSwapchain initialization failed: invalid device or window handle.");
      return;
    }

    NSView* content_view = [window contentView];
    if (content_view == nil) {
      KV_LOG_ERROR("MetalSwapchain initialization failed: NSWindow has no contentView.");
      return;
    }

    CAMetalLayer* layer = [CAMetalLayer layer];
    layer.device = mtl_device;
    layer.pixelFormat = MTLPixelFormatBGRA8Unorm;
    layer.framebufferOnly = YES;
    layer.displaySyncEnabled = YES;

    [content_view setWantsLayer:YES];
    [content_view setLayer:layer];

    m_impl->device = mtl_device;
    m_impl->window = window;
    m_impl->layer = layer;

    const NSRect bounds = [content_view bounds];
    resize(
      static_cast<std::uint32_t>(std::max<CGFloat>(bounds.size.width, 1.0)),
      static_cast<std::uint32_t>(std::max<CGFloat>(bounds.size.height, 1.0)));

    Impl* impl_ptr = m_impl.get();
    m_impl->resize_observer = [[NSNotificationCenter defaultCenter]
      addObserverForName:NSWindowDidResizeNotification
                  object:window
                   queue:[NSOperationQueue mainQueue]
              usingBlock:^(NSNotification* notification) {
                (void)notification;
                NSWindow* observed_window = impl_ptr->window;
                if (observed_window == nil || impl_ptr->layer == nil) {
                  return;
                }
                NSView* observed_view = [observed_window contentView];
                if (observed_view == nil) {
                  return;
                }
                const NSRect view_bounds = [observed_view bounds];
                const CGFloat scale = [observed_window backingScaleFactor];
                const std::uint32_t new_w = static_cast<std::uint32_t>(
                  std::max<CGFloat>(view_bounds.size.width, 1.0) * scale);
                const std::uint32_t new_h = static_cast<std::uint32_t>(
                  std::max<CGFloat>(view_bounds.size.height, 1.0) * scale);

                impl_ptr->layer.contentsScale = scale;
                impl_ptr->layer.drawableSize = CGSizeMake(
                  static_cast<CGFloat>(new_w),
                  static_cast<CGFloat>(new_h));
                impl_ptr->drawable_width = new_w;
                impl_ptr->drawable_height = new_h;
                impl_ptr->rebuild_depth_texture(new_w, new_h);
              }];

    KV_LOG_INFO("MetalSwapchain initialized: {}x{} (Scale: {:.1f}x, Format: BGRA8Unorm, VSync: ON)",
          m_impl->drawable_width,
          m_impl->drawable_height,
          static_cast<double>(layer.contentsScale));
  }
}

MetalSwapchain::~MetalSwapchain() noexcept {
  if (!m_impl) {
    return;
  }

  @autoreleasepool {
    if (m_impl->resize_observer != nil) {
      [[NSNotificationCenter defaultCenter] removeObserver:m_impl->resize_observer];
      m_impl->resize_observer = nil;
    }
    m_impl->layer = nil;
    m_impl->depth_texture = nil;
    m_impl->device = nil;
    m_impl->window = nil;
  }

  m_impl.reset();
  KV_LOG_INFO("MetalSwapchain destroyed cleanly.");
}

void MetalSwapchain::resize(std::uint32_t width, std::uint32_t height) noexcept {
  if (!m_impl || m_impl->layer == nil) {
    return;
  }

  @autoreleasepool {
    NSWindow* window = m_impl->window;
    const CGFloat scale = (window != nil) ? [window backingScaleFactor] : 1.0;

    const std::uint32_t clamped_w = std::max<std::uint32_t>(width, 1U);
    const std::uint32_t clamped_h = std::max<std::uint32_t>(height, 1U);

    const std::uint32_t drawable_w = static_cast<std::uint32_t>(
      static_cast<CGFloat>(clamped_w) * scale);
    const std::uint32_t drawable_h = static_cast<std::uint32_t>(
      static_cast<CGFloat>(clamped_h) * scale);

    m_impl->layer.contentsScale = scale;
    m_impl->layer.drawableSize = CGSizeMake(
      static_cast<CGFloat>(drawable_w),
      static_cast<CGFloat>(drawable_h));

    m_impl->drawable_width = drawable_w;
    m_impl->drawable_height = drawable_h;
    m_impl->rebuild_depth_texture(drawable_w, drawable_h);
  }
}

void* MetalSwapchain::acquire_next_drawable() noexcept {
  if (!m_impl || m_impl->layer == nil) {
    return nullptr;
  }

  id<CAMetalDrawable> drawable = [m_impl->layer nextDrawable];
  return (__bridge void*)drawable;
}

void* MetalSwapchain::get_native_layer() const noexcept {
  if (!m_impl || m_impl->layer == nil) {
    return nullptr;
  }
  return (__bridge void*)m_impl->layer;
}

void* MetalSwapchain::get_depth_texture() const noexcept {
  if (!m_impl || m_impl->depth_texture == nil) {
    return nullptr;
  }
  return (__bridge void*)m_impl->depth_texture;
}

std::uint32_t MetalSwapchain::get_drawable_width() const noexcept {
  return m_impl ? m_impl->drawable_width : 0U;
}

std::uint32_t MetalSwapchain::get_drawable_height() const noexcept {
  return m_impl ? m_impl->drawable_height : 0U;
}

} // namespace KanVerse::Renderer::Metal
