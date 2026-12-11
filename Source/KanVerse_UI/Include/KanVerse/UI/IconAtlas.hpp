/**
 * @file IconAtlas.hpp
 * @brief Brand logo texture and crisp vector action icons for KanVerse_UI.
 *
 * Defines KanVerse::UI::IconType and IconAtlas for loading `IKan.png` into a
 * Metal Texture2D and rendering DCC toolbar action glyphs (Play, Pause, Step,
 * Stop, Folder, File, Settings, Search, Layout).
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Renderer/Metal/MetalDevice.hpp>

#include <cstdint>

namespace KanVerse::UI {

/**
 * @enum IconType
 * @brief Supported studio toolbar and panel action icons.
 */
enum class IconType : std::uint8_t {
  Play = 0,
  Pause,
  Step,
  Stop,
  Folder,
  File,
  Settings,
  Search,
  Layout
};

/**
 * @class IconAtlas
 * @brief Manages brand logo Texture2D and vector icon buttons for Dear ImGui.
 */
class IconAtlas final {
public:
  IconAtlas() = delete;

  /**
   * @brief Loads `Assets/Logo/IKan.png` into a Metal Texture2D.
   *
   * @param device Initialized MetalDevice.
   */
  static void init(Renderer::Metal::MetalDevice& device);

  /**
   * @brief Releases the loaded brand logo texture.
   */
  static void shutdown() noexcept;

  /**
   * @brief Returns the opaque ImTextureID pointer for `IKan.png`.
   *
   * @return Opaque id<MTLTexture> pointer, or nullptr if unavailable.
   */
  [[nodiscard]] static void* get_logo_texture_id() noexcept;

  /**
   * @brief Renders a clickable icon button with crisp vector geometry.
   *
   * @param id Unique ImGui widget identifier.
   * @param type IconType glyph to draw.
   * @param size Icon bounding size in logical points.
   * @param tint_abgr Optional ABGR color (defaults to #E5E5E5).
   * @param tooltip Optional hover tooltip text.
   * @return true if clicked on this frame.
   */
  static bool icon_button(const char* id,
                          IconType type,
                          float size = 14.0f,
                          std::uint32_t tint_abgr = 0xFFE5'E5E5U,
                          const char* tooltip = nullptr);
};

} // namespace KanVerse::UI
