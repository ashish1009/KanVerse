/**
 * @file View.hpp
 * @brief Zero-overhead multi-component ECS view iterator.
 *
 * Defines KanVerse::ECS::View<Components...>, selecting the smallest
 * component pool as the lead array and yielding entities matching all types.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/ECS/EntityID.hpp>
#include <KanVerse/ECS/SparseSet.hpp>

#include <array>
#include <cstddef>
#include <limits>
#include <tuple>
#include <vector>

namespace KanVerse::ECS {

/**
 * @class View
 * @brief Non-owning query view iterating entities that possess all Components.
 *
 * @tparam Components Required component types.
 */
template <typename... Components>
class View {
  static_assert(sizeof...(Components) > 0, "View requires at least one component type.");

public:
  /**
   * @class Iterator
   * @brief Forward iterator filtering lead pool entities against all component pools.
   */
  class Iterator {
  public:
    /**
     * @brief Constructs a View iterator positioned at `index` in `lead_entities`.
     *
     * @param view Owning View pointer.
     * @param lead_entities Smallest dense entity array, or nullptr if empty.
     * @param index Starting element index.
     */
    Iterator(const View* view,
             const std::vector<EntityID>* lead_entities,
             std::size_t index) noexcept
      : m_view(view)
      , m_lead_entities(lead_entities)
      , m_index(index) {
      advance_to_valid();
    }

    /**
     * @brief Dereferences the iterator to the current matching EntityID.
     *
     * @return Matching EntityID.
     */
    [[nodiscard]] EntityID operator*() const noexcept {
      return (*m_lead_entities)[m_index];
    }

    /**
     * @brief Advances to the next entity matching all requested components.
     *
     * @return Reference to this iterator.
     */
    Iterator& operator++() noexcept {
      ++m_index;
      advance_to_valid();
      return *this;
    }

    /**
     * @brief Inequality comparison for range-based for loops.
     *
     * @param other Other iterator to compare against.
     * @return true if positioned at different indices.
     */
    [[nodiscard]] bool operator!=(const Iterator& other) const noexcept {
      return m_index != other.m_index;
    }

  private:
    void advance_to_valid() noexcept {
      if (m_lead_entities == nullptr) {
        return;
      }
      const std::size_t count = m_lead_entities->size();
      while (m_index < count && !m_view->matches_all((*m_lead_entities)[m_index])) {
        ++m_index;
      }
    }

    const View* m_view{nullptr};
    const std::vector<EntityID>* m_lead_entities{nullptr};
    std::size_t m_index{0};
  };

  /**
   * @brief Constructs a View from pointers to each component's SparseSet.
   *
   * @param pools Tuple of SparseSet<Components>* (any nullptr yields an empty view).
   */
  explicit View(std::tuple<SparseSet<Components>*...> pools) noexcept
    : m_pools(pools) {
    select_smallest_pool();
  }

  /**
   * @brief Returns an iterator to the first matching entity.
   *
   * @return Begin Iterator.
   */
  [[nodiscard]] Iterator begin() const noexcept {
    return Iterator{this, m_lead_entities, 0};
  }

  /**
   * @brief Returns a sentinel iterator past the last lead entity.
   *
   * @return End Iterator.
   */
  [[nodiscard]] Iterator end() const noexcept {
    const std::size_t count = (m_lead_entities != nullptr) ? m_lead_entities->size() : 0;
    return Iterator{this, m_lead_entities, count};
  }

  /**
   * @brief Invokes a callback for every entity matching all component types.
   *
   * @tparam Func Callable accepting `(EntityID, Components&...)`.
   * @param func Callback invoked per matching entity.
   */
  template <typename Func>
  void each(Func&& func) {
    if (m_lead_entities == nullptr) {
      return;
    }

    const std::vector<EntityID>& entities = *m_lead_entities;
    for (const EntityID id : entities) {
      if (matches_all(id)) {
        func(id, std::get<SparseSet<Components>*>(m_pools)->get(id)...);
      }
    }
  }

private:
  [[nodiscard]] bool matches_all(EntityID id) const noexcept {
    return (std::get<SparseSet<Components>*>(m_pools)->has(id) && ...);
  }

  void select_smallest_pool() noexcept {
    const std::array<const ISparseSet*, sizeof...(Components)> pool_array{
      static_cast<const ISparseSet*>(std::get<SparseSet<Components>*>(m_pools))...
    };

    std::size_t smallest_size = std::numeric_limits<std::size_t>::max();
    const ISparseSet* smallest_pool = nullptr;

    for (const ISparseSet* pool : pool_array) {
      if (pool == nullptr) {
        m_lead_entities = nullptr;
        return;
      }
      if (pool->size() < smallest_size) {
        smallest_size = pool->size();
        smallest_pool = pool;
      }
    }

    m_lead_entities = (smallest_pool != nullptr) ? &smallest_pool->dense_entities() : nullptr;
  }

  /// Pointers to each requested component's SparseSet pool.
  std::tuple<SparseSet<Components>*...> m_pools;

  /// Dense entity list of the smallest pool (minimizes candidate checks).
  const std::vector<EntityID>* m_lead_entities{nullptr};
};

} // namespace KanVerse::ECS
