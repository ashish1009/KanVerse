/**
 * @file AssetRegistry.hpp
 * @brief Thread-safe asset UUID registry, manifest serializer, async streamer, and LRU cache.
 *
 * Manages `assets.kanmeta` persistence, `assets://` virtual path resolution,
 * asynchronous worker loading via TaskScheduler, main-thread GPU upload queues,
 * `.kancache` binary cache index tracking, and byte-budgeted LRU eviction.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Asset/AssetTypes.hpp>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace KanVerse::Asset {

/**
 * @struct CacheIndexEntry
 * @brief Record stored in `<cacheDir>/index.kancache` for baked asset blobs.
 */
struct CacheIndexEntry {
  /// Asset handle associated with the cached blob.
  AssetHandle handle{kInvalidAssetHandle};

  /// Source file fingerprint when the cached blob was produced.
  std::string sourceHash{};

  /// Relative filename of the baked blob inside the cache directory.
  std::string cacheFilename{};
};

/**
 * @class AssetRegistry
 * @brief Central thread-safe registry and streaming cache for engine assets.
 */
class AssetRegistry final {
public:
  /// Callback invoked when an asynchronous load completes or fails.
  using LoadCallback = std::function<void(AssetHandle handle, bool success)>;

  /// Worker-thread decode callback producing CPU payload bytes and byte accounting.
  using WorkerLoadFn = std::function<bool(
    const AssetMetadata& metadata,
    const std::filesystem::path& resolvedPath,
    std::vector<std::byte>& outCpuPayload,
    std::uint64_t& outDecodedBytes)>;

  /// Main-thread finalization callback (e.g. Metal texture/buffer upload).
  using MainThreadUploadFn = std::function<bool(
    const AssetMetadata& metadata,
    std::vector<std::byte>&& cpuPayload)>;

  /// Eviction callback invoked when an asset is purged by the LRU cache.
  using EvictionHook = std::function<void(const AssetMetadata& metadata)>;

  /// Default LRU memory budget (512 MiB).
  static constexpr std::uint64_t kDefaultMemoryBudgetBytes{512ULL * 1024ULL * 1024ULL};

  /**
   * @brief Constructs an empty AssetRegistry with the default 512 MiB budget.
   */
  AssetRegistry() = default;

  /// Non-copyable registry.
  AssetRegistry(const AssetRegistry&) = delete;
  /// Non-copyable registry.
  AssetRegistry& operator=(const AssetRegistry&) = delete;
  /// Non-movable registry.
  AssetRegistry(AssetRegistry&&) = delete;
  /// Non-movable registry.
  AssetRegistry& operator=(AssetRegistry&&) = delete;

  /**
   * @brief Sets the active project root used to resolve `assets://` URIs.
   *
   * @param projectRoot Root directory containing `Assets/`.
   */
  void SetProjectRoot(const std::filesystem::path& projectRoot);

  /**
   * @brief Returns the configured project root directory.
   *
   * @return Copy of the active project root path.
   */
  [[nodiscard]] std::filesystem::path GetProjectRoot() const;

  /**
   * @brief Resolves an asset's `assets://` URI to an on-disk path.
   *
   * @param virtualPath Virtual URI or path string.
   * @return Resolved filesystem path.
   */
  [[nodiscard]] std::filesystem::path ResolveDiskPath(const std::string& virtualPath) const;

  /**
   * @brief Loads asset entries from an `assets.kanmeta` JSON manifest.
   *
   * @param metaPath Path to `assets.kanmeta`.
   * @return true on success, false if file cannot be read or parsed.
   */
  bool LoadManifest(const std::filesystem::path& metaPath);

  /**
   * @brief Saves all registered asset entries to an `assets.kanmeta` JSON manifest.
   *
   * @param metaPath Destination path for `assets.kanmeta`.
   * @return true on success, false if file cannot be written.
   */
  [[nodiscard]] bool SaveManifest(const std::filesystem::path& metaPath) const;

  /**
   * @brief Registers an asset or returns its existing handle if already registered.
   *
   * Normalizes paths under `<projectRoot>/Assets/` into `assets://` URIs and
   * computes a source fingerprint when the file exists on disk.
   *
   * @param virtualPath Virtual `assets://...` URI or disk path.
   * @param type Asset classification.
   * @param keepResident If true, excludes asset from LRU eviction.
   * @return Valid non-zero AssetHandle.
   */
  [[nodiscard]] AssetHandle RegisterAsset(const std::string& virtualPath,
                                          AssetType type,
                                          bool keepResident = false);

  /**
   * @brief Resolves a virtual path to its registered AssetHandle.
   *
   * @param virtualPath Virtual `assets://...` URI or disk path.
   * @return Registered AssetHandle, or kInvalidAssetHandle if not found.
   */
  [[nodiscard]] AssetHandle ResolveHandle(const std::string& virtualPath) const;

  /**
   * @brief Retrieves a snapshot copy of metadata for `handle`.
   *
   * @param handle Target AssetHandle.
   * @return AssetMetadata if registered, std::nullopt otherwise.
   */
  [[nodiscard]] std::optional<AssetMetadata> GetMetadata(AssetHandle handle) const;

  /**
   * @brief Queries the current atomic streaming state of `handle`.
   *
   * @param handle Target AssetHandle.
   * @return Current AssetState (Unloaded if handle is unknown).
   */
  [[nodiscard]] AssetState GetState(AssetHandle handle) const;

  /**
   * @brief Registers worker decode and optional main-thread upload callbacks for a type.
   *
   * @param type Target AssetType.
   * @param workerFn Background worker decode function.
   * @param uploadFn Optional main-thread GPU/resource finalization function.
   */
  void RegisterLoader(AssetType type,
                      WorkerLoadFn workerFn,
                      MainThreadUploadFn uploadFn = nullptr);

  /**
   * @brief Registers an eviction callback invoked when LRU purges an asset of `type`.
   *
   * @param type Target AssetType.
   * @param hook Eviction cleanup callback.
   */
  void RegisterEvictionHook(AssetType type, EvictionHook hook);

  /**
   * @brief Schedules asynchronous loading of `handle` via TaskScheduler.
   *
   * Transitions state `Unloaded` -> `Queued` -> `Loading` -> `Loaded` / `Failed`.
   *
   * @param handle Target AssetHandle.
   * @param onComplete Optional completion callback.
   */
  void RequestLoadAsync(AssetHandle handle, LoadCallback onComplete = nullptr);

  /**
   * @brief Drains queued CPU payloads that require main-thread finalization.
   *
   * @param maxPerFrame Maximum number of pending uploads to process this frame.
   * @return Number of uploads finalized during this call.
   */
  std::size_t ProcessMainThreadUploads(std::size_t maxPerFrame = 4U);

  /**
   * @brief Configures the maximum resident byte budget for the LRU cache.
   *
   * @param maxBytes Maximum allowed resident decoded bytes.
   */
  void SetMemoryBudgetBytes(std::uint64_t maxBytes) noexcept;

  /**
   * @brief Returns the configured LRU memory budget in bytes.
   *
   * @return Memory budget in bytes.
   */
  [[nodiscard]] std::uint64_t GetMemoryBudgetBytes() const noexcept;

  /**
   * @brief Returns the total decoded byte footprint of currently loaded assets.
   *
   * @return Resident byte count.
   */
  [[nodiscard]] std::uint64_t GetCurrentBytes() const noexcept;

  /**
   * @brief Updates the monotonic LRU access tick for `handle`.
   *
   * @param handle Target AssetHandle.
   */
  void TouchAsset(AssetHandle handle);

  /**
   * @brief Evicts least-recently-used non-resident-pinned assets until within budget.
   *
   * @return Number of assets evicted.
   */
  std::size_t EvictIfNeeded();

  /**
   * @brief Writes `<cacheDir>/index.kancache` storing baked blob metadata.
   *
   * @param cacheDir Directory containing cached asset blobs.
   * @return true on success, false if writing fails.
   */
  [[nodiscard]] bool WriteCacheIndex(const std::filesystem::path& cacheDir) const;

  /**
   * @brief Reads `<cacheDir>/index.kancache` into memory.
   *
   * @param cacheDir Directory containing cached asset blobs.
   * @return true if loaded or directory has no index yet, false on parse error.
   */
  bool ReadCacheIndex(const std::filesystem::path& cacheDir);

  /**
   * @brief Looks up a cached blob entry by AssetHandle.
   *
   * @param handle Target AssetHandle.
   * @return CacheIndexEntry if present, std::nullopt otherwise.
   */
  [[nodiscard]] std::optional<CacheIndexEntry> FindCacheEntry(AssetHandle handle) const;

  /**
   * @brief Inserts or updates a cache index entry for `entry.handle`.
   *
   * @param entry CacheIndexEntry to record.
   */
  void UpsertCacheEntry(const CacheIndexEntry& entry);

  /**
   * @brief Clears all registered metadata, states, upload queues, and cache entries.
   */
  void Clear();

private:
  struct PendingUpload {
    AssetHandle handle{kInvalidAssetHandle};
    AssetType type{AssetType::Texture2D};
    std::vector<std::byte> cpuPayload{};
    std::uint64_t decodedBytes{0ULL};
    LoadCallback callback{nullptr};
  };

  struct LoaderEntry {
    WorkerLoadFn worker{nullptr};
    MainThreadUploadFn upload{nullptr};
  };

  [[nodiscard]] std::string normalize_virtual_path(const std::string& inputPath) const;
  void set_state_locked(AssetHandle handle, AssetState state);
  void set_state(AssetHandle handle, AssetState state);

  /// Protects m_metadata, m_path_to_handle, m_states, m_loaders, m_eviction_hooks, m_cache_index.
  mutable std::shared_mutex m_mutex;

  /// Active project root used for `assets://` resolution.
  std::filesystem::path m_project_root{};

  /// Registered asset metadata keyed by 64-bit AssetHandle.
  std::unordered_map<AssetHandle, AssetMetadata> m_metadata{};

  /// Lookup map from normalized virtual path to AssetHandle.
  std::unordered_map<std::string, AssetHandle> m_path_to_handle{};

  /// Per-asset atomic streaming state storage.
  std::unordered_map<AssetHandle, std::unique_ptr<std::atomic<AssetState>>> m_states{};

  /// Registered decode/upload pipelines keyed by AssetType.
  std::unordered_map<AssetType, LoaderEntry> m_loaders{};

  /// Registered eviction hooks keyed by AssetType.
  std::unordered_map<AssetType, EvictionHook> m_eviction_hooks{};

  /// Baked `.kancache` index entries keyed by AssetHandle.
  std::unordered_map<AssetHandle, CacheIndexEntry> m_cache_index{};

  /// Protects pending main-thread upload queue.
  std::mutex m_upload_mutex;

  /// Decoded CPU payloads awaiting main-thread finalization.
  std::vector<PendingUpload> m_upload_queue{};

  /// Monotonic tick counter for LRU ordering.
  std::atomic<std::uint64_t> m_tick_counter{1ULL};

  /// Current resident memory footprint across Loaded assets.
  std::atomic<std::uint64_t> m_current_bytes{0ULL};

  /// Configured LRU memory budget in bytes.
  std::atomic<std::uint64_t> m_memory_budget_bytes{kDefaultMemoryBudgetBytes};
};

} // namespace KanVerse::Asset
