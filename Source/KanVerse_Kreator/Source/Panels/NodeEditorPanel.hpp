/**
 * @file NodeEditorPanel.hpp
 * @brief Dockable `Node Editor` panel hosting KanVerse::UI::Graph::NodeCanvas.
 *
 * Defines KanVerse::Kreator::NodeEditorPanel with a compact top toolbar,
 * starter shader/material graph, and right-click node spawning menu.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/UI/Graph/NodeCanvas.hpp>

#include <imgui.h>

namespace KanVerse::Kreator {

/**
 * @class NodeEditorPanel
 * @brief Dockable visual node graph editor panel for shaders and logic.
 */
class NodeEditorPanel final {
public:
  /**
   * @brief Constructs the panel and populates a starter Texture/Tint -> PBR graph.
   */
  NodeEditorPanel();

  /**
   * @brief Renders the dockable `Node Editor` window, toolbar, and context menu.
   */
  void on_imgui_render();

  /**
   * @brief Shows or hides the Node Editor panel.
   */
  void set_open(bool open) noexcept { m_is_open = open; }

  /**
   * @brief Queries whether the Node Editor panel is currently open.
   */
  [[nodiscard]] bool is_open() const noexcept { return m_is_open; }

private:
  void spawn_sample_node(int type_index, const ImVec2& canvas_pos);

  KanVerse::UI::Graph::NodeCanvas m_canvas;
  ImVec2 m_last_canvas_size{800.0f, 400.0f};
  ImVec2 m_context_spawn_pos{120.0f, 120.0f};
  bool m_is_open{true};
};

} // namespace KanVerse::Kreator
