/**
 * @file LayerStack.cpp
 * @brief Implementation of KanVerse::Core::LayerStack.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/LayerStack.hpp>

#include <algorithm>
#include <cstddef>

namespace KanVerse::Core {

LayerStack::~LayerStack() noexcept {
  for (auto it = m_layers.rbegin(); it != m_layers.rend(); ++it) {
    if (*it != nullptr) {
      (*it)->on_detach();
      delete *it;
    }
  }
  m_layers.clear();
  m_layer_insert_index = 0;
}

void LayerStack::push_layer(Layer* layer) {
  if (layer == nullptr) {
    return;
  }

  m_layers.emplace(
    m_layers.begin() + static_cast<std::ptrdiff_t>(m_layer_insert_index),
    layer);
  ++m_layer_insert_index;
  layer->on_attach();
}

void LayerStack::push_overlay(Layer* overlay) {
  if (overlay == nullptr) {
    return;
  }

  m_layers.emplace_back(overlay);
  overlay->on_attach();
}

void LayerStack::pop_layer(Layer* layer) {
  if (layer == nullptr) {
    return;
  }

  auto split_end = m_layers.begin() + static_cast<std::ptrdiff_t>(m_layer_insert_index);
  auto it = std::find(m_layers.begin(), split_end, layer);
  if (it != split_end) {
    layer->on_detach();
    m_layers.erase(it);
    --m_layer_insert_index;
  }
}

void LayerStack::pop_overlay(Layer* overlay) {
  if (overlay == nullptr) {
    return;
  }

  auto split_begin = m_layers.begin() + static_cast<std::ptrdiff_t>(m_layer_insert_index);
  auto it = std::find(split_begin, m_layers.end(), overlay);
  if (it != m_layers.end()) {
    overlay->on_detach();
    m_layers.erase(it);
  }
}

} // namespace KanVerse::Core
