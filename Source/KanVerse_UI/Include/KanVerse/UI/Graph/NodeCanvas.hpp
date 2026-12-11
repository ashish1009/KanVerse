/**
 * @file NodeCanvas.hpp
 * @brief Reusable interactive visual node graph canvas for KanVerse_UI.
 *
 * Defines KanVerse::UI::Graph::NodeCanvas supporting infinite zoomable grid,
 * cursor-anchored zoom (0.1x-2.0x), panning, marquee multi-select, typed pin
 * wiring, cubic bezier curves, wire cutting, and framing.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/UI/Graph/Link.hpp>
#include <KanVerse/UI/Graph/Node.hpp>
#include <KanVerse/UI/Graph/Pin.hpp>

#include <imgui.h>

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace KanVerse::UI::Graph {

/**
 * @class NodeCanvas
 * @brief Interactive visual node-and-wire canvas rendered with ImDrawList.
 */
class NodeCanvas final {
public:
  static constexpr float k_min_zoom{0.1f};
  static constexpr float k_max_zoom{2.0f};

  /**
   * @brief Creates and appends a new Node onto the canvas.
   *
   * @param title Node header title.
   * @param canvas_pos Top-left canvas coordinates.
   * @param header_color Header fill color (ABGR).
   * @param input_defs List of {name, PinType} input sockets.
   * @param output_defs List of {name, PinType} output sockets.
   * @return Newly assigned Node ID.
   */
  std::uint64_t add_node(
    std::string title,
    const ImVec2& canvas_pos,
    ImU32 header_color,
    const std::vector<std::pair<std::string, PinType>>& input_defs,
    const std::vector<std::pair<std::string, PinType>>& output_defs);

  /**
   * @brief Connects two compatible pins with a directed Link.
   *
   * @param pin_a_id First Pin ID (either Input or Output).
   * @param pin_b_id Second Pin ID (opposite kind).
   * @return true if the Link was created, false if incompatible or duplicate.
   */
  bool add_link(std::uint64_t pin_a_id, std::uint64_t pin_b_id);

  /**
   * @brief Removes a Link by ID.
   */
  void remove_link(std::uint64_t link_id);

  /**
   * @brief Removes a Node and all Links connected to its pins.
   */
  void remove_node(std::uint64_t node_id);

  /**
   * @brief Removes all currently selected nodes and their attached links.
   */
  void delete_selected_nodes();

  /**
   * @brief Clears selection state on all nodes.
   */
  void clear_selection() noexcept;

  /**
   * @brief Adjusts pan and zoom to frame all nodes within `canvas_size`.
   */
  void frame_all(const ImVec2& canvas_size) noexcept;

  /**
   * @brief Removes all nodes and links from the canvas.
   */
  void clear() noexcept;

  /**
   * @brief Renders the interactive canvas and processes pan/zoom/wiring/cutting.
   *
   * @param id Unique ImGui canvas identifier.
   * @param size Optional explicit size (0, 0 fills available content region).
   */
  void render(const char* id, const ImVec2& size = ImVec2(0.0f, 0.0f));

  [[nodiscard]] float get_zoom() const noexcept { return m_zoom; }
  [[nodiscard]] const std::vector<Node>& get_nodes() const noexcept { return m_nodes; }
  [[nodiscard]] const std::vector<Link>& get_links() const noexcept { return m_links; }

  /**
   * @brief Returns true on the frame the user right-clicks empty canvas space.
   */
  [[nodiscard]] bool consume_context_menu_request(ImVec2& out_canvas_pos) noexcept {
    if (!m_context_menu_requested) {
      return false;
    }
    m_context_menu_requested = false;
    out_canvas_pos = m_context_canvas_pos;
    return true;
  }

private:
  [[nodiscard]] Pin* find_pin(std::uint64_t pin_id) noexcept;
  [[nodiscard]] const Pin* find_pin(std::uint64_t pin_id) const noexcept;
  [[nodiscard]] ImVec2 canvas_to_screen(const ImVec2& canvas_pos,
                                          const ImVec2& origin) const noexcept;
  [[nodiscard]] ImVec2 screen_to_canvas(const ImVec2& screen_pos,
                                          const ImVec2& origin) const noexcept;
  void draw_grid(ImDrawList* draw_list,
                 const ImVec2& origin,
                 const ImVec2& size) const noexcept;
  void cut_links_crossing_segment(const ImVec2& a, const ImVec2& b);

  std::vector<Node> m_nodes;
  std::vector<Link> m_links;
  std::uint64_t m_next_id{1};

  ImVec2 m_pan{40.0f, 40.0f};
  float m_zoom{1.0f};

  bool m_is_panning{false};
  bool m_is_dragging_nodes{false};
  bool m_is_marquee{false};
  bool m_is_cutting{false};
  ImVec2 m_marquee_start{0.0f, 0.0f};
  ImVec2 m_cut_prev_pos{0.0f, 0.0f};

  std::uint64_t m_dragging_pin_id{0};
  std::uint64_t m_hovered_link_id{0};

  bool m_context_menu_requested{false};
  ImVec2 m_context_canvas_pos{0.0f, 0.0f};
};

} // namespace KanVerse::UI::Graph
