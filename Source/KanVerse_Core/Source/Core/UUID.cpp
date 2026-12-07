/**
 * @file UUID.cpp
 * @brief Thread-safe 64-bit UUID generator implementation.
 *
 * Uses a thread_local std::mt19937_64 Mersenne Twister seeded from
 * std::random_device to produce collision-resistant non-zero 64-bit UUIDs
 * with zero lock contention across threads.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/UUID.hpp>

#include <limits>
#include <random>

namespace KanVerse::Core {

namespace {

/// Per-thread 64-bit Mersenne Twister PRNG seeded from hardware entropy.
thread_local std::mt19937_64 s_engine([]() noexcept {
  std::random_device rd;
  return (static_cast<std::uint64_t>(rd()) << 32) | static_cast<std::uint64_t>(rd());
}());

/// Per-thread uniform distribution over [1, UINT64_MAX] ensuring non-zero IDs.
thread_local std::uniform_int_distribution<std::uint64_t> s_uniform_dist(
  1ULL,
  std::numeric_limits<std::uint64_t>::max());

} // namespace

UUID::UUID() noexcept
  : m_uuid(s_uniform_dist(s_engine)) {}

} // namespace KanVerse::Core
