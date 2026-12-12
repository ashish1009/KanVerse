/**
 * @file AudioClipBank.hpp
 * @brief Thread-safe decoded PCM audio clip bank for AVAudioEngine/CoreAudio.
 *
 * Parses uncompressed RIFF/WAVE PCM streams with strict bounds validation and
 * tracks sample rate, channel count, frame count, and byte footprint for LRU.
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
#include <memory>
#include <shared_mutex>
#include <span>
#include <unordered_map>
#include <vector>

namespace KanVerse::Asset {

/**
 * @struct AudioClipData
 * @brief Decoded interleaved 32-bit floating-point PCM audio buffer.
 */
struct AudioClipData {
  /// AssetHandle identifying this audio clip.
  AssetHandle handle{kInvalidAssetHandle};

  /// Sample rate in Hz (e.g., 44100 or 48000).
  std::uint32_t sampleRate{0U};

  /// Number of interleaved audio channels (e.g., 1 = mono, 2 = stereo).
  std::uint32_t channels{0U};

  /// Total number of audio frames (`pcmSamples.size() / channels`).
  std::uint64_t frameCount{0ULL};

  /// Interleaved normalized float PCM samples in `[-1.0f, 1.0f]`.
  std::vector<float> pcmSamples{};

  /// Memory footprint of decoded PCM buffer in bytes.
  std::uint64_t byteSize{0ULL};
};

/**
 * @class AudioClipBank
 * @brief Thread-safe repository of decoded PCM audio clips with LRU byte tracking.
 */
class AudioClipBank final {
public:
  AudioClipBank() = default;

  /// Non-copyable clip bank.
  AudioClipBank(const AudioClipBank&) = delete;
  /// Non-copyable clip bank.
  AudioClipBank& operator=(const AudioClipBank&) = delete;
  /// Non-movable clip bank.
  AudioClipBank(AudioClipBank&&) = delete;
  /// Non-movable clip bank.
  AudioClipBank& operator=(AudioClipBank&&) = delete;

  /**
   * @brief Loads and decodes an uncompressed PCM `.wav` file from disk.
   *
   * @param handle AssetHandle key for storage.
   * @param filePath Path to `.wav` file on disk.
   * @return true if decoded and stored, false on I/O or format error.
   */
  bool LoadFromFile(AssetHandle handle, const std::filesystem::path& filePath);

  /**
   * @brief Decodes an uncompressed PCM `.wav` byte buffer from memory.
   *
   * @param handle AssetHandle key for storage.
   * @param wavBytes Raw `.wav` file bytes.
   * @return true if decoded and stored, false on corrupt or unsupported data.
   */
  bool LoadFromMemory(AssetHandle handle, std::span<const std::byte> wavBytes);

  /**
   * @brief Retrieves a shared read-only reference to a loaded AudioClipData.
   *
   * @param handle Target AssetHandle.
   * @return Shared pointer to clip data, or nullptr if not loaded.
   */
  [[nodiscard]] std::shared_ptr<const AudioClipData> GetClip(AssetHandle handle) const;

  /**
   * @brief Unloads a clip from the bank and updates total byte accounting.
   *
   * @param handle Target AssetHandle.
   * @return true if the clip existed and was removed, false otherwise.
   */
  bool UnloadClip(AssetHandle handle);

  /**
   * @brief Removes all clips from the bank and resets byte accounting to 0.
   */
  void Clear();

  /**
   * @brief Returns total decoded PCM bytes currently resident in this bank.
   *
   * @return Resident byte count.
   */
  [[nodiscard]] std::uint64_t GetTotalByteSize() const noexcept;

private:
  /// Protects m_clips map across concurrent worker loads and audio thread reads.
  mutable std::shared_mutex m_mutex;

  /// Resident decoded clips keyed by AssetHandle.
  std::unordered_map<AssetHandle, std::shared_ptr<AudioClipData>> m_clips{};

  /// Sum of `byteSize` across all resident clips.
  std::atomic<std::uint64_t> m_total_bytes{0ULL};
};

} // namespace KanVerse::Asset
