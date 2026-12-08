/**
 * @file Entity.hpp
 * @brief Lightweight ergonomic Entity handle wrapping (EntityID, Registry*).
 *
 * Defines KanVerse::ECS::Entity for convenient component addition, lookup,
 * removal, and destruction while delegating storage to Registry.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Assert.hpp>
#include <KanVerse/ECS/Components.hpp>
#include <KanVerse/ECS/EntityID.hpp>
#include <KanVerse/ECS/Registry.hpp>

#include <string>
#include <utility>

namespace KanVerse::ECS {

/**
 * @class Entity
 * @brief Non-owning value handle pairing an EntityID with its Registry.
 */
class Entity final {
public:
  /**
   * @brief Default-constructs a null Entity handle.
   */
  constexpr Entity() noexcept = default;

  /**
   * @brief Constructs an Entity handle bound to an ID and Registry.
   *
   * @param id Generational EntityID.
   * @param registry Owning Registry pointer.
   */
  constexpr Entity(EntityID id, Registry* registry) noexcept
    : m_id(id)
    , m_registry(registry) {}

  /**
   * @brief Emplaces or replaces a component of type T on this entity.
   *
   * @tparam T Component type.
   * @tparam Args Constructor argument types for T.
   * @param args Forwarded constructor arguments.
   * @return Reference to the emplaced component.
   */
  template <typename T, typename... Args>
  T& add(Args&&... args) {
    KV_CORE_ASSERT(is_valid(), "Cannot add component to invalid Entity!");
    return m_registry->emplace<T>(m_id, std::forward<Args>(args)...);
  }

  /**
   * @brief Returns a mutable reference to component T owned by this entity.
   *
   * @tparam T Component type.
   * @return Mutable reference to T.
   */
  template <typename T>
  [[nodiscard]] T& get() {
    KV_CORE_ASSERT(is_valid(), "Cannot get component from invalid Entity!");
    return m_registry->get<T>(m_id);
  }

  /**
   * @brief Returns a const reference to component T owned by this entity.
   *
   * @tparam T Component type.
   * @return Const reference to T.
   */
  template <typename T>
  [[nodiscard]] const T& get() const {
    KV_CORE_ASSERT(is_valid(), "Cannot get component from invalid Entity!");
    return m_registry->get<T>(m_id);
  }

  /**
   * @brief Checks whether this entity is valid and owns component T.
   *
   * @tparam T Component type.
   * @return true if valid and owns T, false otherwise.
   */
  template <typename T>
  [[nodiscard]] bool has() const {
    return is_valid() && m_registry->has<T>(m_id);
  }

  /**
   * @brief Removes component T from this entity if present.
   *
   * @tparam T Component type.
   */
  template <typename T>
  void remove() {
    if (is_valid()) {
      m_registry->remove<T>(m_id);
    }
  }

  /**
   * @brief Immediately destroys this entity and invalidates the handle.
   */
  void destroy() {
    if (m_registry != nullptr && m_id != k_null_entity) {
      m_registry->destroy(m_id);
      m_id = k_null_entity;
    }
  }

  /**
   * @brief Checks whether this handle refers to a currently alive entity.
   *
   * @return true if bound to a Registry and EntityID is valid.
   */
  [[nodiscard]] bool is_valid() const noexcept {
    return m_registry != nullptr && m_registry->is_valid(m_id);
  }

  /**
   * @brief Returns the underlying generational 64-bit EntityID.
   *
   * @return Underlying EntityID.
   */
  [[nodiscard]] constexpr EntityID get_id() const noexcept {
    return m_id;
  }

  /**
   * @brief Implicit conversion to the underlying EntityID.
   */
  [[nodiscard]] constexpr operator EntityID() const noexcept {
    return m_id;
  }

  /**
   * @brief Evaluates to true if the entity handle is valid.
   */
  [[nodiscard]] explicit operator bool() const noexcept {
    return is_valid();
  }

private:
  /// Underlying generational 64-bit entity identifier.
  EntityID m_id{k_null_entity};

  /// Non-owning pointer to the host Registry.
  Registry* m_registry{nullptr};
};

inline Entity Registry::create_entity(std::string_view tag) {
  const EntityID id = create();
  emplace<TagComponent>(id, std::string{tag});
  return Entity{id, this};
}

} // namespace KanVerse::ECS
