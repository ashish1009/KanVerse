/**
 * @file Node.hpp
 * @brief Visual graph node container holding title, canvas geometry, and pins.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/UI/Graph/Pin.hpp>

#include <imgui.h>

#include <cstdint>
#include <string>
#include <vector>

namespace KanVerse::UI::Graph {

/**
 * @struct Node
 * @brief Visual node card placed on a NodeCanvas.
 */
struct Node {
  /// Unique identifier across the NodeCanvas.
  std::uint64_t id{0};

  /// Header title displayed on the node card.
  std::string title{"Node"};

  /// Top-left position in canvas coordinates.
  ImVec2 position{0.0f, 0.0f};

  /// Unscaled dimensions in canvas coordinates.
  ImVec2 size{180.0f, 84.0f};

  /// Header bar fill color (ABGR).
  ImU32 header_color{IM_COL32(48, 86, 150, 255)};

  /// Input pins rendered along the left edge.
  std::vector<Pin> inputs;

  /// Output pins rendered along the right edge.
  std::vector<Pin> outputs;

  /// Selection state for multi-node dragging and deletion.
  bool selected{false};
};

} // namespace KanVerse::UI::Graph
