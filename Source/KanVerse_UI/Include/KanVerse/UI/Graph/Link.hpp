/**
 * @file Link.hpp
 * @brief Directed connection wire between an output Pin and an input Pin.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/UI/Graph/Pin.hpp>

#include <cstdint>

namespace KanVerse::UI::Graph {

/**
 * @struct Link
 * @brief Directed graph edge connecting start_pin_id (Output) to end_pin_id (Input).
 */
struct Link {
  /// Unique link identifier.
  std::uint64_t id{0};

  /// Source Output pin ID.
  std::uint64_t start_pin_id{0};

  /// Destination Input pin ID.
  std::uint64_t end_pin_id{0};

  /// Data/flow type of the connection for wire coloring.
  PinType type{PinType::Float};
};

} // namespace KanVerse::UI::Graph
