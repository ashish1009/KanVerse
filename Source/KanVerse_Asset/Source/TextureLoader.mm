/**
 * @file TextureLoader.mm
 * @brief Objective-C++ Apple Metal texture decoder, mipmap generator, and fallback.
 *
 * Uses ImageIO + CoreGraphics for RGBA8 decoding and MTLBlitCommandEncoder
 * for GPU mipmap generation without external dependencies.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Asset/TextureLoader.hpp>
#include <KanVerse/Core/Logger.hpp>

#import <CoreGraphics/CoreGraphics.h>
#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>
#import <Metal/Metal.h>

#include <algorithm>
#include <bit>
#include <vector>

namespace KanVerse::Asset {

namespace {

[[nodiscard]] std::uint64_t compute_mip_chain_bytes(
  std::uint32_t width,
  std::uint32_t height,
  std::uint32_t mipLevels) noexcept {
  std::uint64_t total{0ULL};
  for (std::uint32_t level = 0U; level < mipLevels; ++level) {
    const std::uint32_t w = std::max(1U, width >> level);
    const std::uint32_t h = std::max(1U, height >> level);
    total += static_cast<std::uint64_t>(w) * static_cast<std::uint64_t>(h) * 4ULL;
  }
  return total;
}

[[nodiscard]] TextureLoadResult upload_cg_image(
  id<MTLDevice> device,
  id<MTLCommandQueue> queue,
  AssetHandle handle,
  CGImageRef cgImage,
  const TextureLoadOptions& options) {
  if (cgImage == nullptr) {
    return TextureLoader::create_fallback_texture((__bridge void*)device, handle);
  }

  const std::size_t rawWidth = CGImageGetWidth(cgImage);
  const std::size_t rawHeight = CGImageGetHeight(cgImage);
  if (rawWidth == 0U || rawHeight == 0U ||
      rawWidth > 16384U || rawHeight > 16384U) {
    KV_LOG_ERROR("TextureLoader invalid image dimensions {}x{} for handle {}.",
                 rawWidth, rawHeight, handle);
    return TextureLoader::create_fallback_texture((__bridge void*)device, handle);
  }

  const auto width = static_cast<std::uint32_t>(rawWidth);
  const auto height = static_cast<std::uint32_t>(rawHeight);

  std::vector<std::uint8_t> rgbaPixels(
    static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4U, 0U);

  CGColorSpaceRef colorSpace = options.srgb
    ? CGColorSpaceCreateWithName(kCGColorSpaceSRGB)
    : CGColorSpaceCreateDeviceRGB();
  if (colorSpace == nullptr) {
    colorSpace = CGColorSpaceCreateDeviceRGB();
  }

  const CGBitmapInfo bitmapInfo =
    static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedLast) |
    static_cast<CGBitmapInfo>(kCGBitmapByteOrder32Big);

  CGContextRef context = CGBitmapContextCreate(
    rgbaPixels.data(),
    width,
    height,
    8U,
    static_cast<std::size_t>(width) * 4U,
    colorSpace,
    bitmapInfo);
  CGColorSpaceRelease(colorSpace);

  if (context == nullptr) {
    KV_LOG_ERROR("TextureLoader failed to create CGBitmapContext for handle {}.", handle);
    return TextureLoader::create_fallback_texture((__bridge void*)device, handle);
  }

  CGContextSetBlendMode(context, kCGBlendModeCopy);
  CGContextDrawImage(context, CGRectMake(0.0, 0.0, width, height), cgImage);
  CGContextRelease(context);

  const std::uint32_t maxDim = std::max(width, height);
  const std::uint32_t mipLevels =
    (options.generateMipmaps && maxDim > 1U && queue != nil)
      ? static_cast<std::uint32_t>(std::bit_width(maxDim))
      : 1U;

  MTLTextureDescriptor* desc = [MTLTextureDescriptor
    texture2DDescriptorWithPixelFormat:(options.srgb ? MTLPixelFormatRGBA8Unorm_sRGB
                                                     : MTLPixelFormatRGBA8Unorm)
                                 width:width
                                height:height
                             mipmapped:(mipLevels > 1U)];
  desc.mipmapLevelCount = mipLevels;
  desc.usage = MTLTextureUsageShaderRead;
  desc.storageMode = MTLStorageModeShared;

  id<MTLTexture> texture = [device newTextureWithDescriptor:desc];
  if (texture == nil) {
    KV_LOG_ERROR("TextureLoader failed to allocate MTLTexture for handle {}.", handle);
    return TextureLoader::create_fallback_texture((__bridge void*)device, handle);
  }

  [texture replaceRegion:MTLRegionMake2D(0, 0, width, height)
             mipmapLevel:0
               withBytes:rgbaPixels.data()
             bytesPerRow:static_cast<NSUInteger>(width) * 4U];

  if (mipLevels > 1U && queue != nil) {
    id<MTLCommandBuffer> cmdBuffer = [queue commandBuffer];
    id<MTLBlitCommandEncoder> blit = [cmdBuffer blitCommandEncoder];
    if (blit != nil) {
      [blit generateMipmapsForTexture:texture];
      [blit endEncoding];
      [cmdBuffer commit];
      [cmdBuffer waitUntilCompleted];
    }
  }

  TextureLoadResult result{};
  result.handle = handle;
  result.width = width;
  result.height = height;
  result.mipLevels = mipLevels;
  result.byteSize = compute_mip_chain_bytes(width, height, mipLevels);
  result.nativeTexture = (__bridge_retained void*)texture;
  result.usedFallback = false;
  return result;
}

} // namespace

TextureLoadResult TextureLoader::load_from_file(
  void* mtlDevice,
  void* mtlCommandQueue,
  AssetHandle handle,
  const std::filesystem::path& filePath,
  const TextureLoadOptions& options) {
  @autoreleasepool {
    if (mtlDevice == nullptr) {
      KV_LOG_ERROR("TextureLoader::load_from_file received null MTLDevice.");
      return TextureLoadResult{handle, 0U, 0U, 1U, 0ULL, nullptr, true};
    }

    id<MTLDevice> device = (__bridge id<MTLDevice>)mtlDevice;
    id<MTLCommandQueue> queue =
      (mtlCommandQueue != nullptr) ? (__bridge id<MTLCommandQueue>)mtlCommandQueue : nil;

    std::error_code ec;
    if (filePath.empty() || !std::filesystem::exists(filePath, ec)) {
      KV_LOG_WARN("TextureLoader file not found '{}'; returning 1x1 fallback.",
                  filePath.string());
      return create_fallback_texture(mtlDevice, handle);
    }

    NSString* nsPath = [NSString stringWithUTF8String:filePath.c_str()];
    NSURL* url = (nsPath != nil) ? [NSURL fileURLWithPath:nsPath] : nil;
    if (url == nil) {
      return create_fallback_texture(mtlDevice, handle);
    }

    CGImageSourceRef source = CGImageSourceCreateWithURL((__bridge CFURLRef)url, nullptr);
    if (source == nullptr) {
      KV_LOG_ERROR("TextureLoader failed to open image source '{}'.", filePath.string());
      return create_fallback_texture(mtlDevice, handle);
    }

    CGImageRef cgImage = CGImageSourceCreateImageAtIndex(source, 0, nullptr);
    CFRelease(source);

    if (cgImage == nullptr) {
      KV_LOG_ERROR("TextureLoader failed to decode image '{}'.", filePath.string());
      return create_fallback_texture(mtlDevice, handle);
    }

    TextureLoadResult result = upload_cg_image(device, queue, handle, cgImage, options);
    CGImageRelease(cgImage);
    return result;
  }
}

TextureLoadResult TextureLoader::load_from_memory(
  void* mtlDevice,
  void* mtlCommandQueue,
  AssetHandle handle,
  std::span<const std::byte> encodedBytes,
  const TextureLoadOptions& options) {
  @autoreleasepool {
    if (mtlDevice == nullptr) {
      KV_LOG_ERROR("TextureLoader::load_from_memory received null MTLDevice.");
      return TextureLoadResult{handle, 0U, 0U, 1U, 0ULL, nullptr, true};
    }

    id<MTLDevice> device = (__bridge id<MTLDevice>)mtlDevice;
    id<MTLCommandQueue> queue =
      (mtlCommandQueue != nullptr) ? (__bridge id<MTLCommandQueue>)mtlCommandQueue : nil;

    if (encodedBytes.empty()) {
      return create_fallback_texture(mtlDevice, handle);
    }

    CFDataRef cfData = CFDataCreate(
      kCFAllocatorDefault,
      reinterpret_cast<const UInt8*>(encodedBytes.data()),
      static_cast<CFIndex>(encodedBytes.size()));
    if (cfData == nullptr) {
      return create_fallback_texture(mtlDevice, handle);
    }

    CGImageSourceRef source = CGImageSourceCreateWithData(cfData, nullptr);
    CFRelease(cfData);
    if (source == nullptr) {
      return create_fallback_texture(mtlDevice, handle);
    }

    CGImageRef cgImage = CGImageSourceCreateImageAtIndex(source, 0, nullptr);
    CFRelease(source);

    if (cgImage == nullptr) {
      return create_fallback_texture(mtlDevice, handle);
    }

    TextureLoadResult result = upload_cg_image(device, queue, handle, cgImage, options);
    CGImageRelease(cgImage);
    return result;
  }
}

TextureLoadResult TextureLoader::create_fallback_texture(
  void* mtlDevice,
  AssetHandle handle) {
  @autoreleasepool {
    if (mtlDevice == nullptr) {
      return TextureLoadResult{handle, 0U, 0U, 1U, 0ULL, nullptr, true};
    }

    id<MTLDevice> device = (__bridge id<MTLDevice>)mtlDevice;
    MTLTextureDescriptor* desc = [MTLTextureDescriptor
      texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                   width:1
                                  height:1
                               mipmapped:NO];
    desc.usage = MTLTextureUsageShaderRead;
    desc.storageMode = MTLStorageModeShared;

    id<MTLTexture> texture = [device newTextureWithDescriptor:desc];
    if (texture == nil) {
      return TextureLoadResult{handle, 0U, 0U, 1U, 0ULL, nullptr, true};
    }

    const std::uint8_t magentaPixel[4]{255U, 0U, 255U, 255U};
    [texture replaceRegion:MTLRegionMake2D(0, 0, 1, 1)
               mipmapLevel:0
                 withBytes:magentaPixel
               bytesPerRow:4U];

    return TextureLoadResult{
      handle,
      1U,
      1U,
      1U,
      4ULL,
      (__bridge_retained void*)texture,
      true
    };
  }
}

void TextureLoader::release_texture(void* nativeTexture) noexcept {
  if (nativeTexture == nullptr) {
    return;
  }
  @autoreleasepool {
    id<MTLTexture> texture = (__bridge_transfer id<MTLTexture>)nativeTexture;
    (void)texture;
  }
}

} // namespace KanVerse::Asset
