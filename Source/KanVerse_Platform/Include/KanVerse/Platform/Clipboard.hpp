/**
 * @file Clipboard.hpp
 * @brief Native OS clipboard text read/write interface.
 *
 * Declares KanVerse::Platform::Clipboard for reading and writing UTF-8 text
 * on the system pasteboard.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <string>
#include <string_view>

namespace KanVerse::Platform {

/**
 * @class Clipboard
 * @brief Static wrapper for OS system clipboard text operations.
 */
class Clipboard final {
public:
  Clipboard() = delete;

  /**
   * @brief Copies a UTF-8 string to the system clipboard.
   *
   * @param text UTF-8 text to place on the clipboard.
   */
  static void set_text(std::string_view text);

  /**
   * @brief Retrieves the current UTF-8 text from the system clipboard.
   *
   * @return Clipboard text string, or empty string if unavailable.
   */
  [[nodiscard]] static std::string get_text();
};

} // namespace KanVerse::Platform
