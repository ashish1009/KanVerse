/**
 * @file ScriptableEntity.hpp
 * @brief Base class for native C++ entity behavior scripts in KanVerse_ECS.
 *
 * Defines KanVerse::ECS::ScriptableEntity with on_create, on_update, and
 * on_destroy lifecycle hooks and typed component accessors forwarding to the
 * owning Entity handle.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/TimeStep.hpp>
#include <KanVerse/ECS/Entity.hpp>

#include <utility>

namespace KanVerse::ECS {

namespace Systems {
class NativeScriptSystem;
} // namespace Systems

/**
 * @class ScriptableEntity
 * @brief Polymorphic base class for native C++ entity scripts.
 */
class ScriptableEntity {
public:
  /**
   * @brief Virtual destructor for safe script teardown via base pointer.
   */
  virtual ~ScriptableEntity() = default;

  /**
   * @brief Invoked once when the script is first instantiated by NativeScriptSystem.
   */
  virtual void on_create() {}

  /**
   * @brief Invoked every frame while the owning entity is active.
   *
   * @param ts Frame delta duration.
   */
  virtual void on_update(Core::TimeStep ts) {
    (void)ts;
  }

  /**
   * @brief Invoked before the script instance is destroyed.
   */
  virtual void on_destroy() {}

protected:
  /**
   * @brief Returns a mutable reference to component T on the owning entity.
   *
   * @tparam T Component type.
   * @return Mutable reference to T.
   */
  template <typename T>
  [[nodiscard]] T& get_component() {
    return m_entity.get<T>();
  }

  /**
   * @brief Returns a const reference to component T on the owning entity.
   *
   * @tparam T Component type.
   * @return Const reference to T.
   */
  template <typename T>
  [[nodiscard]] const T& get_component() const {
    return m_entity.get<T>();
  }

  /**
   * @brief Checks whether the owning entity has component T.
   *
   * @tparam T Component type.
   * @return true if present, false otherwise.
   */
  template <typename T>
  [[nodiscard]] bool has_component() const {
    return m_entity.has<T>();
  }

  /**
   * @brief Adds or replaces component T on the owning entity.
   *
   * @tparam T Component type.
   * @tparam Args Constructor argument types for T.
   * @param args Forwarded constructor arguments.
   * @return Reference to the emplaced component.
   */
  template <typename T, typename... Args>
  T& add_component(Args&&... args) {
    return m_entity.add<T>(std::forward<Args>(args)...);
  }

  /**
   * @brief Removes component T from the owning entity.
   *
   * @tparam T Component type.
   */
  template <typename T>
  void remove_component() {
    m_entity.remove<T>();
  }

  /**
   * @brief Returns the wrapped Entity handle.
   *
   * @return Copy of m_entity.
   */
  [[nodiscard]] Entity get_entity() const noexcept {
    return m_entity;
  }

private:
  friend class Systems::NativeScriptSystem;

  /// Handle to the entity this script instance is attached to.
  Entity m_entity{};
};

} // namespace KanVerse::ECS
