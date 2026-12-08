/**
 * @file Registry.cpp
 * @brief Implementation of KanVerse::ECS::Registry entity lifecycle management.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/ECS/Registry.hpp>

namespace KanVerse::ECS {

EntityID Registry::create() {
  if (!m_free_indices.empty()) {
    const std::uint32_t index = m_free_indices.back();
    m_free_indices.pop_back();
    return make_entity_id(index, m_versions[index]);
  }

  const std::uint32_t index = static_cast<std::uint32_t>(m_versions.size());
  m_versions.push_back(1U);
  return make_entity_id(index, 1U);
}

void Registry::destroy(EntityID entity) {
  if (!is_valid(entity)) {
    return;
  }

  for (auto& [type_id, pool] : m_pools) {
    (void)type_id;
    pool->remove(entity);
  }

  const std::uint32_t index = get_entity_index(entity);
  ++m_versions[index];
  if (m_versions[index] == 0U) {
    m_versions[index] = 1U;
  }
  m_free_indices.push_back(index);
}

void Registry::destroy_deferred(EntityID entity) {
  if (is_valid(entity)) {
    m_deferred_deletions.push_back(entity);
  }
}

void Registry::flush_deferred() {
  for (const EntityID entity : m_deferred_deletions) {
    destroy(entity);
  }
  m_deferred_deletions.clear();
}

bool Registry::is_valid(EntityID entity) const noexcept {
  if (entity == k_null_entity) {
    return false;
  }

  const std::uint32_t index = get_entity_index(entity);
  if (index >= m_versions.size()) {
    return false;
  }

  return m_versions[index] == get_entity_version(entity);
}

std::size_t Registry::get_alive_count() const noexcept {
  return m_versions.size() - m_free_indices.size();
}

} // namespace KanVerse::ECS
