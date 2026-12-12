/**
 * @file MetalTexture.mm
 * @brief Objective-C++ implementation of KanVerse::Renderer::Texture2D.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Renderer/Metal/MetalTexture.hpp>

#import <AppKit/AppKit.h>
#import <Metal/Metal.h>

#include <vector>

namespace KanVerse::Renderer {

struct Texture2D::Impl {
  id<MTLTexture> texture{nil};
  id<MTLSamplerState> sampler{nil};
  std::uint32_t width{0};
  std::uint32_t height{0};
};

Texture2D::Texture2D(Metal::MetalDevice& device,
                     std::uint32_t width,
                     std::uint32_t height,
                     const void* data) noexcept
  : m_impl(std::make_unique<Impl>()) {
  if (width == 0 || height == 0) {
    KV_LOG_ERROR("Texture2D creation failed: dimensions must be > 0.");
    return;
  }

  @autoreleasepool {
    id<MTLDevice> mtl_device = (__bridge id<MTLDevice>)device.get_native_device();
    if (mtl_device == nil) {
      KV_LOG_ERROR("Texture2D creation failed: MetalDevice is null.");
      return;
    }

    MTLTextureDescriptor* desc =
      [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                         width:static_cast<NSUInteger>(width)
                                                        height:static_cast<NSUInteger>(height)
                                                     mipmapped:NO];
    desc.usage = MTLTextureUsageShaderRead;
    desc.storageMode = MTLStorageModeShared;

    id<MTLTexture> texture = [mtl_device newTextureWithDescriptor:desc];
    if (texture == nil) {
      KV_LOG_ERROR("Texture2D creation failed: newTextureWithDescriptor returned nil.");
      return;
    }

    MTLSamplerDescriptor* samp_desc = [[MTLSamplerDescriptor alloc] init];
    samp_desc.minFilter = MTLSamplerMinMagFilterLinear;
    samp_desc.magFilter = MTLSamplerMinMagFilterLinear;
    samp_desc.mipFilter = MTLSamplerMipFilterLinear;
    samp_desc.sAddressMode = MTLSamplerAddressModeRepeat;
    samp_desc.tAddressMode = MTLSamplerAddressModeRepeat;
    samp_desc.maxAnisotropy = 8;

    id<MTLSamplerState> sampler = [mtl_device newSamplerStateWithDescriptor:samp_desc];
    if (sampler == nil) {
      KV_LOG_ERROR("Texture2D creation failed: newSamplerStateWithDescriptor returned nil.");
      return;
    }

    m_impl->texture = texture;
    m_impl->sampler = sampler;
    m_impl->width = width;
    m_impl->height = height;

    if (data != nullptr) {
      set_data(data, static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4UZ);
    }
  }
}

Texture2D::~Texture2D() noexcept {
  if (!m_impl) {
    return;
  }
  @autoreleasepool {
    m_impl->sampler = nil;
    m_impl->texture = nil;
  }
  m_impl.reset();
}

Texture2D::Texture2D(Texture2D&&) noexcept = default;
Texture2D& Texture2D::operator=(Texture2D&&) noexcept = default;

std::shared_ptr<Texture2D> Texture2D::create(Metal::MetalDevice& device,
                                             std::uint32_t width,
                                             std::uint32_t height,
                                             const void* data) {
  return std::make_shared<Texture2D>(device, width, height, data);
}

std::shared_ptr<Texture2D> Texture2D::create_white_texture(Metal::MetalDevice& device) {
  constexpr std::uint32_t k_white_pixel = 0xFFFF'FFFFU;
  return create(device, 1U, 1U, &k_white_pixel);
}

std::shared_ptr<Texture2D> Texture2D::create_checkerboard(Metal::MetalDevice& device,
                                                          std::uint32_t width,
                                                          std::uint32_t height,
                                                          std::uint32_t check_size) {
  const std::uint32_t safe_check = (check_size > 0U) ? check_size : 1U;
  std::vector<std::uint32_t> pixels(
    static_cast<std::size_t>(width) * static_cast<std::size_t>(height),
    0xFFFF'FFFFU);

  for (std::uint32_t y = 0; y < height; ++y) {
    for (std::uint32_t x = 0; x < width; ++x) {
      const bool even = (((x / safe_check) + (y / safe_check)) % 2U) == 0U;
      // ABGR little-endian for RGBA8Unorm: light grey vs dark slate
      pixels[(static_cast<std::size_t>(y) * width) + x] =
        even ? 0xFFE6'E6E6U : 0xFF33'3338U;
    }
  }

  auto tex = create(device, width, height, pixels.data());
  KV_LOG_INFO("Generated {}x{} checkerboard Texture2D (MTLPixelFormatRGBA8Unorm)",
              width,
              height);
  return tex;
}

std::shared_ptr<Texture2D> Texture2D::load_from_file(Metal::MetalDevice& device,
                                                     const std::string& file_path) {
  @autoreleasepool {
    NSString* ns_path = [NSString stringWithUTF8String:file_path.c_str()];
    NSImage* image = (ns_path != nil) ? [[NSImage alloc] initWithContentsOfFile:ns_path] : nil;
    if (image == nil) {
      KV_LOG_WARN("Texture2D::load_from_file failed to open '{}'.", file_path);
      return nullptr;
    }

    NSRect rect = NSMakeRect(0.0, 0.0, image.size.width, image.size.height);
    CGImageRef cg_image = [image CGImageForProposedRect:&rect context:nil hints:nil];
    if (cg_image == nil) {
      KV_LOG_WARN("Texture2D::load_from_file failed to decode '{}'.", file_path);
      return nullptr;
    }

    const std::uint32_t width = static_cast<std::uint32_t>(CGImageGetWidth(cg_image));
    const std::uint32_t height = static_cast<std::uint32_t>(CGImageGetHeight(cg_image));
    if (width == 0U || height == 0U) {
      return nullptr;
    }

    std::vector<std::uint8_t> pixels(
      static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4UZ,
      0U);
    CGColorSpaceRef color_space = CGColorSpaceCreateDeviceRGB();
    CGContextRef context = CGBitmapContextCreate(
      pixels.data(),
      width,
      height,
      8,
      static_cast<std::size_t>(width) * 4UZ,
      color_space,
      static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedLast) |
        static_cast<CGBitmapInfo>(kCGBitmapByteOrder32Big));
    CGColorSpaceRelease(color_space);

    if (context == nil) {
      return nullptr;
    }

    CGContextDrawImage(context, CGRectMake(0.0, 0.0, width, height), cg_image);
    CGContextRelease(context);

    auto tex = create(device, width, height, pixels.data());
    KV_LOG_INFO("Loaded brand logo: {} (Texture2D {}x{})", file_path, width, height);
    return tex;
  }
}

void Texture2D::set_data(const void* data, std::size_t size) noexcept {
  if (!m_impl || m_impl->texture == nil || data == nullptr) {
    return;
  }

  const std::size_t expected_size =
    static_cast<std::size_t>(m_impl->width) * static_cast<std::size_t>(m_impl->height) * 4UZ;
  if (size < expected_size) {
    KV_LOG_ERROR("Texture2D::set_data ignored: buffer size {} < expected {}.",
                 size,
                 expected_size);
    return;
  }

  @autoreleasepool {
    const MTLRegion region = MTLRegionMake2D(
      0,
      0,
      static_cast<NSUInteger>(m_impl->width),
      static_cast<NSUInteger>(m_impl->height));
    [m_impl->texture replaceRegion:region
                       mipmapLevel:0
                         withBytes:data
                       bytesPerRow:static_cast<NSUInteger>(m_impl->width * 4U)];
  }
}

void Texture2D::bind(void* native_encoder, std::uint32_t slot) const noexcept {
  if (!m_impl || m_impl->texture == nil || m_impl->sampler == nil || native_encoder == nullptr) {
    return;
  }

  @autoreleasepool {
    id<MTLRenderCommandEncoder> encoder = (__bridge id<MTLRenderCommandEncoder>)native_encoder;
    [encoder setFragmentTexture:m_impl->texture atIndex:static_cast<NSUInteger>(slot)];
    [encoder setFragmentSamplerState:m_impl->sampler atIndex:static_cast<NSUInteger>(slot)];
  }
}

std::uint32_t Texture2D::get_width() const noexcept {
  return m_impl ? m_impl->width : 0U;
}

std::uint32_t Texture2D::get_height() const noexcept {
  return m_impl ? m_impl->height : 0U;
}

void* Texture2D::get_native_texture() const noexcept {
  if (!m_impl || m_impl->texture == nil) {
    return nullptr;
  }
  return (__bridge void*)m_impl->texture;
}

void* Texture2D::get_native_sampler() const noexcept {
  if (!m_impl || m_impl->sampler == nil) {
    return nullptr;
  }
  return (__bridge void*)m_impl->sampler;
}

} // namespace KanVerse::Renderer
