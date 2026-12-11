/**
 * @file Broadphase.cpp
 * @brief Implementation of Sweep & Prune (SAP) Broadphase partitioning.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Physics/Broadphase.hpp>

#include <algorithm>

namespace KanVerse::Physics {

void Broadphase::insert_or_update(const BroadphaseProxy& proxy) {
  const auto it = m_id_to_index.find(proxy.body_id);
  if (it != m_id_to_index.end()) {
    m_proxies[it->second] = proxy;
    return;
  }

  const std::size_t new_index = m_proxies.size();
  m_proxies.push_back(proxy);
  m_id_to_index.emplace(proxy.body_id, new_index);
}

void Broadphase::remove(std::uint64_t body_id) {
  const auto it = m_id_to_index.find(body_id);
  if (it == m_id_to_index.end()) {
    return;
  }

  const std::size_t idx = it->second;
  const std::size_t last_idx = m_proxies.size() - 1U;
  if (idx != last_idx) {
    m_proxies[idx] = m_proxies[last_idx];
    m_id_to_index[m_proxies[idx].body_id] = idx;
  }
  m_proxies.pop_back();
  m_id_to_index.erase(it);
}

void Broadphase::clear() noexcept {
  m_proxies.clear();
  m_id_to_index.clear();
}

void Broadphase::compute_pairs(std::vector<BroadphasePair>& out_pairs) {
  out_pairs.clear();
  if (m_proxies.size() < 2U) {
    return;
  }

  std::sort(
    m_proxies.begin(),
    m_proxies.end(),
    [](const BroadphaseProxy& a, const BroadphaseProxy& b) {
      return a.world_aabb.min.x < b.world_aabb.min.x;
    });

  for (std::size_t i = 0; i < m_proxies.size(); ++i) {
    m_id_to_index[m_proxies[i].body_id] = i;
  }

  for (std::size_t i = 0; i < m_proxies.size(); ++i) {
    const BroadphaseProxy& a = m_proxies[i];
    for (std::size_t j = i + 1U; j < m_proxies.size(); ++j) {
      const BroadphaseProxy& b = m_proxies[j];

      // Primary X-axis sweep early exit: no further proxy can overlap `a`.
      if (b.world_aabb.min.x > a.world_aabb.max.x) {
        break;
      }

      if (a.is_static && b.is_static) {
        continue;
      }

      if ((a.layer & b.layer) == 0U) {
        continue;
      }

      if (a.world_aabb.min.y <= b.world_aabb.max.y &&
          a.world_aabb.max.y >= b.world_aabb.min.y &&
          a.world_aabb.min.z <= b.world_aabb.max.z &&
          a.world_aabb.max.z >= b.world_aabb.min.z) {
        const std::uint64_t id_min = std::min(a.body_id, b.body_id);
        const std::uint64_t id_max = std::max(a.body_id, b.body_id);
        out_pairs.push_back(BroadphasePair{id_min, id_max});
      }
    }
  }
}

void Broadphase::query_aabb(const AABB& query,
                            std::vector<std::uint64_t>& out_body_ids,
                            std::uint32_t layer_mask) const {
  out_body_ids.clear();
  for (const BroadphaseProxy& proxy : m_proxies) {
    if ((proxy.layer & layer_mask) == 0U) {
      continue;
    }
    if (proxy.world_aabb.overlaps(query)) {
      out_body_ids.push_back(proxy.body_id);
    }
  }
}

} // namespace KanVerse::Physics
