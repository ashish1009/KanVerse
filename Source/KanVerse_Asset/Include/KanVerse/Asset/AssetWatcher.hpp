/**
 * @file AssetWatcher.hpp
 * @brief Polling filesystem watcher with debounce and sourceHash verification.
 *
 * Detects Added, Modified, and Removed asset files under a project's `Assets/`
 * directory using standard C++23 `std::filesystem`, debouncing partial writes
 * and filtering hidden/system/metadata files.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Asset/AssetRegistry.hpp>

#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace KanVerse::Asset {

/**
 * @enum AssetChangeType
 * @brief Classification of filesystem change detected by AssetWatcher.
 */
enum class AssetChangeType : std::uint8_t {
  /// New asset file appeared under the watched directory.
  Added = 0,
  /// Existing asset file changed on disk and passed debounce + hash check.
  Modified,
  /// Previously tracked asset file was deleted from disk.
  Removed
};

/**
 * @struct AssetChangeEvent
 * @brief Single debounced asset change notification emitted by AssetWatcher::Poll().
 */
struct AssetChangeEvent {
  /// Type of filesystem change.
  AssetChangeType eventType{AssetChangeType::Modified};

  /// Portable `assets://` virtual URI (or generic path if outside `Assets/`).
  std::string virtualPath{};

  /// Full disk path to the affected file.
  std::filesystem::path fullPath{};

  /// Newly computed FNV-1a source hash (empty for Removed).
  std::string sourceHash{};
};

/**
 * @class AssetWatcher
 * @brief Lightweight polling directory watcher with debounce and content-hash filtering.
 */
class AssetWatcher final {
public:
  AssetWatcher() = default;

  /**
   * @brief Configures the directory to watch and seeds the initial file snapshot.
   *
   * @param assetsRoot Directory to scan recursively (typically `<project>/Assets`).
   * @param projectRoot Project root used to compute `assets://` virtual paths.
   */
  void WatchDirectory(const std::filesystem::path& assetsRoot,
                      const std::filesystem::path& projectRoot = {});

  /**
   * @brief Configures how frequently the filesystem is scanned.
   *
   * @param seconds Interval in seconds between directory scans (default 0.75s).
   */
  void SetPollIntervalSeconds(double seconds = 0.75) noexcept;

  /**
   * @brief Configures the debounce settle window before emitting Modified events.
   *
   * @param seconds Minimum quiet time after last mtime/size change (default 0.25s).
   */
  void SetDebounceSeconds(double seconds = 0.25) noexcept;

  /**
   * @brief Advances poll/debounce timers and returns any settled AssetChangeEvents.
   *
   * @param deltaSeconds Frame delta time in seconds.
   * @param registry Optional AssetRegistry used to verify `sourceHash` changes.
   * @return Vector of debounced AssetChangeEvent records.
   */
  [[nodiscard]] std::vector<AssetChangeEvent> Poll(
    double deltaSeconds,
    const AssetRegistry* registry = nullptr);

  /**
   * @brief Clears all tracked file state and stops watching.
   */
  void Reset();

private:
  struct TrackedFile {
    std::uint64_t fileSize{0ULL};
    std::int64_t mtimeTicks{0};
    std::string sourceHash{};
    std::string virtualPath{};
    double pendingModifyTimer{0.0};
    bool pendingModification{false};
    bool seenInScan{false};
  };

  [[nodiscard]] static bool is_ignored_file(const std::filesystem::path& path);
  [[nodiscard]] std::string make_virtual_path(const std::filesystem::path& path) const;

  /// Watched `Assets/` directory.
  std::filesystem::path m_assets_root{};

  /// Project root used for `assets://` relativization.
  std::filesystem::path m_project_root{};

  /// Scan interval in seconds.
  double m_poll_interval_seconds{0.75};

  /// Accumulated time since last directory scan.
  double m_poll_accumulator{0.0};

  /// Debounce quiet window before emitting `Modified`.
  double m_debounce_seconds{0.25};

  /// Tracked files keyed by generic normalized path string.
  std::unordered_map<std::string, TrackedFile> m_tracked_files{};
};

} // namespace KanVerse::Asset
