/**
 * @file TriggerVolume.hpp
 * @brief Non-blocking TriggerVolume overlap lifecycle tracker (Enter/Stay/Exit).
 *
 * Defines TriggerEventType, TriggerEvent, TriggerCallback, and TriggerTracker
 * under KanVerse::Physics for tracking trigger overlaps across fixed steps.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <cstdint>
#include <functional>
#include <unordered_set>
#include <vector>

namespace KanVerse::Physics {

/**
 * @enum TriggerEventType
 * @brief Lifecycle state transition of a trigger volume overlap.
 */
enum class TriggerEventType : std::uint8_t {
  Enter = 0,
  Stay,
  Exit
};

/**
 * @struct TriggerEvent
 * @brief Overlap event emitted for a trigger volume and an overlapping body.
 */
struct TriggerEvent {
  /// Lifecycle phase (Enter, Stay, or Exit).
  TriggerEventType type{TriggerEventType::Enter};

  /// Body ID of the trigger volume (or first body when both are triggers).
  std::uint64_t trigger_body_id{0U};

  /// Body ID of the overlapping body.
  std::uint64_t other_body_id{0U};
};

/// Callback invoked for each dispatched TriggerEvent.
using TriggerCallback = std::function<void(const TriggerEvent&)>;

/**
 * @class TriggerTracker
 * @brief Canonical pair tracker emitting Enter, Stay, and Exit trigger events.
 */
class TriggerTracker final {
public:
  /**
   * @brief Advances overlap buffers at the start of a fixed physics step.
   *
   * Moves `m_curr_overlaps` into `m_prev_overlaps` and clears `m_curr_overlaps`.
   */
  void begin_step() noexcept;

  /**
   * @brief Records an active overlap between `trigger_id` and `other_id`.
   *
   * Stores the pair canonically (`a < b`) while preserving which body is the trigger.
   *
   * @param trigger_id Body ID of the trigger volume.
   * @param other_id Body ID of the overlapping body.
   */
  void record_overlap(std::uint64_t trigger_id, std::uint64_t other_id);

  /**
   * @brief Compares current vs. previous overlaps and dispatches Enter/Stay/Exit events.
   *
   * @param out_events Cleared and populated with all events emitted this step.
   */
  void finalize_and_dispatch(std::vector<TriggerEvent>& out_events);

  /**
   * @brief Registers a callback invoked synchronously for each dispatched event.
   *
   * @param callback Callback function (may be empty to clear).
   */
  void set_callback(TriggerCallback callback);

  /**
   * @brief Clears all tracked overlap history.
   */
  void clear() noexcept;

private:
  struct CanonicalPair {
    std::uint64_t a{0U};
    std::uint64_t b{0U};
    std::uint64_t trigger_id{0U};
    std::uint64_t other_id{0U};

    [[nodiscard]] bool operator==(const CanonicalPair& rhs) const noexcept {
      return a == rhs.a && b == rhs.b;
    }
  };

  struct CanonicalPairHash {
    [[nodiscard]] std::size_t operator()(const CanonicalPair& pair) const noexcept {
      const std::size_t h1 = std::hash<std::uint64_t>{}(pair.a);
      const std::size_t h2 = std::hash<std::uint64_t>{}(pair.b);
      return h1 ^ (h2 + 0x9E3779B97F4A7C15ULL + (h1 << 6U) + (h1 >> 2U));
    }
  };

  std::unordered_set<CanonicalPair, CanonicalPairHash> m_prev_overlaps;
  std::unordered_set<CanonicalPair, CanonicalPairHash> m_curr_overlaps;
  TriggerCallback m_callback;
};

} // namespace KanVerse::Physics
