/**
 * @file AssetTypes.hpp
 * @brief Core asset handle, metadata, state, and hashing types for KanVerse_Asset.
 *
 * Defines 64-bit UUID AssetHandle, AssetType, AssetState, AssetMetadata,
 * and deterministic FNV-1a fingerprinting helpers under KanVerse::Asset.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <format>
#include <random>
#include <span>
#include <string>
#include <string_view>

namespace KanVerse::Asset {

/// Unique 64-bit asset identifier persisted in manifests and scenes.
using AssetHandle = std::uint64_t;

/// Sentinel handle representing an unassigned or invalid asset reference.
inline constexpr AssetHandle kInvalidAssetHandle{0ULL};

/**
 * @enum AssetType
 * @brief Supported asset resource classifications in KanVerse_Asset.
 */
enum class AssetType : std::uint8_t {
  /// 2D GPU texture resource.
  Texture2D = 0,
  /// Decoded PCM audio clip resource.
  AudioClip,
  /// 3D geometry mesh resource.
  Mesh,
  /// Surface material definition.
  Material,
  /// Serialized `.kan` or `.kanbin` scene resource.
  Scene,
  /// Reusable `.kanprefab` entity subtree resource.
  Prefab,
  /// Vector or bitmap font resource.
  Font
};

/**
 * @enum AssetState
 * @brief Atomic-friendly lifecycle state for asynchronous asset streaming.
 */
enum class AssetState : std::uint8_t {
  /// Asset is registered in metadata but not resident in memory.
  Unloaded = 0,
  /// Asset load request is queued on TaskScheduler.
  Queued,
  /// Worker thread is currently decoding the asset payload.
  Loading,
  /// Asset is decoded, finalized, and resident in cache.
  Loaded,
  /// Asset load or decode failed; fallback may be active.
  Failed
};

/**
 * @struct AssetMetadata
 * @brief Persistent and runtime tracking record for a registered asset.
 */
struct AssetMetadata {
  /// Globally unique 64-bit asset handle.
  AssetHandle handle{kInvalidAssetHandle};

  /// Classification of the asset payload.
  AssetType type{AssetType::Texture2D};

  /// Portable virtual URI relative to project Assets/ (e.g. `assets://...`).
  std::string virtualPath{};

  /// 64-bit FNV-1a hex fingerprint of source file size and modification time.
  std::string sourceHash{};

  /// Resident decoded memory footprint in bytes for LRU budget accounting.
  std::uint64_t decodedByteSize{0ULL};

  /// Monotonic access tick used for LRU eviction ordering.
  std::uint64_t lastUsedTick{0ULL};

  /// When true, the LRU cache will not evict this asset under budget pressure.
  bool keepResident{false};
};

/**
 * @brief Generates a thread-safe, non-zero 64-bit random AssetHandle.
 *
 * Uses a thread-local `std::mt19937_64` seeded from `std::random_device`
 * and high-resolution clock entropy, guaranteeing the return value is never 0.
 *
 * @return Non-zero 64-bit AssetHandle.
 */
[[nodiscard]] inline AssetHandle GenerateAssetHandle() noexcept {
  thread_local std::mt19937_64 rng{[]() noexcept -> std::uint64_t {
    std::random_device rd;
    const std::uint64_t hi = static_cast<std::uint64_t>(rd());
    const std::uint64_t lo = static_cast<std::uint64_t>(rd());
    const auto now_ns = static_cast<std::uint64_t>(
      std::chrono::steady_clock::now().time_since_epoch().count());
    return (hi << 32U) ^ lo ^ now_ns;
  }()};

  AssetHandle handle{kInvalidAssetHandle};
  while (handle == kInvalidAssetHandle) {
    handle = rng();
  }
  return handle;
}

/**
 * @brief Converts an AssetType enum value to its canonical string name.
 *
 * @param type AssetType value.
 * @return String view representation suitable for JSON manifests.
 */
[[nodiscard]] constexpr std::string_view asset_type_to_string(AssetType type) noexcept {
  switch (type) {
    case AssetType::Texture2D: return "Texture2D";
    case AssetType::AudioClip: return "AudioClip";
    case AssetType::Mesh:      return "Mesh";
    case AssetType::Material:  return "Material";
    case AssetType::Scene:     return "Scene";
    case AssetType::Prefab:    return "Prefab";
    case AssetType::Font:      return "Font";
  }
  return "Texture2D";
}

/**
 * @brief Parses an AssetType enum value from its canonical string name.
 *
 * @param name String representation from manifest JSON.
 * @return Parsed AssetType, defaulting to AssetType::Texture2D if unrecognized.
 */
[[nodiscard]] constexpr AssetType asset_type_from_string(std::string_view name) noexcept {
  if (name == "Texture2D") { return AssetType::Texture2D; }
  if (name == "AudioClip") { return AssetType::AudioClip; }
  if (name == "Mesh")      { return AssetType::Mesh; }
  if (name == "Material")  { return AssetType::Material; }
  if (name == "Scene")     { return AssetType::Scene; }
  if (name == "Prefab")    { return AssetType::Prefab; }
  if (name == "Font")      { return AssetType::Font; }
  return AssetType::Texture2D;
}

/**
 * @brief Converts an AssetState enum value to a human-readable string.
 *
 * @param state AssetState value.
 * @return String view representation.
 */
[[nodiscard]] constexpr std::string_view asset_state_to_string(AssetState state) noexcept {
  switch (state) {
    case AssetState::Unloaded: return "Unloaded";
    case AssetState::Queued:   return "Queued";
    case AssetState::Loading:  return "Loading";
    case AssetState::Loaded:   return "Loaded";
    case AssetState::Failed:   return "Failed";
  }
  return "Unloaded";
}

/**
 * @brief Computes a 64-bit FNV-1a hash over an arbitrary byte span.
 *
 * @param data Input byte span.
 * @return 64-bit FNV-1a digest.
 */
[[nodiscard]] constexpr std::uint64_t compute_fnv1a_64(
  std::span<const std::byte> data) noexcept {
  constexpr std::uint64_t k_offset_basis{14695981039346656037ULL};
  constexpr std::uint64_t k_prime{1099511628211ULL};

  std::uint64_t hash = k_offset_basis;
  for (const std::byte b : data) {
    hash ^= static_cast<std::uint64_t>(b);
    hash *= k_prime;
  }
  return hash;
}

/**
 * @brief Computes a deterministic 16-char hex fingerprint from file size and mtime.
 *
 * @param file_path Path to the source asset on disk.
 * @return 16-character lowercase hex string, or empty string if file is inaccessible.
 */
[[nodiscard]] inline std::string compute_file_fingerprint(
  const std::filesystem::path& file_path) {
  std::error_code ec;
  if (!std::filesystem::exists(file_path, ec) ||
      !std::filesystem::is_regular_file(file_path, ec)) {
    return {};
  }

  const std::uint64_t size = std::filesystem::file_size(file_path, ec);
  if (ec) {
    return {};
  }

  const auto mtime = std::filesystem::last_write_time(file_path, ec);
  if (ec) {
    return {};
  }

  const auto mtime_ticks = static_cast<std::uint64_t>(mtime.time_since_epoch().count());
  const std::uint64_t payload[2]{size, mtime_ticks};
  const std::uint64_t digest = compute_fnv1a_64(
    std::as_bytes(std::span<const std::uint64_t, 2>{payload}));
  return std::format("{:016x}", digest);
}

} // namespace KanVerse::Asset
