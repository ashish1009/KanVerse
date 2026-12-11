/**
 * @file Broadphase.hpp
 * @brief Sweep & Prune (SAP) spatial partitioning with static-static pair culling.
 *
 * Defines BroadphaseProxy, BroadphasePair, and Broadphase under KanVerse::Physics
 * for fast broad-phase overlap pair generation, layer bitmask filtering, and
 * AABB region queries.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Physics/CollisionShapes.hpp>

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace KanVerse::Physics {

/**
 * @struct BroadphaseProxy
 * @brief World-space bounding proxy representing a collidable physics body.
 */
struct BroadphaseProxy {
  /// Unique body/entity identifier.
  std::uint64_t body_id{0U};

  /// World-space axis-aligned bounding box.
  AABB world_aabb{};

  /// True for immovable/static geometry (static-static pairs are culled).
  bool is_static{false};

  /// Collision layer bitmask (pairs with (a.layer & b.layer) == 0 are skipped).
  std::uint32_t layer{0xFFFFFFFFU};
};

/**
 * @struct BroadphasePair
 * @brief Canonical overlapping body pair with a < b ordering.
 */
struct BroadphasePair {
  /// Smaller body identifier.
  std::uint64_t a{0U};

  /// Larger body identifier.
  std::uint64_t b{0U};
};

/**
 * @class Broadphase
 * @brief Axis-sorted Sweep & Prune (SAP) broad-phase collision accelerator.
 */
class Broadphase final {
public:
  /**
   * @brief Inserts a new proxy or updates an existing proxy's bounds and flags.
   *
   * @param proxy BroadphaseProxy descriptor.
   */
  void insert_or_update(const BroadphaseProxy& proxy);

  /**
   * @brief Removes a body proxy by ID if present.
   *
   * @param body_id Body identifier to remove.
   */
  void remove(std::uint64_t body_id);

  /**
   * @brief Removes all proxies from the broadphase.
   */
  void clear() noexcept;

  /**
   * @brief Sweeps sorted X-axis bounds and emits unique overlapping candidate pairs.
   *
   * Strictly culls static-static pairs and skips pairs whose layer masks do
   * not share at least one bit.
   *
   * @param out_pairs Cleared and populated with canonical BroadphasePair entries.
   */
  void compute_pairs(std::vector<BroadphasePair>& out_pairs);

  /**
   * @brief Queries all proxies whose world AABB overlaps `query` and matches `layer_mask`.
   *
   * @param query World-space query AABB.
   * @param out_body_ids Cleared and populated with overlapping body IDs.
   * @param layer_mask Bitmask filter applied against proxy.layer.
   */
  void query_aabb(const AABB& query,
                  std::vector<std::uint64_t>& out_body_ids,
                  std::uint32_t layer_mask = 0xFFFFFFFFU) const;

  /**
   * @brief Returns read-only access to the active proxy list.
   */
  [[nodiscard]] const std::vector<BroadphaseProxy>& get_proxies() const noexcept {
    return m_proxies;
  }

  /**
   * @brief Returns the number of registered proxies.
   */
  [[nodiscard]] std::size_t get_proxy_count() const noexcept {
    return m_proxies.size();
  }

private:
  /// Contiguous proxy storage sorted along X during compute_pairs().
  std::vector<BroadphaseProxy> m_proxies;

  /// Maps body_id -> index inside m_proxies for O(1) update/removal.
  std::unordered_map<std::uint64_t, std::size_t> m_id_to_index;
};

} // namespace KanVerse::Physics
