/**
 * @file LayerStack.hpp
 * @brief Ordered container managing engine Layer and Overlay lifecycles.
 *
 * Defines KanVerse::Core::LayerStack, separating standard world/simulation
 * layers (inserted at m_layer_insert_index) from UI/debug overlays (appended
 * at the back) so updates run front-to-back and events propagate back-to-front.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Layer.hpp>

#include <cstddef>
#include <vector>

namespace KanVerse::Core {

/**
 * @class LayerStack
 * @brief Owns and orders Layer instances for deterministic update and event routing.
 */
class LayerStack final {
public:
  using Iterator = std::vector<Layer*>::iterator;
  using ConstIterator = std::vector<Layer*>::const_iterator;
  using ReverseIterator = std::vector<Layer*>::reverse_iterator;
  using ConstReverseIterator = std::vector<Layer*>::const_reverse_iterator;

  /**
   * @brief Default-constructs an empty LayerStack.
   */
  LayerStack() noexcept = default;

  /**
   * @brief Detaches and deletes all managed layers in reverse order.
   */
  ~LayerStack() noexcept;

  /// Non-copyable stack resource.
  LayerStack(const LayerStack&) = delete;
  /// Non-copyable stack resource.
  LayerStack& operator=(const LayerStack&) = delete;
  /// Non-movable stack resource.
  LayerStack(LayerStack&&) = delete;
  /// Non-movable stack resource.
  LayerStack& operator=(LayerStack&&) = delete;

  /**
   * @brief Inserts a standard layer before overlays and invokes on_attach().
   *
   * @param layer Heap-allocated Layer owned by this LayerStack.
   */
  void push_layer(Layer* layer);

  /**
   * @brief Appends an overlay layer to the end of the stack and invokes on_attach().
   *
   * @param overlay Heap-allocated overlay Layer owned by this LayerStack.
   */
  void push_overlay(Layer* overlay);

  /**
   * @brief Detaches and removes a standard layer without deleting it.
   *
   * @param layer Pointer to a previously pushed standard layer.
   */
  void pop_layer(Layer* layer);

  /**
   * @brief Detaches and removes an overlay layer without deleting it.
   *
   * @param overlay Pointer to a previously pushed overlay layer.
   */
  void pop_overlay(Layer* overlay);

  /** @brief Returns a forward iterator to the first layer. */
  [[nodiscard]] Iterator begin() noexcept { return m_layers.begin(); }
  /** @brief Returns a forward iterator past the last layer/overlay. */
  [[nodiscard]] Iterator end() noexcept { return m_layers.end(); }
  /** @brief Returns a reverse iterator starting at the top-most overlay. */
  [[nodiscard]] ReverseIterator rbegin() noexcept { return m_layers.rbegin(); }
  /** @brief Returns a reverse iterator past the bottom-most layer. */
  [[nodiscard]] ReverseIterator rend() noexcept { return m_layers.rend(); }

  /** @brief Returns a const forward iterator to the first layer. */
  [[nodiscard]] ConstIterator begin() const noexcept { return m_layers.begin(); }
  /** @brief Returns a const forward iterator past the last layer/overlay. */
  [[nodiscard]] ConstIterator end() const noexcept { return m_layers.end(); }
  /** @brief Returns a const reverse iterator starting at the top-most overlay. */
  [[nodiscard]] ConstReverseIterator rbegin() const noexcept { return m_layers.rbegin(); }
  /** @brief Returns a const reverse iterator past the bottom-most layer. */
  [[nodiscard]] ConstReverseIterator rend() const noexcept { return m_layers.rend(); }

private:
  /// Ordered storage of standard layers [0, m_layer_insert_index) followed by overlays.
  std::vector<Layer*> m_layers;

  /// Split index separating standard layers from overlays.
  std::size_t m_layer_insert_index{0};
};

} // namespace KanVerse::Core
