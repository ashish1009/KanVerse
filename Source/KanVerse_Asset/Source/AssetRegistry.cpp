/**
 * @file AssetRegistry.cpp
 * @brief Implementation of KanVerse::Asset::AssetRegistry.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Asset/AssetRegistry.hpp>

#include <KanVerse/Core/Concurrency/TaskScheduler.hpp>
#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Serialization/SerializationCommon.hpp>

#include <algorithm>
#include <charconv>
#include <fstream>
#include <sstream>
#include <utility>

namespace KanVerse::Asset {

namespace {

[[nodiscard]] bool read_text_file(const std::filesystem::path& path, std::string& outText) {
  std::ifstream ifs(path, std::ios::in | std::ios::binary);
  if (!ifs.is_open()) {
    return false;
  }
  std::ostringstream oss;
  oss << ifs.rdbuf();
  outText = oss.str();
  return true;
}

[[nodiscard]] bool write_text_file(const std::filesystem::path& path, std::string_view text) {
  std::error_code ec;
  if (path.has_parent_path()) {
    std::filesystem::create_directories(path.parent_path(), ec);
  }
  std::ofstream ofs(path, std::ios::out | std::ios::binary | std::ios::trunc);
  if (!ofs.is_open()) {
    return false;
  }
  ofs.write(text.data(), static_cast<std::streamsize>(text.size()));
  return ofs.good();
}

[[nodiscard]] AssetHandle parse_handle_key(std::string_view key) noexcept {
  if (key.empty()) {
    return kInvalidAssetHandle;
  }
  AssetHandle parsed{kInvalidAssetHandle};
  const auto [ptr, ec] = std::from_chars(key.data(), key.data() + key.size(), parsed, 10);
  if (ec == std::errc{} && ptr == key.data() + key.size()) {
    return parsed;
  }
  return kInvalidAssetHandle;
}

} // namespace

void AssetRegistry::SetProjectRoot(const std::filesystem::path& projectRoot) {
  std::unique_lock lock{m_mutex};
  m_project_root = projectRoot;
}

std::filesystem::path AssetRegistry::GetProjectRoot() const {
  std::shared_lock lock{m_mutex};
  return m_project_root;
}

std::filesystem::path AssetRegistry::ResolveDiskPath(const std::string& virtualPath) const {
  std::filesystem::path root;
  {
    std::shared_lock lock{m_mutex};
    root = m_project_root;
  }
  return Serialization::resolve_virtual_path(virtualPath, root);
}

std::string AssetRegistry::normalize_virtual_path(const std::string& inputPath) const {
  if (inputPath.starts_with("assets://")) {
    return inputPath;
  }
  return Serialization::to_virtual_path(std::filesystem::path{inputPath}, m_project_root);
}

void AssetRegistry::set_state_locked(AssetHandle handle, AssetState state) {
  auto it = m_states.find(handle);
  if (it == m_states.end()) {
    m_states.emplace(handle, std::make_unique<std::atomic<AssetState>>(state));
  } else {
    it->second->store(state, std::memory_order_release);
  }
}

void AssetRegistry::set_state(AssetHandle handle, AssetState state) {
  std::shared_lock lock{m_mutex};
  const auto it = m_states.find(handle);
  if (it != m_states.end()) {
    it->second->store(state, std::memory_order_release);
  }
}

bool AssetRegistry::LoadManifest(const std::filesystem::path& metaPath) {
  std::string jsonText;
  if (!read_text_file(metaPath, jsonText)) {
    KV_LOG_WARN("AssetRegistry::LoadManifest failed to open '{}'.", metaPath.string());
    return false;
  }

  Serialization::JsonValue rootVal;
  std::string parseError;
  if (!Serialization::parse_json(jsonText, rootVal, parseError)) {
    KV_LOG_ERROR("AssetRegistry::LoadManifest JSON error in '{}': {}",
                 metaPath.string(),
                 parseError);
    return false;
  }

  const auto* rootObj = rootVal.as_object();
  if (rootObj == nullptr) {
    return false;
  }

  const auto* assetsVal = rootVal.find("assets");
  if (assetsVal == nullptr || !assetsVal->is_object()) {
    return false;
  }

  std::unique_lock lock{m_mutex};
  m_metadata.clear();
  m_path_to_handle.clear();
  m_states.clear();
  m_current_bytes.store(0ULL, std::memory_order_release);

  for (const auto& [keyStr, entryVal] : *assetsVal->as_object()) {
    const AssetHandle handle = parse_handle_key(keyStr);
    if (handle == kInvalidAssetHandle || !entryVal.is_object()) {
      continue;
    }

    AssetMetadata meta{};
    meta.handle = handle;
    if (const auto* typeVal = entryVal.find("type")) {
      meta.type = asset_type_from_string(typeVal->as_string("Texture2D"));
    }
    if (const auto* pathVal = entryVal.find("virtualPath")) {
      meta.virtualPath = pathVal->as_string();
    }
    if (const auto* hashVal = entryVal.find("sourceHash")) {
      meta.sourceHash = hashVal->as_string();
    }
    if (const auto* resVal = entryVal.find("keepResident")) {
      meta.keepResident = resVal->as_bool(false);
    }

    if (!meta.virtualPath.empty()) {
      m_path_to_handle[meta.virtualPath] = handle;
    }
    m_metadata.emplace(handle, std::move(meta));
    set_state_locked(handle, AssetState::Unloaded);
  }

  KV_LOG_INFO("AssetRegistry loaded {} entries from '{}'.",
              m_metadata.size(),
              metaPath.string());
  return true;
}

bool AssetRegistry::SaveManifest(const std::filesystem::path& metaPath) const {
  Serialization::JsonValue root = Serialization::JsonValue::make_object();
  Serialization::JsonValue assetsObj = Serialization::JsonValue::make_object();

  {
    std::shared_lock lock{m_mutex};
    auto* assetsMap = assetsObj.as_object();
    for (const auto& [handle, meta] : m_metadata) {
      Serialization::JsonValue entry = Serialization::JsonValue::make_object();
      auto* entryMap = entry.as_object();
      entryMap->emplace("type", Serialization::JsonValue{std::string{asset_type_to_string(meta.type)}});
      entryMap->emplace("virtualPath", Serialization::JsonValue{meta.virtualPath});
      entryMap->emplace("sourceHash", Serialization::JsonValue{meta.sourceHash});
      entryMap->emplace("keepResident", Serialization::JsonValue{meta.keepResident});
      assetsMap->emplace(std::to_string(handle), std::move(entry));
    }
  }

  root.as_object()->emplace("version", Serialization::JsonValue{1});
  root.as_object()->emplace("assets", std::move(assetsObj));

  const std::string output = Serialization::dump_json(root, 2);
  if (!write_text_file(metaPath, output)) {
    KV_LOG_ERROR("AssetRegistry::SaveManifest failed to write '{}'.", metaPath.string());
    return false;
  }
  return true;
}

AssetHandle AssetRegistry::RegisterAsset(const std::string& virtualPath,
                                         AssetType type,
                                         bool keepResident) {
  std::unique_lock lock{m_mutex};
  const std::string normalized = normalize_virtual_path(virtualPath);
  if (normalized.empty()) {
    return kInvalidAssetHandle;
  }

  if (const auto existing = m_path_to_handle.find(normalized); existing != m_path_to_handle.end()) {
    if (auto metaIt = m_metadata.find(existing->second); metaIt != m_metadata.end()) {
      metaIt->second.keepResident = metaIt->second.keepResident || keepResident;
    }
    return existing->second;
  }

  AssetHandle handle = GenerateAssetHandle();
  while (m_metadata.contains(handle)) {
    handle = GenerateAssetHandle();
  }

  const std::filesystem::path diskPath =
    Serialization::resolve_virtual_path(normalized, m_project_root);

  AssetMetadata meta{};
  meta.handle = handle;
  meta.type = type;
  meta.virtualPath = normalized;
  meta.sourceHash = compute_file_fingerprint(diskPath);
  meta.lastUsedTick = m_tick_counter.fetch_add(1ULL, std::memory_order_relaxed);
  meta.keepResident = keepResident;

  m_path_to_handle.emplace(normalized, handle);
  m_metadata.emplace(handle, std::move(meta));
  set_state_locked(handle, AssetState::Unloaded);
  return handle;
}

AssetHandle AssetRegistry::ResolveHandle(const std::string& virtualPath) const {
  std::shared_lock lock{m_mutex};
  const std::string normalized = normalize_virtual_path(virtualPath);
  const auto it = m_path_to_handle.find(normalized);
  return (it != m_path_to_handle.end()) ? it->second : kInvalidAssetHandle;
}

std::optional<AssetMetadata> AssetRegistry::GetMetadata(AssetHandle handle) const {
  std::shared_lock lock{m_mutex};
  const auto it = m_metadata.find(handle);
  if (it == m_metadata.end()) {
    return std::nullopt;
  }
  return it->second;
}

AssetState AssetRegistry::GetState(AssetHandle handle) const {
  std::shared_lock lock{m_mutex};
  const auto it = m_states.find(handle);
  if (it == m_states.end()) {
    return AssetState::Unloaded;
  }
  return it->second->load(std::memory_order_acquire);
}

void AssetRegistry::RegisterLoader(AssetType type,
                                   WorkerLoadFn workerFn,
                                   MainThreadUploadFn uploadFn) {
  std::unique_lock lock{m_mutex};
  m_loaders[type] = LoaderEntry{std::move(workerFn), std::move(uploadFn)};
}

void AssetRegistry::RegisterEvictionHook(AssetType type, EvictionHook hook) {
  std::unique_lock lock{m_mutex};
  m_eviction_hooks[type] = std::move(hook);
}

void AssetRegistry::RequestLoadAsync(AssetHandle handle, LoadCallback onComplete) {
  AssetMetadata metaCopy{};
  std::filesystem::path diskPath{};
  LoaderEntry loaderCopy{};

  {
    std::shared_lock lock{m_mutex};
    const auto metaIt = m_metadata.find(handle);
    if (metaIt == m_metadata.end()) {
      if (onComplete) {
        onComplete(handle, false);
      }
      return;
    }

    const auto stateIt = m_states.find(handle);
    if (stateIt != m_states.end()) {
      AssetState expected = AssetState::Unloaded;
      if (!stateIt->second->compare_exchange_strong(
            expected, AssetState::Queued, std::memory_order_acq_rel)) {
        if (expected == AssetState::Failed) {
          stateIt->second->compare_exchange_strong(
            expected, AssetState::Queued, std::memory_order_acq_rel);
        } else {
          if (expected == AssetState::Loaded) {
            TouchAsset(handle);
            if (onComplete) {
              onComplete(handle, true);
            }
          }
          return;
        }
      }
    }

    metaCopy = metaIt->second;
    diskPath = Serialization::resolve_virtual_path(metaCopy.virtualPath, m_project_root);
    if (const auto loaderIt = m_loaders.find(metaCopy.type); loaderIt != m_loaders.end()) {
      loaderCopy = loaderIt->second;
    }
  }

  Core::Concurrency::TaskScheduler::get().submit(
    [this, handle, metaCopy = std::move(metaCopy), diskPath = std::move(diskPath),
     loaderCopy = std::move(loaderCopy), onComplete = std::move(onComplete)]() mutable {
      set_state(handle, AssetState::Loading);

      if (!loaderCopy.worker) {
        set_state(handle, AssetState::Failed);
        if (onComplete) {
          onComplete(handle, false);
        }
        return;
      }

      std::vector<std::byte> cpuPayload;
      std::uint64_t decodedBytes{0ULL};
      const bool ok = loaderCopy.worker(metaCopy, diskPath, cpuPayload, decodedBytes);
      if (!ok) {
        set_state(handle, AssetState::Failed);
        if (onComplete) {
          onComplete(handle, false);
        }
        return;
      }

      if (loaderCopy.upload) {
        std::lock_guard uploadLock{m_upload_mutex};
        m_upload_queue.push_back(PendingUpload{
          handle,
          metaCopy.type,
          std::move(cpuPayload),
          decodedBytes,
          std::move(onComplete)
        });
        return;
      }

      {
        std::unique_lock lock{m_mutex};
        if (auto it = m_metadata.find(handle); it != m_metadata.end()) {
          const std::uint64_t oldBytes = it->second.decodedByteSize;
          it->second.decodedByteSize = decodedBytes;
          it->second.lastUsedTick = m_tick_counter.fetch_add(1ULL, std::memory_order_relaxed);
          m_current_bytes.fetch_sub(
            std::min(oldBytes, m_current_bytes.load(std::memory_order_relaxed)),
            std::memory_order_relaxed);
          m_current_bytes.fetch_add(decodedBytes, std::memory_order_relaxed);
        }
        set_state_locked(handle, AssetState::Loaded);
      }

      EvictIfNeeded();
      if (onComplete) {
        onComplete(handle, true);
      }
    });
}

std::size_t AssetRegistry::ProcessMainThreadUploads(std::size_t maxPerFrame) {
  std::vector<PendingUpload> batch;
  {
    std::lock_guard uploadLock{m_upload_mutex};
    if (m_upload_queue.empty()) {
      return 0U;
    }
    const std::size_t count = std::min(maxPerFrame, m_upload_queue.size());
    batch.reserve(count);
    for (std::size_t i = 0U; i < count; ++i) {
      batch.push_back(std::move(m_upload_queue[i]));
    }
    m_upload_queue.erase(m_upload_queue.begin(),
                         m_upload_queue.begin() + static_cast<std::ptrdiff_t>(count));
  }

  std::size_t processed{0U};
  for (auto& item : batch) {
    AssetMetadata metaCopy{};
    MainThreadUploadFn uploadFn{};
    {
      std::shared_lock lock{m_mutex};
      const auto metaIt = m_metadata.find(item.handle);
      const auto loaderIt = m_loaders.find(item.type);
      if (metaIt != m_metadata.end()) {
        metaCopy = metaIt->second;
      }
      if (loaderIt != m_loaders.end()) {
        uploadFn = loaderIt->second.upload;
      }
    }

    const bool ok = uploadFn && uploadFn(metaCopy, std::move(item.cpuPayload));
    if (ok) {
      {
        std::unique_lock lock{m_mutex};
        if (auto it = m_metadata.find(item.handle); it != m_metadata.end()) {
          const std::uint64_t oldBytes = it->second.decodedByteSize;
          it->second.decodedByteSize = item.decodedBytes;
          it->second.lastUsedTick = m_tick_counter.fetch_add(1ULL, std::memory_order_relaxed);
          m_current_bytes.fetch_sub(
            std::min(oldBytes, m_current_bytes.load(std::memory_order_relaxed)),
            std::memory_order_relaxed);
          m_current_bytes.fetch_add(item.decodedBytes, std::memory_order_relaxed);
        }
        set_state_locked(item.handle, AssetState::Loaded);
      }
      EvictIfNeeded();
    } else {
      set_state(item.handle, AssetState::Failed);
    }

    if (item.callback) {
      item.callback(item.handle, ok);
    }
    ++processed;
  }

  return processed;
}

void AssetRegistry::SetMemoryBudgetBytes(std::uint64_t maxBytes) noexcept {
  m_memory_budget_bytes.store(maxBytes, std::memory_order_release);
}

std::uint64_t AssetRegistry::GetMemoryBudgetBytes() const noexcept {
  return m_memory_budget_bytes.load(std::memory_order_acquire);
}

std::uint64_t AssetRegistry::GetCurrentBytes() const noexcept {
  return m_current_bytes.load(std::memory_order_acquire);
}

void AssetRegistry::TouchAsset(AssetHandle handle) {
  std::unique_lock lock{m_mutex};
  if (auto it = m_metadata.find(handle); it != m_metadata.end()) {
    it->second.lastUsedTick = m_tick_counter.fetch_add(1ULL, std::memory_order_relaxed);
  }
}

std::size_t AssetRegistry::EvictIfNeeded() {
  const std::uint64_t budget = m_memory_budget_bytes.load(std::memory_order_acquire);
  if (m_current_bytes.load(std::memory_order_acquire) <= budget) {
    return 0U;
  }

  struct EvictCandidate {
    AssetMetadata meta;
    EvictionHook hook;
  };
  std::vector<EvictCandidate> evicted;

  {
    std::unique_lock lock{m_mutex};
    std::uint64_t current = m_current_bytes.load(std::memory_order_acquire);
    if (current <= budget) {
      return 0U;
    }

    std::vector<AssetMetadata*> candidates;
    candidates.reserve(m_metadata.size());
    for (auto& [handle, meta] : m_metadata) {
      if (meta.keepResident) {
        continue;
      }
      const auto stateIt = m_states.find(handle);
      if (stateIt == m_states.end() ||
          stateIt->second->load(std::memory_order_acquire) != AssetState::Loaded) {
        continue;
      }
      candidates.push_back(&meta);
    }

    std::sort(candidates.begin(), candidates.end(),
              [](const AssetMetadata* a, const AssetMetadata* b) noexcept {
                return a->lastUsedTick < b->lastUsedTick;
              });

    for (AssetMetadata* meta : candidates) {
      if (current <= budget) {
        break;
      }
      const std::uint64_t freed = meta->decodedByteSize;
      current = (current > freed) ? (current - freed) : 0ULL;
      meta->decodedByteSize = 0ULL;
      set_state_locked(meta->handle, AssetState::Unloaded);

      EvictionHook hook{};
      if (const auto hookIt = m_eviction_hooks.find(meta->type);
          hookIt != m_eviction_hooks.end()) {
        hook = hookIt->second;
      }
      evicted.push_back(EvictCandidate{*meta, std::move(hook)});
    }

    m_current_bytes.store(current, std::memory_order_release);
  }

  for (const auto& item : evicted) {
    if (item.hook) {
      item.hook(item.meta);
    }
  }

  return evicted.size();
}

bool AssetRegistry::WriteCacheIndex(const std::filesystem::path& cacheDir) const {
  Serialization::JsonValue root = Serialization::JsonValue::make_object();
  Serialization::JsonValue entriesObj = Serialization::JsonValue::make_object();

  {
    std::shared_lock lock{m_mutex};
    auto* entriesMap = entriesObj.as_object();
    for (const auto& [handle, entry] : m_cache_index) {
      Serialization::JsonValue item = Serialization::JsonValue::make_object();
      auto* itemMap = item.as_object();
      itemMap->emplace("sourceHash", Serialization::JsonValue{entry.sourceHash});
      itemMap->emplace("cacheFilename", Serialization::JsonValue{entry.cacheFilename});
      entriesMap->emplace(std::to_string(handle), std::move(item));
    }
  }

  root.as_object()->emplace("version", Serialization::JsonValue{1});
  root.as_object()->emplace("entries", std::move(entriesObj));

  const std::filesystem::path indexPath = cacheDir / "index.kancache";
  return write_text_file(indexPath, Serialization::dump_json(root, 2));
}

bool AssetRegistry::ReadCacheIndex(const std::filesystem::path& cacheDir) {
  const std::filesystem::path indexPath = cacheDir / "index.kancache";
  std::error_code ec;
  if (!std::filesystem::exists(indexPath, ec)) {
    return true;
  }

  std::string jsonText;
  if (!read_text_file(indexPath, jsonText)) {
    return false;
  }

  Serialization::JsonValue rootVal;
  std::string parseError;
  if (!Serialization::parse_json(jsonText, rootVal, parseError)) {
    KV_LOG_ERROR("AssetRegistry::ReadCacheIndex parse error in '{}': {}",
                 indexPath.string(),
                 parseError);
    return false;
  }

  const auto* entriesVal = rootVal.find("entries");
  if (entriesVal == nullptr || !entriesVal->is_object()) {
    return false;
  }

  std::unique_lock lock{m_mutex};
  m_cache_index.clear();
  for (const auto& [keyStr, itemVal] : *entriesVal->as_object()) {
    const AssetHandle handle = parse_handle_key(keyStr);
    if (handle == kInvalidAssetHandle || !itemVal.is_object()) {
      continue;
    }
    CacheIndexEntry entry{};
    entry.handle = handle;
    if (const auto* hashVal = itemVal.find("sourceHash")) {
      entry.sourceHash = hashVal->as_string();
    }
    if (const auto* fileVal = itemVal.find("cacheFilename")) {
      entry.cacheFilename = fileVal->as_string();
    }
    m_cache_index.emplace(handle, std::move(entry));
  }

  return true;
}

std::optional<CacheIndexEntry> AssetRegistry::FindCacheEntry(AssetHandle handle) const {
  std::shared_lock lock{m_mutex};
  const auto it = m_cache_index.find(handle);
  if (it == m_cache_index.end()) {
    return std::nullopt;
  }
  return it->second;
}

void AssetRegistry::UpsertCacheEntry(const CacheIndexEntry& entry) {
  if (entry.handle == kInvalidAssetHandle) {
    return;
  }
  std::unique_lock lock{m_mutex};
  m_cache_index[entry.handle] = entry;
}

void AssetRegistry::Clear() {
  {
    std::lock_guard uploadLock{m_upload_mutex};
    m_upload_queue.clear();
  }
  std::unique_lock lock{m_mutex};
  m_metadata.clear();
  m_path_to_handle.clear();
  m_states.clear();
  m_cache_index.clear();
  m_current_bytes.store(0ULL, std::memory_order_release);
}

} // namespace KanVerse::Asset
