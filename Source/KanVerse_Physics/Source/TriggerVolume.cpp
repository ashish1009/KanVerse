/**
 * @file TriggerVolume.cpp
 * @brief Implementation of TriggerTracker Enter/Stay/Exit overlap dispatch.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Physics/TriggerVolume.hpp>

#include <algorithm>
#include <utility>

namespace KanVerse::Physics {

void TriggerTracker::begin_step() noexcept {
  m_prev_overlaps = std::move(m_curr_overlaps);
  m_curr_overlaps.clear();
}

void TriggerTracker::record_overlap(std::uint64_t trigger_id, std::uint64_t other_id) {
  if (trigger_id == other_id) {
    return;
  }

  CanonicalPair pair{
    std::min(trigger_id, other_id),
    std::max(trigger_id, other_id),
    trigger_id,
    other_id
  };
  m_curr_overlaps.insert(pair);
}

void TriggerTracker::finalize_and_dispatch(std::vector<TriggerEvent>& out_events) {
  out_events.clear();

  for (const CanonicalPair& curr : m_curr_overlaps) {
    const TriggerEventType type = m_prev_overlaps.contains(curr)
      ? TriggerEventType::Stay
      : TriggerEventType::Enter;
    out_events.push_back(TriggerEvent{type, curr.trigger_id, curr.other_id});
  }

  for (const CanonicalPair& prev : m_prev_overlaps) {
    if (!m_curr_overlaps.contains(prev)) {
      out_events.push_back(TriggerEvent{
        TriggerEventType::Exit,
        prev.trigger_id,
        prev.other_id
      });
    }
  }

  if (m_callback) {
    for (const TriggerEvent& event : out_events) {
      m_callback(event);
    }
  }
}

void TriggerTracker::set_callback(TriggerCallback callback) {
  m_callback = std::move(callback);
}

void TriggerTracker::clear() noexcept {
  m_prev_overlaps.clear();
  m_curr_overlaps.clear();
}

} // namespace KanVerse::Physics
