/**
 * @file Pin.hpp
 * @brief Typed input/output node pin definitions for KanVerse_Graph.
 *
 * Defines KanVerse::UI::Graph::PinKind, PinType, Pin, and Obsidian-friendly
 * pin color/compatibility helpers.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <imgui.h>

#include <cstdint>
#include <string>

namespace KanVerse::UI::Graph {

/**
 * @enum PinKind
 * @brief Direction of data or execution flow for a node pin.
 */
enum class PinKind : std::uint8_t {
  Input = 0,
  Output
};

/**
 * @enum PinType
 * @brief Strongly typed value or execution category carried by a node pin.
 */
enum class PinType : std::uint8_t {
  Float = 0,
  Vec2,
  Vec3,
  Vec4,
  Texture,
  Flow
};

/**
 * @struct Pin
 * @brief Connection socket belonging to a Graph Node.
 */
struct Pin {
  /// Unique identifier across the NodeCanvas.
  std::uint64_t id{0};

  /// Owning Node identifier.
  std::uint64_t node_id{0};

  /// Display label next to the pin socket.
  std::string name;

  /// Input or Output direction.
  PinKind kind{PinKind::Input};

  /// Value/execution type.
  PinType type{PinType::Float};

  /// Cached screen-space center updated each frame during rendering.
  ImVec2 screen_pos{0.0f, 0.0f};
};

/**
 * @brief Returns an Obsidian-friendly ABGR color for the given PinType.
 *
 * @param type PinType to colorize.
 * @return ImU32 ABGR color value.
 */
[[nodiscard]] inline ImU32 get_pin_color(PinType type) noexcept {
  switch (type) {
    case PinType::Float:   return IM_COL32(110, 225, 165, 255); // Mint
    case PinType::Vec2:    return IM_COL32(75,  210, 215, 255); // Teal
    case PinType::Vec3:    return IM_COL32(240, 205, 85,  255); // Yellow
    case PinType::Vec4:    return IM_COL32(185, 120, 245, 255); // Purple
    case PinType::Texture: return IM_COL32(245, 145, 70,  255); // Orange
    case PinType::Flow:    return IM_COL32(235, 238, 245, 255); // White
  }
  return IM_COL32(200, 200, 200, 255);
}

/**
 * @brief Checks whether two pins can legally be connected by a Link.
 *
 * @param a First Pin.
 * @param b Second Pin.
 * @return true if opposite kinds, different nodes, and matching PinType.
 */
[[nodiscard]] inline bool are_pins_compatible(const Pin& a, const Pin& b) noexcept {
  return a.node_id != b.node_id &&
         a.kind != b.kind &&
         a.type == b.type;
}

} // namespace KanVerse::UI::Graph
