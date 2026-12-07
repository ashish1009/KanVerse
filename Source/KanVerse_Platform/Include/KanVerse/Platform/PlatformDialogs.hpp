/**
 * @file PlatformDialogs.hpp
 * @brief Native OS open/save file dialog utilities.
 *
 * Declares KanVerse::Platform::PlatformDialogs for invoking native modal
 * open and save file panels without leaking Objective-C types.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <string>
#include <string_view>

namespace KanVerse::Platform {

/**
 * @class PlatformDialogs
 * @brief Static wrapper around native OS file selection dialogs.
 */
class PlatformDialogs final {
public:
  PlatformDialogs() = delete;

  /**
   * @brief Opens a native modal file picker dialog.
   *
   * @param filter Optional file extension filter (e.g., "kan", "png", or empty for all).
   * @return Selected absolute file path, or empty string if cancelled.
   */
  [[nodiscard]] static std::string open_file_dialog(std::string_view filter = "");

  /**
   * @brief Opens a native modal file save dialog.
   *
   * @param filter Optional default file extension (e.g., "kan", or empty).
   * @return Chosen absolute file path, or empty string if cancelled.
   */
  [[nodiscard]] static std::string save_file_dialog(std::string_view filter = "");
};

} // namespace KanVerse::Platform
