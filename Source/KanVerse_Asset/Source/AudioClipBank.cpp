/**
 * @file AudioClipBank.cpp
 * @brief Implementation of KanVerse::Asset::AudioClipBank and RIFF/WAVE PCM parser.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Asset/AudioClipBank.hpp>
#include <KanVerse/Core/Logger.hpp>

#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <mutex>

namespace KanVerse::Asset {

namespace {

[[nodiscard]] std::uint16_t read_u16_le(const std::byte* ptr) noexcept {
  const auto b0 = static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(ptr[0]));
  const auto b1 = static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(ptr[1]));
  return static_cast<std::uint16_t>(b0 | (b1 << 8U));
}

[[nodiscard]] std::uint32_t read_u32_le(const std::byte* ptr) noexcept {
  const auto b0 = static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(ptr[0]));
  const auto b1 = static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(ptr[1]));
  const auto b2 = static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(ptr[2]));
  const auto b3 = static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(ptr[3]));
  return b0 | (b1 << 8U) | (b2 << 16U) | (b3 << 24U);
}

[[nodiscard]] bool tag_equals(const std::byte* ptr, const char (&tag)[5]) noexcept {
  return std::memcmp(ptr, tag, 4U) == 0;
}

[[nodiscard]] bool decode_wav_pcm(
  AssetHandle handle,
  std::span<const std::byte> bytes,
  AudioClipData& outClip) noexcept {
  if (bytes.size() < 44U) {
    return false;
  }
  if (!tag_equals(bytes.data(), "RIFF") || !tag_equals(bytes.data() + 8U, "WAVE")) {
    return false;
  }

  bool hasFmt{false};
  bool hasData{false};
  std::uint16_t audioFormat{0U};
  std::uint16_t channels{0U};
  std::uint32_t sampleRate{0U};
  std::uint16_t bitsPerSample{0U};
  std::span<const std::byte> dataChunk{};

  std::size_t offset{12U};
  while (offset + 8U <= bytes.size()) {
    const std::byte* chunkHeader = bytes.data() + offset;
    const std::uint32_t chunkSize = read_u32_le(chunkHeader + 4U);
    offset += 8U;

    if (chunkSize > bytes.size() - offset) {
      return false;
    }

    if (tag_equals(chunkHeader, "fmt ")) {
      if (chunkSize < 16U) {
        return false;
      }
      audioFormat = read_u16_le(bytes.data() + offset);
      channels = read_u16_le(bytes.data() + offset + 2U);
      sampleRate = read_u32_le(bytes.data() + offset + 4U);
      bitsPerSample = read_u16_le(bytes.data() + offset + 14U);
      hasFmt = true;
    } else if (tag_equals(chunkHeader, "data")) {
      dataChunk = bytes.subspan(offset, chunkSize);
      hasData = true;
    }

    offset += chunkSize;
    if ((chunkSize & 1U) != 0U && offset < bytes.size()) {
      ++offset;
    }
  }

  if (!hasFmt || !hasData || channels == 0U || sampleRate == 0U) {
    return false;
  }

  const bool isPcmInt = (audioFormat == 1U) &&
    (bitsPerSample == 8U || bitsPerSample == 16U ||
     bitsPerSample == 24U || bitsPerSample == 32U);
  const bool isIeeeFloat = (audioFormat == 3U) && (bitsPerSample == 32U);
  if (!isPcmInt && !isIeeeFloat) {
    return false;
  }

  const std::size_t bytesPerSample = bitsPerSample / 8U;
  const std::size_t bytesPerFrame = bytesPerSample * channels;
  if (bytesPerFrame == 0U || dataChunk.size() < bytesPerFrame) {
    return false;
  }

  const std::size_t frameCount = dataChunk.size() / bytesPerFrame;
  const std::size_t totalSamples = frameCount * channels;

  outClip.handle = handle;
  outClip.sampleRate = sampleRate;
  outClip.channels = channels;
  outClip.frameCount = static_cast<std::uint64_t>(frameCount);
  outClip.pcmSamples.resize(totalSamples);

  const std::byte* src = dataChunk.data();
  for (std::size_t i = 0U; i < totalSamples; ++i) {
    float sample{0.0f};
    if (isIeeeFloat) {
      std::memcpy(&sample, src, sizeof(float));
    } else if (bitsPerSample == 8U) {
      const auto u = std::to_integer<std::uint8_t>(src[0]);
      sample = (static_cast<float>(u) - 128.0f) / 128.0f;
    } else if (bitsPerSample == 16U) {
      const auto s16 = static_cast<std::int16_t>(read_u16_le(src));
      sample = static_cast<float>(s16) / 32768.0f;
    } else if (bitsPerSample == 24U) {
      const auto b0 = static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(src[0]));
      const auto b1 = static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(src[1]));
      const auto b2 = static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(src[2]));
      std::uint32_t raw = b0 | (b1 << 8U) | (b2 << 16U);
      if ((raw & 0x00800000U) != 0U) {
        raw |= 0xFF000000U;
      }
      const auto s32 = static_cast<std::int32_t>(raw);
      sample = static_cast<float>(s32) / 8388608.0f;
    } else if (bitsPerSample == 32U) {
      const auto s32 = static_cast<std::int32_t>(read_u32_le(src));
      sample = static_cast<float>(static_cast<double>(s32) / 2147483648.0);
    }
    outClip.pcmSamples[i] = std::clamp(sample, -1.0f, 1.0f);
    src += bytesPerSample;
  }

  outClip.byteSize = static_cast<std::uint64_t>(outClip.pcmSamples.size() * sizeof(float));
  return true;
}

} // namespace

bool AudioClipBank::LoadFromFile(AssetHandle handle, const std::filesystem::path& filePath) {
  if (handle == kInvalidAssetHandle) {
    return false;
  }

  std::ifstream ifs(filePath, std::ios::in | std::ios::binary | std::ios::ate);
  if (!ifs.is_open()) {
    KV_LOG_ERROR("AudioClipBank::LoadFromFile failed to open '{}'.", filePath.string());
    return false;
  }

  const std::streamsize fileSize = ifs.tellg();
  if (fileSize <= 0) {
    KV_LOG_ERROR("AudioClipBank::LoadFromFile empty/unreadable file '{}'.", filePath.string());
    return false;
  }

  std::vector<std::byte> bytes(static_cast<std::size_t>(fileSize));
  ifs.seekg(0, std::ios::beg);
  if (!ifs.read(reinterpret_cast<char*>(bytes.data()), fileSize)) {
    KV_LOG_ERROR("AudioClipBank::LoadFromFile read error on '{}'.", filePath.string());
    return false;
  }

  return LoadFromMemory(handle, bytes);
}

bool AudioClipBank::LoadFromMemory(AssetHandle handle, std::span<const std::byte> wavBytes) {
  if (handle == kInvalidAssetHandle || wavBytes.empty()) {
    return false;
  }

  auto clip = std::make_shared<AudioClipData>();
  if (!decode_wav_pcm(handle, wavBytes, *clip)) {
    KV_LOG_ERROR("AudioClipBank::LoadFromMemory unsupported or corrupt WAV for handle {}.",
                 handle);
    return false;
  }

  std::unique_lock lock{m_mutex};
  if (const auto existing = m_clips.find(handle); existing != m_clips.end()) {
    const std::uint64_t prevBytes = existing->second->byteSize;
    m_total_bytes.fetch_sub(
      std::min(prevBytes, m_total_bytes.load(std::memory_order_relaxed)),
      std::memory_order_relaxed);
  }
  m_total_bytes.fetch_add(clip->byteSize, std::memory_order_relaxed);
  m_clips[handle] = std::move(clip);
  return true;
}

std::shared_ptr<const AudioClipData> AudioClipBank::GetClip(AssetHandle handle) const {
  std::shared_lock lock{m_mutex};
  const auto it = m_clips.find(handle);
  return (it != m_clips.end()) ? it->second : nullptr;
}

bool AudioClipBank::UnloadClip(AssetHandle handle) {
  std::unique_lock lock{m_mutex};
  const auto it = m_clips.find(handle);
  if (it == m_clips.end()) {
    return false;
  }
  const std::uint64_t freed = it->second->byteSize;
  m_total_bytes.fetch_sub(
    std::min(freed, m_total_bytes.load(std::memory_order_relaxed)),
    std::memory_order_relaxed);
  m_clips.erase(it);
  return true;
}

void AudioClipBank::Clear() {
  std::unique_lock lock{m_mutex};
  m_clips.clear();
  m_total_bytes.store(0ULL, std::memory_order_release);
}

std::uint64_t AudioClipBank::GetTotalByteSize() const noexcept {
  return m_total_bytes.load(std::memory_order_acquire);
}

} // namespace KanVerse::Asset
