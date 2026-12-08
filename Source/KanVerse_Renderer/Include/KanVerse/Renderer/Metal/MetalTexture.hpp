/**
 * @file MetalTexture.hpp
 * @brief Pure C++23 Metal Texture2D interface for 2D GPU image sampling.
 *
 * Defines KanVerse::Renderer::Texture2D wrapping id<MTLTexture> and
 * id<MTLSamplerState> behind a PIMPL boundary, with factories for solid white
 * and procedural checkerboard textures.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Renderer/Metal/MetalDevice.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace KanVerse::Renderer {

/**
 * @class Texture2D
 * @brief RAII 2D GPU texture and anisotropic sampler wrapper.
 */
class Texture2D final {
public:
  /**
   * @brief Constructs a 2D RGBA8Unorm Metal texture and sampler state.
   *
   * @param device Initialized MetalDevice.
   * @param width Texture width in texels (> 0).
   * @param height Texture height in texels (> 0).
   * @param data Optional initial RGBA8 pixel buffer (width * height * 4 bytes).
   */
  Texture2D(Metal::MetalDevice& device,
            std::uint32_t width,
            std::uint32_t height,
            const void* data = nullptr) noexcept;

  /**
   * @brief Releases the owned MTLTexture and MTLSamplerState via RAII.
   */
  ~Texture2D() noexcept;

  Texture2D(const Texture2D&) = delete;
  Texture2D& operator=(const Texture2D&) = delete;
  Texture2D(Texture2D&&) noexcept;
  Texture2D& operator=(Texture2D&&) noexcept;

  /**
   * @brief Creates a shared 2D RGBA8Unorm texture with optional initial pixel data.
   *
   * @param device Initialized MetalDevice.
   * @param width Texture width in texels.
   * @param height Texture height in texels.
   * @param data Optional RGBA8 pixel data.
   * @return Shared pointer to the created Texture2D.
   */
  [[nodiscard]] static std::shared_ptr<Texture2D> create(
    Metal::MetalDevice& device,
    std::uint32_t width,
    std::uint32_t height,
    const void* data = nullptr);

  /**
   * @brief Creates a 1x1 opaque white (255, 255, 255, 255) fallback texture.
   *
   * @param device Initialized MetalDevice.
   * @return Shared pointer to the 1x1 white Texture2D.
   */
  [[nodiscard]] static std::shared_ptr<Texture2D> create_white_texture(
    Metal::MetalDevice& device);

  /**
   * @brief Creates a procedural RGBA8 checkerboard texture.
   *
   * @param device Initialized MetalDevice.
   * @param width Texture width in texels (default 256).
   * @param height Texture height in texels (default 256).
   * @param check_size Tile size in texels (default 32).
   * @return Shared pointer to the procedural checkerboard Texture2D.
   */
  [[nodiscard]] static std::shared_ptr<Texture2D> create_checkerboard(
    Metal::MetalDevice& device,
    std::uint32_t width = 256,
    std::uint32_t height = 256,
    std::uint32_t check_size = 32);

  /**
   * @brief Loads an image file (PNG/JPEG) from disk into an RGBA8Unorm Texture2D.
   *
   * @param device Initialized MetalDevice.
   * @param file_path Path to the image file on disk.
   * @return Shared pointer to the loaded Texture2D, or nullptr on failure.
   */
  [[nodiscard]] static std::shared_ptr<Texture2D> load_from_file(
    Metal::MetalDevice& device,
    const std::string& file_path);

  /**
   * @brief Uploads RGBA8 pixel data into the texture's mip 0 region.
   *
   * @param data Pointer to RGBA8 pixel buffer.
   * @param size Byte size of `data` (must be >= width * height * 4).
   */
  void set_data(const void* data, std::size_t size) noexcept;

  /**
   * @brief Binds this texture and its sampler to a native MTLRenderCommandEncoder.
   *
   * @param native_encoder Opaque pointer bridged from id<MTLRenderCommandEncoder>.
   * @param slot Fragment texture/sampler binding slot (defaults to 0).
   */
  void bind(void* native_encoder, std::uint32_t slot = 0) const noexcept;

  /**
   * @brief Returns the texture width in texels.
   *
   * @return Width in texels.
   */
  [[nodiscard]] std::uint32_t get_width() const noexcept;

  /**
   * @brief Returns the texture height in texels.
   *
   * @return Height in texels.
   */
  [[nodiscard]] std::uint32_t get_height() const noexcept;

  /**
   * @brief Returns the opaque native id<MTLTexture> handle.
   *
   * @return Bridged void* pointer to id<MTLTexture>, or nullptr if invalid.
   */
  [[nodiscard]] void* get_native_texture() const noexcept;

  /**
   * @brief Returns the opaque native id<MTLSamplerState> handle.
   *
   * @return Bridged void* pointer to id<MTLSamplerState>, or nullptr if invalid.
   */
  [[nodiscard]] void* get_native_sampler() const noexcept;

private:
  struct Impl;
  std::unique_ptr<Impl> m_impl;
};

} // namespace KanVerse::Renderer
