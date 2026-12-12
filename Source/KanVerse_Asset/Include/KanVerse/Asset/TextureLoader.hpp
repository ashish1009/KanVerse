/**
 * @file TextureLoader.hpp
 * @brief C++23-compatible Apple Metal texture loader and mipmap generator.
 *
 * Exposes TextureLoader with opaque Metal texture handles (`void*`) so pure
 * `.cpp` translation units can include this header without Objective-C++.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Asset/AssetTypes.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>

namespace KanVerse::Asset {

/**
 * @struct TextureLoadOptions
 * @brief Configuration flags controlling Metal texture upload and mipmapping.
 */
struct TextureLoadOptions {
  /// Generate full mipmap chain via MTLBlitCommandEncoder when dimensions > 1.
  bool generateMipmaps{true};

  /// Use sRGB pixel format (`MTLPixelFormatRGBA8Unorm_sRGB`) when true.
  bool srgb{true};
};

/**
 * @struct TextureLoadResult
 * @brief GPU upload metadata and retained opaque Metal texture handle.
 */
struct TextureLoadResult {
  /// AssetHandle associated with this texture.
  AssetHandle handle{kInvalidAssetHandle};

  /// Texture width in pixels.
  std::uint32_t width{0U};

  /// Texture height in pixels.
  std::uint32_t height{0U};

  /// Total mipmap levels allocated on GPU.
  std::uint32_t mipLevels{1U};

  /// Estimated GPU byte footprint across all mip levels.
  std::uint64_t byteSize{0ULL};

  /// Retained opaque `id<MTLTexture>` handle; release via release_texture().
  void* nativeTexture{nullptr};

  /// True if decoding failed and a 1x1 fallback texture was returned instead.
  bool usedFallback{false};
};

/**
 * @class TextureLoader
 * @brief Objective-C++ backed Metal texture decoder, uploader, and fallback provider.
 */
class TextureLoader final {
public:
  /**
   * @brief Decodes an image file from disk and uploads it to an MTLTexture.
   *
   * On unreadable files or decode errors, returns a valid 1x1 magenta/white
   * fallback texture with `usedFallback == true` (when `mtlDevice` is valid).
   *
   * @param mtlDevice Opaque `id<MTLDevice>` pointer.
   * @param mtlCommandQueue Optional opaque `id<MTLCommandQueue>` for mipmap generation.
   * @param handle AssetHandle for diagnostic tracking.
   * @param filePath Source image file path on disk.
   * @param options Mipmap and sRGB configuration.
   * @return TextureLoadResult containing retained `nativeTexture` or fallback.
   */
  [[nodiscard]] static TextureLoadResult load_from_file(
    void* mtlDevice,
    void* mtlCommandQueue,
    AssetHandle handle,
    const std::filesystem::path& filePath,
    const TextureLoadOptions& options = {});

  /**
   * @brief Decodes encoded image bytes in memory and uploads to an MTLTexture.
   *
   * @param mtlDevice Opaque `id<MTLDevice>` pointer.
   * @param mtlCommandQueue Optional opaque `id<MTLCommandQueue>` for mipmap generation.
   * @param handle AssetHandle for diagnostic tracking.
   * @param encodedBytes Encoded PNG/JPEG/etc. byte span.
   * @param options Mipmap and sRGB configuration.
   * @return TextureLoadResult containing retained `nativeTexture` or fallback.
   */
  [[nodiscard]] static TextureLoadResult load_from_memory(
    void* mtlDevice,
    void* mtlCommandQueue,
    AssetHandle handle,
    std::span<const std::byte> encodedBytes,
    const TextureLoadOptions& options = {});

  /**
   * @brief Creates a valid 1x1 RGBA8 magenta fallback texture on `mtlDevice`.
   *
   * @param mtlDevice Opaque `id<MTLDevice>` pointer.
   * @param handle AssetHandle for diagnostic tracking.
   * @return TextureLoadResult with `usedFallback == true`.
   */
  [[nodiscard]] static TextureLoadResult create_fallback_texture(
    void* mtlDevice,
    AssetHandle handle = kInvalidAssetHandle);

  /**
   * @brief Releases a retained opaque `id<MTLTexture>` handle safely under ARC.
   *
   * @param nativeTexture Opaque handle previously returned by TextureLoader.
   */
  static void release_texture(void* nativeTexture) noexcept;
};

} // namespace KanVerse::Asset
