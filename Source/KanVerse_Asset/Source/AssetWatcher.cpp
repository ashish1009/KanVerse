/**
 * @file AssetWatcher.cpp
 * @brief Implementation of KanVerse::Asset::AssetWatcher.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Asset/AssetWatcher.hpp>
#include <KanVerse/Serialization/SerializationCommon.hpp>

#include <algorithm>
#include <cctype>
#include <string_view>

namespace KanVerse::Asset {

namespace {

[[nodiscard]] std::string to_lower_ext(const std::filesystem::path& path) {
  std::string ext = path.extension().string();
  std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });
  return ext;
}

} // namespace

bool AssetWatcher::is_ignored_file(const std::filesystem::path& path) {
  const std::string filename = path.filename().string();
  if (filename.empty() || filename[0] == '.') {
    return true;
  }
  if (filename == "assets.kanmeta" || filename == "index.kancache") {
    return true;
  }
  const std::string ext = to_lower_ext(path);
  return ext == ".kanmeta" || ext == ".kancache" || ext == ".tmp" || ext == ".part";
}

std::string AssetWatcher::make_virtual_path(const std::filesystem::path& path) const {
  const std::filesystem::path root =
    m_project_root.empty() ? m_assets_root.parent_path() : m_project_root;
  return Serialization::to_virtual_path(path, root);
}

void AssetWatcher::WatchDirectory(const std::filesystem::path& assetsRoot,
                                  const std::filesystem::path& projectRoot) {
  m_assets_root = assetsRoot;
  m_project_root = projectRoot;
  m_poll_accumulator = 0.0;
  m_tracked_files.clear();

  std::error_code ec;
  if (m_assets_root.empty() || !std::filesystem::exists(m_assets_root, ec)) {
    return;
  }

  for (const auto& entry : std::filesystem::recursive_directory_iterator(m_assets_root, ec)) {
    if (!entry.is_regular_file(ec) || is_ignored_file(entry.path())) {
      continue;
    }

    const std::uint64_t size = std::filesystem::file_size(entry.path(), ec);
    const auto mtime = std::filesystem::last_write_time(entry.path(), ec);
    if (ec) {
      ec.clear();
      continue;
    }

    TrackedFile tracked{};
    tracked.fileSize = size;
    tracked.mtimeTicks = static_cast<std::int64_t>(mtime.time_since_epoch().count());
    tracked.sourceHash = compute_file_fingerprint(entry.path());
    tracked.virtualPath = make_virtual_path(entry.path());
    m_tracked_files.emplace(entry.path().generic_string(), std::move(tracked));
  }
}

void AssetWatcher::SetPollIntervalSeconds(double seconds) noexcept {
  m_poll_interval_seconds = std::max(0.05, seconds);
}

void AssetWatcher::SetDebounceSeconds(double seconds) noexcept {
  m_debounce_seconds = std::max(0.0, seconds);
}

std::vector<AssetChangeEvent> AssetWatcher::Poll(double deltaSeconds,
                                                 const AssetRegistry* registry) {
  std::vector<AssetChangeEvent> events;
  std::error_code ec;
  if (m_assets_root.empty() || !std::filesystem::exists(m_assets_root, ec)) {
    return events;
  }

  for (auto& [key, tracked] : m_tracked_files) {
    if (tracked.pendingModification) {
      tracked.pendingModifyTimer += deltaSeconds;
      if (tracked.pendingModifyTimer >= m_debounce_seconds) {
        tracked.pendingModification = false;
        tracked.pendingModifyTimer = 0.0;

        const std::filesystem::path diskPath{key};
        const std::string newHash = compute_file_fingerprint(diskPath);
        if (!newHash.empty()) {
          bool hashChanged = (newHash != tracked.sourceHash);
          if (registry != nullptr) {
            const AssetHandle handle = registry->ResolveHandle(tracked.virtualPath);
            if (handle != kInvalidAssetHandle) {
              if (const auto metaOpt = registry->GetMetadata(handle)) {
                hashChanged = (newHash != metaOpt->sourceHash);
              }
            }
          }
          tracked.sourceHash = newHash;
          if (hashChanged) {
            events.push_back(AssetChangeEvent{
              AssetChangeType::Modified,
              tracked.virtualPath,
              diskPath,
              newHash
            });
          }
        }
      }
    }
  }

  m_poll_accumulator += deltaSeconds;
  if (m_poll_accumulator < m_poll_interval_seconds) {
    return events;
  }
  m_poll_accumulator = 0.0;

  for (auto& [key, tracked] : m_tracked_files) {
    tracked.seenInScan = false;
  }

  for (const auto& entry : std::filesystem::recursive_directory_iterator(m_assets_root, ec)) {
    if (!entry.is_regular_file(ec) || is_ignored_file(entry.path())) {
      continue;
    }

    const std::string key = entry.path().generic_string();
    const std::uint64_t size = std::filesystem::file_size(entry.path(), ec);
    const auto mtime = std::filesystem::last_write_time(entry.path(), ec);
    if (ec) {
      ec.clear();
      continue;
    }
    const auto mtimeTicks = static_cast<std::int64_t>(mtime.time_since_epoch().count());

    auto it = m_tracked_files.find(key);
    if (it == m_tracked_files.end()) {
      TrackedFile tracked{};
      tracked.fileSize = size;
      tracked.mtimeTicks = mtimeTicks;
      tracked.sourceHash = compute_file_fingerprint(entry.path());
      tracked.virtualPath = make_virtual_path(entry.path());
      tracked.seenInScan = true;

      events.push_back(AssetChangeEvent{
        AssetChangeType::Added,
        tracked.virtualPath,
        entry.path(),
        tracked.sourceHash
      });
      m_tracked_files.emplace(key, std::move(tracked));
    } else {
      it->second.seenInScan = true;
      if (it->second.fileSize != size || it->second.mtimeTicks != mtimeTicks) {
        it->second.fileSize = size;
        it->second.mtimeTicks = mtimeTicks;
        it->second.pendingModification = true;
        it->second.pendingModifyTimer = 0.0;
      }
    }
  }

  for (auto it = m_tracked_files.begin(); it != m_tracked_files.end();) {
    if (!it->second.seenInScan) {
      events.push_back(AssetChangeEvent{
        AssetChangeType::Removed,
        it->second.virtualPath,
        std::filesystem::path{it->first},
        {}
      });
      it = m_tracked_files.erase(it);
    } else {
      ++it;
    }
  }

  return events;
}

void AssetWatcher::Reset() {
  m_tracked_files.clear();
  m_poll_accumulator = 0.0;
}

} // namespace KanVerse::Asset
