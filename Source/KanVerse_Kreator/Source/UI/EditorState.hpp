/**
 * @file EditorState.hpp
 * @brief Serialization of desktop window geometry and layout preferences.
 *
 * Defines KanVerse::Kreator::EditorWindowState and EditorState for loading and
 * saving `editor_state.ini` across application launches.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <cstdint>
#include <filesystem>

namespace KanVerse::Kreator {

/**
 * @struct EditorWindowState
 * @brief Persisted desktop window coordinates, dimensions, and zoom state.
 */
struct EditorWindowState {
  /// Screen X origin in points.
  int window_x{140};

  /// Screen Y origin in points.
  int window_y{95};

  /// Logical content width in points.
  std::uint32_t window_width{1280};

  /// Logical content height in points.
  std::uint32_t window_height{720};

  /// Whether the window was maximized/zoomed.
  bool maximized{false};
};

/**
 * @class EditorState
 * @brief Static INI serializer for persisting EditorWindowState to `editor_state.ini`.
 */
class EditorState final {
public:
  EditorState() = delete;

  /**
   * @brief Loads window state from disk if present.
   *
   * @param out_state Receives parsed window geometry on success.
   * @param file_path Path to the INI file (defaults to "editor_state.ini").
   * @return true if the file existed and was parsed, false otherwise.
   */
  [[nodiscard]] static bool load(
    EditorWindowState& out_state,
    const std::filesystem::path& file_path = "editor_state.ini");

  /**
   * @brief Writes current window state to disk.
   *
   * @param state Window geometry state to serialize.
   * @param file_path Destination INI file path (defaults to "editor_state.ini").
   */
  static void save(
    const EditorWindowState& state,
    const std::filesystem::path& file_path = "editor_state.ini");
};

} // namespace KanVerse::Kreator
