/**
 * @file RoundTripCheck.hpp
 * @brief Self-contained `.kan` JSON and `.kanbin` binary scene round-trip verifier.
 *
 * Serializes an active ECS::Registry to temporary `.kan` and `.kanbin` files,
 * reloads each into a scratch ECS::Registry, and diffs entity counts, tags,
 * transforms, physics components, NaN/Inf cleanliness, and AssetHandles.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/ECS/Registry.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace KanVerse::Serialization {

/**
 * @struct RoundTripReport
 * @brief Diagnostic summary produced by RunSceneRoundTripCheck().
 */
struct RoundTripReport {
  /// True if both `.kan` and `.kanbin` round-trips matched with zero mismatches.
  bool passed{false};

  /// Detailed descriptions of any detected discrepancies or serialization errors.
  std::vector<std::string> mismatches{};

  /// Total alive entity count in the verified source scene.
  std::size_t entityCount{0U};

  /// Elapsed save + load duration for `.kan` JSON in milliseconds.
  double jsonMs{0.0};

  /// Elapsed save + load duration for `.kanbin` binary in milliseconds.
  double binaryMs{0.0};
};

/**
 * @brief Verifies `.kan` JSON and `.kanbin` binary scene round-trip integrity.
 *
 * @param sourceRegistry Active source ECS Registry to serialize and verify.
 * @param tempDir Scratch directory for temporary `.kan` / `.kanbin` test files.
 * @param projectRoot Optional project root for `assets://` path relativization.
 * @param referencedAssetHandles Optional AssetHandles to verify remain non-zero.
 * @return RoundTripReport containing pass/fail status, timings, and mismatches.
 */
[[nodiscard]] RoundTripReport RunSceneRoundTripCheck(
  const ECS::Registry& sourceRegistry,
  const std::filesystem::path& tempDir,
  const std::filesystem::path& projectRoot = {},
  std::span<const std::uint64_t> referencedAssetHandles = {});

} // namespace KanVerse::Serialization
