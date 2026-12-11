/**
 * @file NodeCanvas.cpp
 * @brief Implementation of KanVerse::UI::Graph::NodeCanvas.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/UI/Graph/NodeCanvas.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace KanVerse::UI::Graph {

namespace {

constexpr float k_header_height{26.0f};
constexpr float k_pin_row_height{22.0f};
constexpr float k_pin_radius{5.5f};

[[nodiscard]] ImVec2 eval_cubic_bezier(const ImVec2& p0,
                                       const ImVec2& p1,
                                       const ImVec2& p2,
                                       const ImVec2& p3,
                                       float t) noexcept {
  const float u = 1.0f - t;
  const float tt = t * t;
  const float uu = u * u;
  const float uuu = uu * u;
  const float ttt = tt * t;
  return ImVec2{
    uuu * p0.x + 3.0f * uu * t * p1.x + 3.0f * u * tt * p2.x + ttt * p3.x,
    uuu * p0.y + 3.0f * uu * t * p1.y + 3.0f * u * tt * p2.y + ttt * p3.y
  };
}

[[nodiscard]] float dist_sq_point_segment(const ImVec2& p,
                                          const ImVec2& a,
                                          const ImVec2& b) noexcept {
  const float abx = b.x - a.x;
  const float aby = b.y - a.y;
  const float len_sq = abx * abx + aby * aby;
  if (len_sq <= 1e-6f) {
    const float dx = p.x - a.x;
    const float dy = p.y - a.y;
    return dx * dx + dy * dy;
  }
  const float t = std::clamp(((p.x - a.x) * abx + (p.y - a.y) * aby) / len_sq, 0.0f, 1.0f);
  const float proj_x = a.x + t * abx;
  const float proj_y = a.y + t * aby;
  const float dx = p.x - proj_x;
  const float dy = p.y - proj_y;
  return dx * dx + dy * dy;
}

[[nodiscard]] bool segments_intersect(const ImVec2& a1,
                                      const ImVec2& a2,
                                      const ImVec2& b1,
                                      const ImVec2& b2) noexcept {
  auto cross = [](const ImVec2& o, const ImVec2& p, const ImVec2& q) noexcept {
    return (p.x - o.x) * (q.y - o.y) - (p.y - o.y) * (q.x - o.x);
  };
  const float d1 = cross(b1, b2, a1);
  const float d2 = cross(b1, b2, a2);
  const float d3 = cross(a1, a2, b1);
  const float d4 = cross(a1, a2, b2);
  return ((d1 > 0.0f && d2 < 0.0f) || (d1 < 0.0f && d2 > 0.0f)) &&
         ((d3 > 0.0f && d4 < 0.0f) || (d3 < 0.0f && d4 > 0.0f));
}

[[nodiscard]] float distance_to_bezier(const ImVec2& pt,
                                       const ImVec2& p0,
                                       const ImVec2& p1,
                                       const ImVec2& p2,
                                       const ImVec2& p3) noexcept {
  float min_d2 = std::numeric_limits<float>::max();
  ImVec2 prev = p0;
  constexpr int k_steps = 16;
  for (int i = 1; i <= k_steps; ++i) {
    const float t = static_cast<float>(i) / static_cast<float>(k_steps);
    const ImVec2 curr = eval_cubic_bezier(p0, p1, p2, p3, t);
    min_d2 = std::min(min_d2, dist_sq_point_segment(pt, prev, curr));
    prev = curr;
  }
  return std::sqrt(min_d2);
}

[[nodiscard]] bool bezier_intersects_segment(const ImVec2& seg_a,
                                             const ImVec2& seg_b,
                                             const ImVec2& p0,
                                             const ImVec2& p1,
                                             const ImVec2& p2,
                                             const ImVec2& p3) noexcept {
  ImVec2 prev = p0;
  constexpr int k_steps = 16;
  for (int i = 1; i <= k_steps; ++i) {
    const float t = static_cast<float>(i) / static_cast<float>(k_steps);
    const ImVec2 curr = eval_cubic_bezier(p0, p1, p2, p3, t);
    if (segments_intersect(seg_a, seg_b, prev, curr)) {
      return true;
    }
    prev = curr;
  }
  return false;
}

} // namespace

std::uint64_t NodeCanvas::add_node(
  std::string title,
  const ImVec2& canvas_pos,
  ImU32 header_color,
  const std::vector<std::pair<std::string, PinType>>& input_defs,
  const std::vector<std::pair<std::string, PinType>>& output_defs) {
  Node node;
  node.id = m_next_id++;
  node.title = std::move(title);
  node.position = canvas_pos;
  node.header_color = header_color;

  for (const auto& [name, type] : input_defs) {
    node.inputs.push_back(Pin{m_next_id++, node.id, name, PinKind::Input, type, ImVec2{0, 0}});
  }
  for (const auto& [name, type] : output_defs) {
    node.outputs.push_back(Pin{m_next_id++, node.id, name, PinKind::Output, type, ImVec2{0, 0}});
  }

  const std::size_t max_rows = std::max<std::size_t>(1U, std::max(node.inputs.size(), node.outputs.size()));
  node.size = ImVec2{196.0f, k_header_height + 12.0f + static_cast<float>(max_rows) * k_pin_row_height};
  m_nodes.push_back(std::move(node));
  return m_nodes.back().id;
}

bool NodeCanvas::add_link(std::uint64_t pin_a_id, std::uint64_t pin_b_id) {
  const Pin* pa = find_pin(pin_a_id);
  const Pin* pb = find_pin(pin_b_id);
  if (pa == nullptr || pb == nullptr || !are_pins_compatible(*pa, *pb)) {
    return false;
  }

  const Pin* out_pin = (pa->kind == PinKind::Output) ? pa : pb;
  const Pin* in_pin = (pa->kind == PinKind::Input) ? pa : pb;

  // Replace existing link on input pin so each input has a clean single driver.
  m_links.erase(
    std::remove_if(m_links.begin(), m_links.end(), [in_pin](const Link& l) {
      return l.end_pin_id == in_pin->id;
    }),
    m_links.end());

  m_links.push_back(Link{m_next_id++, out_pin->id, in_pin->id, out_pin->type});
  return true;
}

void NodeCanvas::remove_link(std::uint64_t link_id) {
  m_links.erase(
    std::remove_if(m_links.begin(), m_links.end(), [link_id](const Link& l) {
      return l.id == link_id;
    }),
    m_links.end());
}

void NodeCanvas::remove_node(std::uint64_t node_id) {
  std::vector<std::uint64_t> owned_pins;
  for (const Node& node : m_nodes) {
    if (node.id == node_id) {
      for (const Pin& p : node.inputs) {
        owned_pins.push_back(p.id);
      }
      for (const Pin& p : node.outputs) {
        owned_pins.push_back(p.id);
      }
      break;
    }
  }

  m_links.erase(
    std::remove_if(m_links.begin(), m_links.end(), [&owned_pins](const Link& l) {
      return std::find(owned_pins.begin(), owned_pins.end(), l.start_pin_id) != owned_pins.end() ||
             std::find(owned_pins.begin(), owned_pins.end(), l.end_pin_id) != owned_pins.end();
    }),
    m_links.end());

  m_nodes.erase(
    std::remove_if(m_nodes.begin(), m_nodes.end(), [node_id](const Node& n) {
      return n.id == node_id;
    }),
    m_nodes.end());
}

void NodeCanvas::delete_selected_nodes() {
  std::vector<std::uint64_t> to_remove;
  for (const Node& n : m_nodes) {
    if (n.selected) {
      to_remove.push_back(n.id);
    }
  }
  for (std::uint64_t id : to_remove) {
    remove_node(id);
  }
}

void NodeCanvas::clear_selection() noexcept {
  for (Node& n : m_nodes) {
    n.selected = false;
  }
}

void NodeCanvas::frame_all(const ImVec2& canvas_size) noexcept {
  if (m_nodes.empty() || canvas_size.x <= 1.0f || canvas_size.y <= 1.0f) {
    m_pan = ImVec2{40.0f, 40.0f};
    m_zoom = 1.0f;
    return;
  }

  ImVec2 min_pt{std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
  ImVec2 max_pt{std::numeric_limits<float>::lowest(), std::numeric_limits<float>::lowest()};
  for (const Node& n : m_nodes) {
    min_pt.x = std::min(min_pt.x, n.position.x);
    min_pt.y = std::min(min_pt.y, n.position.y);
    max_pt.x = std::max(max_pt.x, n.position.x + n.size.x);
    max_pt.y = std::max(max_pt.y, n.position.y + n.size.y);
  }

  const float box_w = std::max(max_pt.x - min_pt.x, 100.0f);
  const float box_h = std::max(max_pt.y - min_pt.y, 100.0f);
  const float padding = 80.0f;
  const float zx = (canvas_size.x - padding) / box_w;
  const float zy = (canvas_size.y - padding) / box_h;
  m_zoom = std::clamp(std::min(zx, zy), k_min_zoom, 1.25f);

  const ImVec2 box_center{(min_pt.x + max_pt.x) * 0.5f, (min_pt.y + max_pt.y) * 0.5f};
  m_pan = ImVec2{
    canvas_size.x * 0.5f - box_center.x * m_zoom,
    canvas_size.y * 0.5f - box_center.y * m_zoom
  };
}

void NodeCanvas::clear() noexcept {
  m_nodes.clear();
  m_links.clear();
  m_dragging_pin_id = 0;
  m_hovered_link_id = 0;
}

Pin* NodeCanvas::find_pin(std::uint64_t pin_id) noexcept {
  for (Node& n : m_nodes) {
    for (Pin& p : n.inputs) {
      if (p.id == pin_id) return &p;
    }
    for (Pin& p : n.outputs) {
      if (p.id == pin_id) return &p;
    }
  }
  return nullptr;
}

const Pin* NodeCanvas::find_pin(std::uint64_t pin_id) const noexcept {
  for (const Node& n : m_nodes) {
    for (const Pin& p : n.inputs) {
      if (p.id == pin_id) return &p;
    }
    for (const Pin& p : n.outputs) {
      if (p.id == pin_id) return &p;
    }
  }
  return nullptr;
}

ImVec2 NodeCanvas::canvas_to_screen(const ImVec2& canvas_pos, const ImVec2& origin) const noexcept {
  return ImVec2{
    origin.x + m_pan.x + canvas_pos.x * m_zoom,
    origin.y + m_pan.y + canvas_pos.y * m_zoom
  };
}

ImVec2 NodeCanvas::screen_to_canvas(const ImVec2& screen_pos, const ImVec2& origin) const noexcept {
  return ImVec2{
    (screen_pos.x - origin.x - m_pan.x) / m_zoom,
    (screen_pos.y - origin.y - m_pan.y) / m_zoom
  };
}

void NodeCanvas::draw_grid(ImDrawList* draw_list,
                           const ImVec2& origin,
                           const ImVec2& size) const noexcept {
  draw_list->AddRectFilled(origin, ImVec2{origin.x + size.x, origin.y + size.y}, IM_COL32(18, 18, 20, 255));

  const float minor_step = 24.0f * m_zoom;
  const float major_step = 120.0f * m_zoom;

  if (minor_step >= 6.0f) {
    const float start_x = std::fmod(m_pan.x, minor_step);
    const float start_y = std::fmod(m_pan.y, minor_step);
    for (float x = start_x; x < size.x; x += minor_step) {
      draw_list->AddLine(ImVec2{origin.x + x, origin.y}, ImVec2{origin.x + x, origin.y + size.y}, IM_COL32(28, 28, 32, 255));
    }
    for (float y = start_y; y < size.y; y += minor_step) {
      draw_list->AddLine(ImVec2{origin.x, origin.y + y}, ImVec2{origin.x + size.x, origin.y + y}, IM_COL32(28, 28, 32, 255));
    }
  }

  const float major_x = std::fmod(m_pan.x, major_step);
  const float major_y = std::fmod(m_pan.y, major_step);
  for (float x = major_x; x < size.x; x += major_step) {
    draw_list->AddLine(ImVec2{origin.x + x, origin.y}, ImVec2{origin.x + x, origin.y + size.y}, IM_COL32(42, 42, 48, 255));
  }
  for (float y = major_y; y < size.y; y += major_step) {
    draw_list->AddLine(ImVec2{origin.x, origin.y + y}, ImVec2{origin.x + size.x, origin.y + y}, IM_COL32(42, 42, 48, 255));
  }
}

void NodeCanvas::cut_links_crossing_segment(const ImVec2& a, const ImVec2& b) {
  std::vector<std::uint64_t> to_cut;
  for (const Link& link : m_links) {
    const Pin* p_start = find_pin(link.start_pin_id);
    const Pin* p_end = find_pin(link.end_pin_id);
    if (p_start == nullptr || p_end == nullptr) {
      continue;
    }
    const float tang = std::max(40.0f * m_zoom, std::abs(p_end->screen_pos.x - p_start->screen_pos.x) * 0.45f);
    const ImVec2 cp1{p_start->screen_pos.x + tang, p_start->screen_pos.y};
    const ImVec2 cp2{p_end->screen_pos.x - tang, p_end->screen_pos.y};
    if (bezier_intersects_segment(a, b, p_start->screen_pos, cp1, cp2, p_end->screen_pos)) {
      to_cut.push_back(link.id);
    }
  }
  for (std::uint64_t id : to_cut) {
    remove_link(id);
  }
}

void NodeCanvas::render(const char* id, const ImVec2& size) {
  ImVec2 avail = ImGui::GetContentRegionAvail();
  const ImVec2 canvas_size{
    (size.x > 0.0f) ? size.x : std::max(avail.x, 1.0f),
    (size.y > 0.0f) ? size.y : std::max(avail.y, 1.0f)
  };

  const ImVec2 origin = ImGui::GetCursorScreenPos();
  ImGui::InvisibleButton(
    id,
    canvas_size,
    ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle);

  const bool canvas_hovered = ImGui::IsItemHovered();
  const bool canvas_focused = ImGui::IsItemFocused() || canvas_hovered;
  const ImGuiIO& io = ImGui::GetIO();
  const ImVec2 mouse_pos = io.MousePos;

  ImDrawList* draw_list = ImGui::GetWindowDrawList();
  draw_list->PushClipRect(origin, ImVec2{origin.x + canvas_size.x, origin.y + canvas_size.y}, true);
  draw_grid(draw_list, origin, canvas_size);

  // Cursor-anchored scroll wheel zoom (0.1x to 2.0x)
  if (canvas_hovered && io.MouseWheel != 0.0f) {
    const ImVec2 canvas_before = screen_to_canvas(mouse_pos, origin);
    const float factor = (io.MouseWheel > 0.0f) ? 1.1f : (1.0f / 1.1f);
    m_zoom = std::clamp(m_zoom * factor, k_min_zoom, k_max_zoom);
    m_pan = ImVec2{
      mouse_pos.x - origin.x - canvas_before.x * m_zoom,
      mouse_pos.y - origin.y - canvas_before.y * m_zoom
    };
  }

  // Update cached pin screen positions
  for (Node& node : m_nodes) {
    const ImVec2 n_min = canvas_to_screen(node.position, origin);
    const ImVec2 n_max = canvas_to_screen(
      ImVec2{node.position.x + node.size.x, node.position.y + node.size.y}, origin);
    const float hdr_h = k_header_height * m_zoom;
    const float row_h = k_pin_row_height * m_zoom;

    for (std::size_t i = 0; i < node.inputs.size(); ++i) {
      node.inputs[i].screen_pos = ImVec2{
        n_min.x,
        n_min.y + hdr_h + (0.5f + static_cast<float>(i)) * row_h + 6.0f * m_zoom
      };
    }
    for (std::size_t i = 0; i < node.outputs.size(); ++i) {
      node.outputs[i].screen_pos = ImVec2{
        n_max.x,
        n_min.y + hdr_h + (0.5f + static_cast<float>(i)) * row_h + 6.0f * m_zoom
      };
    }
  }

  // Hit-test pins & links
  std::uint64_t hovered_pin_id = 0;
  const float pin_hit_r = std::max(8.0f, k_pin_radius * m_zoom + 4.0f);
  for (const Node& node : m_nodes) {
    for (const Pin& p : node.inputs) {
      const float dx = mouse_pos.x - p.screen_pos.x;
      const float dy = mouse_pos.y - p.screen_pos.y;
      if ((dx * dx + dy * dy) <= (pin_hit_r * pin_hit_r)) {
        hovered_pin_id = p.id;
      }
    }
    for (const Pin& p : node.outputs) {
      const float dx = mouse_pos.x - p.screen_pos.x;
      const float dy = mouse_pos.y - p.screen_pos.y;
      if ((dx * dx + dy * dy) <= (pin_hit_r * pin_hit_r)) {
        hovered_pin_id = p.id;
      }
    }
  }

  m_hovered_link_id = 0;
  if (hovered_pin_id == 0 && canvas_hovered) {
    float best_dist = 8.0f;
    for (const Link& link : m_links) {
      const Pin* p_start = find_pin(link.start_pin_id);
      const Pin* p_end = find_pin(link.end_pin_id);
      if (p_start == nullptr || p_end == nullptr) continue;
      const float tang = std::max(40.0f * m_zoom, std::abs(p_end->screen_pos.x - p_start->screen_pos.x) * 0.45f);
      const ImVec2 cp1{p_start->screen_pos.x + tang, p_start->screen_pos.y};
      const ImVec2 cp2{p_end->screen_pos.x - tang, p_end->screen_pos.y};
      const float d = distance_to_bezier(mouse_pos, p_start->screen_pos, cp1, cp2, p_end->screen_pos);
      if (d < best_dist) {
        best_dist = d;
        m_hovered_link_id = link.id;
      }
    }
  }

  // Panning (Middle drag, Right drag, or Alt+Left on empty canvas)
  if (canvas_hovered && (ImGui::IsMouseClicked(ImGuiMouseButton_Middle) ||
                         (io.KeyAlt && hovered_pin_id == 0 && m_hovered_link_id == 0 &&
                          ImGui::IsMouseClicked(ImGuiMouseButton_Left)))) {
    m_is_panning = true;
  }
  if (m_is_panning) {
    if (ImGui::IsMouseDown(ImGuiMouseButton_Middle) ||
        ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
      m_pan.x += io.MouseDelta.x;
      m_pan.y += io.MouseDelta.y;
    } else {
      m_is_panning = false;
    }
  }

  // Right-click pan or context menu
  if (canvas_hovered && ImGui::IsMouseDragging(ImGuiMouseButton_Right, 4.0f)) {
    m_pan.x += io.MouseDelta.x;
    m_pan.y += io.MouseDelta.y;
  } else if (canvas_hovered && ImGui::IsMouseReleased(ImGuiMouseButton_Right) &&
             !ImGui::IsMouseDragging(ImGuiMouseButton_Right, 4.0f)) {
    if (m_hovered_link_id != 0) {
      remove_link(m_hovered_link_id);
    } else {
      m_context_menu_requested = true;
      m_context_canvas_pos = screen_to_canvas(mouse_pos, origin);
    }
  }

  // Left-click interactions: Wire cutting, Pin drag, Node drag, or Marquee select
  if (canvas_hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !m_is_panning) {
    if ((io.KeyCtrl || io.KeySuper || io.KeyAlt) && m_hovered_link_id != 0) {
      remove_link(m_hovered_link_id);
    } else if (io.KeyCtrl || io.KeySuper) {
      m_is_cutting = true;
      m_cut_prev_pos = mouse_pos;
    } else if (hovered_pin_id != 0) {
      m_dragging_pin_id = hovered_pin_id;
    } else {
      std::uint64_t hit_node_id = 0;
      for (auto it = m_nodes.rbegin(); it != m_nodes.rend(); ++it) {
        const ImVec2 n_min = canvas_to_screen(it->position, origin);
        const ImVec2 n_max = canvas_to_screen(
          ImVec2{it->position.x + it->size.x, it->position.y + it->size.y}, origin);
        if (mouse_pos.x >= n_min.x && mouse_pos.x <= n_max.x &&
            mouse_pos.y >= n_min.y && mouse_pos.y <= n_max.y) {
          hit_node_id = it->id;
          break;
        }
      }

      if (hit_node_id != 0) {
        bool already_selected = false;
        for (const Node& n : m_nodes) {
          if (n.id == hit_node_id) {
            already_selected = n.selected;
            break;
          }
        }
        if (!io.KeyShift && !already_selected) {
          clear_selection();
        }
        for (Node& n : m_nodes) {
          if (n.id == hit_node_id) {
            n.selected = io.KeyShift ? !n.selected : true;
            break;
          }
        }
        m_is_dragging_nodes = true;
      } else {
        if (!io.KeyShift) {
          clear_selection();
        }
        m_is_marquee = true;
        m_marquee_start = mouse_pos;
      }
    }
  }

  if (m_is_cutting) {
    if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
      cut_links_crossing_segment(m_cut_prev_pos, mouse_pos);
      draw_list->AddLine(m_cut_prev_pos, mouse_pos, IM_COL32(235, 80, 80, 255), 2.5f);
      m_cut_prev_pos = mouse_pos;
    } else {
      m_is_cutting = false;
    }
  }

  if (m_is_dragging_nodes) {
    if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
      for (Node& n : m_nodes) {
        if (n.selected) {
          n.position.x += io.MouseDelta.x / m_zoom;
          n.position.y += io.MouseDelta.y / m_zoom;
        }
      }
    } else {
      m_is_dragging_nodes = false;
    }
  }

  if (m_is_marquee) {
    const ImVec2 r_min{std::min(m_marquee_start.x, mouse_pos.x), std::min(m_marquee_start.y, mouse_pos.y)};
    const ImVec2 r_max{std::max(m_marquee_start.x, mouse_pos.x), std::max(m_marquee_start.y, mouse_pos.y)};
    draw_list->AddRectFilled(r_min, r_max, IM_COL32(58, 130, 246, 45), 2.0f);
    draw_list->AddRect(r_min, r_max, IM_COL32(58, 130, 246, 200), 2.0f);

    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
      for (Node& n : m_nodes) {
        const ImVec2 n_min = canvas_to_screen(n.position, origin);
        const ImVec2 n_max = canvas_to_screen(
          ImVec2{n.position.x + n.size.x, n.position.y + n.size.y}, origin);
        if (n_min.x <= r_max.x && n_max.x >= r_min.x &&
            n_min.y <= r_max.y && n_max.y >= r_min.y) {
          n.selected = true;
        }
      }
      m_is_marquee = false;
    }
  }

  if (m_dragging_pin_id != 0) {
    if (const Pin* drag_pin = find_pin(m_dragging_pin_id)) {
      const ImVec2 p0 = drag_pin->screen_pos;
      const ImVec2 p3 = mouse_pos;
      const float sign = (drag_pin->kind == PinKind::Output) ? 1.0f : -1.0f;
      const float tang = std::max(40.0f * m_zoom, std::abs(p3.x - p0.x) * 0.45f);
      draw_list->AddBezierCubic(
        p0,
        ImVec2{p0.x + sign * tang, p0.y},
        ImVec2{p3.x - sign * tang, p3.y},
        p3,
        get_pin_color(drag_pin->type),
        2.5f * std::max(m_zoom, 0.5f));
    }

    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
      if (hovered_pin_id != 0 && hovered_pin_id != m_dragging_pin_id) {
        add_link(m_dragging_pin_id, hovered_pin_id);
      }
      m_dragging_pin_id = 0;
    }
  }

  if (canvas_focused && (ImGui::IsKeyPressed(ImGuiKey_Delete) || ImGui::IsKeyPressed(ImGuiKey_Backspace))) {
    delete_selected_nodes();
  }
  if (canvas_focused && ImGui::IsKeyPressed(ImGuiKey_F)) {
    frame_all(canvas_size);
  }

  // Draw existing cubic bezier links
  for (const Link& link : m_links) {
    const Pin* p_start = find_pin(link.start_pin_id);
    const Pin* p_end = find_pin(link.end_pin_id);
    if (p_start == nullptr || p_end == nullptr) continue;

    const float tang = std::max(40.0f * m_zoom, std::abs(p_end->screen_pos.x - p_start->screen_pos.x) * 0.45f);
    const ImVec2 cp1{p_start->screen_pos.x + tang, p_start->screen_pos.y};
    const ImVec2 cp2{p_end->screen_pos.x - tang, p_end->screen_pos.y};
    const bool hovered = (link.id == m_hovered_link_id);
    const ImU32 wire_col = hovered ? IM_COL32(255, 225, 110, 255) : get_pin_color(link.type);
    const float thickness = (hovered ? 3.5f : 2.2f) * std::max(m_zoom, 0.5f);

    draw_list->AddBezierCubic(p_start->screen_pos, cp1, cp2, p_end->screen_pos, wire_col, thickness);
  }

  // Draw Nodes & Pins
  const float rounding = 5.0f * m_zoom;
  for (const Node& node : m_nodes) {
    const ImVec2 n_min = canvas_to_screen(node.position, origin);
    const ImVec2 n_max = canvas_to_screen(
      ImVec2{node.position.x + node.size.x, node.position.y + node.size.y}, origin);
    const float hdr_h = k_header_height * m_zoom;

    // Card body & header
    draw_list->AddRectFilled(n_min, n_max, IM_COL32(26, 26, 29, 242), rounding);
    draw_list->AddRectFilled(
      n_min,
      ImVec2{n_max.x, n_min.y + hdr_h},
      node.header_color,
      rounding,
      ImDrawFlags_RoundCornersTop);

    const ImU32 border_col = node.selected
      ? IM_COL32(58, 130, 246, 255)
      : IM_COL32(55, 55, 62, 255);
    draw_list->AddRect(n_min, n_max, border_col, rounding, 0, node.selected ? 2.0f : 1.0f);

    if (m_zoom >= 0.45f) {
      draw_list->AddText(
        ImVec2{n_min.x + 10.0f * m_zoom, n_min.y + 5.0f * m_zoom},
        IM_COL32(235, 238, 245, 255),
        node.title.c_str());
    }

    auto draw_pin_socket = [&](const Pin& pin, bool is_output) {
      const ImU32 col = get_pin_color(pin.type);
      const float r = k_pin_radius * m_zoom;
      if (pin.id == hovered_pin_id) {
        draw_list->AddCircle(pin.screen_pos, r + 3.0f, col, 16, 1.5f);
      }
      draw_list->AddCircleFilled(pin.screen_pos, r, col, 16);

      if (m_zoom >= 0.45f) {
        const ImVec2 text_sz = ImGui::CalcTextSize(pin.name.c_str());
        const float text_x = is_output
          ? (pin.screen_pos.x - text_sz.x - 10.0f * m_zoom)
          : (pin.screen_pos.x + 10.0f * m_zoom);
        draw_list->AddText(
          ImVec2{text_x, pin.screen_pos.y - text_sz.y * 0.5f},
          IM_COL32(205, 208, 215, 255),
          pin.name.c_str());
      }
    };

    for (const Pin& p : node.inputs) {
      draw_pin_socket(p, false);
    }
    for (const Pin& p : node.outputs) {
      draw_pin_socket(p, true);
    }
  }

  draw_list->PopClipRect();
}

} // namespace KanVerse::UI::Graph
