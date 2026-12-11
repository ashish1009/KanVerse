/**
 * @file IconAtlas.mm
 * @brief Objective-C++ / ImGui vector implementation of KanVerse::UI::IconAtlas.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Renderer/Metal/MetalTexture.hpp>
#include <KanVerse/UI/IconAtlas.hpp>

#include <imgui.h>

#include <cmath>
#include <filesystem>
#include <memory>

namespace KanVerse::UI {

namespace {

std::shared_ptr<Renderer::Texture2D> g_logo_texture;

void draw_vector_glyph(ImDrawList* draw_list,
                       IconType type,
                       const ImVec2& center,
                       float r,
                       ImU32 col) {
  switch (type) {
    case IconType::Play: {
      draw_list->AddTriangleFilled(
        ImVec2(center.x - r * 0.45f, center.y - r * 0.65f),
        ImVec2(center.x - r * 0.45f, center.y + r * 0.65f),
        ImVec2(center.x + r * 0.65f, center.y),
        col);
      break;
    }
    case IconType::Pause: {
      const float w = r * 0.28f;
      const float h = r * 0.65f;
      draw_list->AddRectFilled(
        ImVec2(center.x - r * 0.48f, center.y - h),
        ImVec2(center.x - r * 0.48f + w, center.y + h),
        col);
      draw_list->AddRectFilled(
        ImVec2(center.x + r * 0.48f - w, center.y - h),
        ImVec2(center.x + r * 0.48f, center.y + h),
        col);
      break;
    }
    case IconType::Step: {
      draw_list->AddTriangleFilled(
        ImVec2(center.x - r * 0.55f, center.y - r * 0.55f),
        ImVec2(center.x - r * 0.55f, center.y + r * 0.55f),
        ImVec2(center.x + r * 0.25f, center.y),
        col);
      draw_list->AddRectFilled(
        ImVec2(center.x + r * 0.30f, center.y - r * 0.55f),
        ImVec2(center.x + r * 0.55f, center.y + r * 0.55f),
        col);
      break;
    }
    case IconType::Stop: {
      draw_list->AddRectFilled(
        ImVec2(center.x - r * 0.52f, center.y - r * 0.52f),
        ImVec2(center.x + r * 0.52f, center.y + r * 0.52f),
        col,
        1.5f);
      break;
    }
    case IconType::Folder: {
      draw_list->AddRectFilled(
        ImVec2(center.x - r * 0.70f, center.y - r * 0.55f),
        ImVec2(center.x - r * 0.10f, center.y - r * 0.25f),
        col,
        1.5f);
      draw_list->AddRect(
        ImVec2(center.x - r * 0.70f, center.y - r * 0.35f),
        ImVec2(center.x + r * 0.70f, center.y + r * 0.55f),
        col,
        1.5f,
        0,
        1.5f);
      break;
    }
    case IconType::File: {
      draw_list->AddRect(
        ImVec2(center.x - r * 0.50f, center.y - r * 0.65f),
        ImVec2(center.x + r * 0.50f, center.y + r * 0.65f),
        col,
        1.0f,
        0,
        1.5f);
      draw_list->AddLine(
        ImVec2(center.x - r * 0.28f, center.y - r * 0.15f),
        ImVec2(center.x + r * 0.28f, center.y - r * 0.15f),
        col,
        1.2f);
      draw_list->AddLine(
        ImVec2(center.x - r * 0.28f, center.y + r * 0.20f),
        ImVec2(center.x + r * 0.28f, center.y + r * 0.20f),
        col,
        1.2f);
      break;
    }
    case IconType::Settings: {
      draw_list->AddCircle(center, r * 0.45f, col, 16, 1.8f);
      draw_list->AddCircleFilled(center, r * 0.18f, col, 12);
      break;
    }
    case IconType::Search: {
      const ImVec2 c{center.x - r * 0.15f, center.y - r * 0.15f};
      draw_list->AddCircle(c, r * 0.45f, col, 16, 1.6f);
      draw_list->AddLine(
        ImVec2(c.x + r * 0.32f, c.y + r * 0.32f),
        ImVec2(center.x + r * 0.65f, center.y + r * 0.65f),
        col,
        1.8f);
      break;
    }
    case IconType::Layout: {
      draw_list->AddRect(
        ImVec2(center.x - r * 0.65f, center.y - r * 0.55f),
        ImVec2(center.x + r * 0.65f, center.y + r * 0.55f),
        col,
        1.0f,
        0,
        1.4f);
      draw_list->AddLine(
        ImVec2(center.x - r * 0.20f, center.y - r * 0.55f),
        ImVec2(center.x - r * 0.20f, center.y + r * 0.55f),
        col,
        1.2f);
      draw_list->AddLine(
        ImVec2(center.x - r * 0.20f, center.y + r * 0.10f),
        ImVec2(center.x + r * 0.65f, center.y + r * 0.10f),
        col,
        1.2f);
      break;
    }
  }
}

} // namespace

void IconAtlas::init(Renderer::Metal::MetalDevice& device) {
  if (g_logo_texture != nullptr) {
    return;
  }

  namespace fs = std::filesystem;
  const fs::path candidates[] = {
    fs::path("Assets/Logo/IKan.png"),
    fs::path("Source/KanVerse_Kreator/Assets/Logo/IKan.png")
  };

  for (const fs::path& candidate : candidates) {
    if (fs::exists(candidate)) {
      g_logo_texture = Renderer::Texture2D::load_from_file(device, candidate.string());
      break;
    }
  }
}

void IconAtlas::shutdown() noexcept {
  g_logo_texture.reset();
}

void* IconAtlas::get_logo_texture_id() noexcept {
  return g_logo_texture ? g_logo_texture->get_native_texture() : nullptr;
}

bool IconAtlas::icon_button(const char* id,
                            IconType type,
                            float size,
                            std::uint32_t tint_abgr,
                            const char* tooltip) {
  const ImVec2 btn_size{size + 10.0f, size + 10.0f};
  const bool clicked = ImGui::InvisibleButton(id, btn_size);
  const bool hovered = ImGui::IsItemHovered();
  const bool active = ImGui::IsItemActive();

  ImDrawList* draw_list = ImGui::GetWindowDrawList();
  const ImVec2 min_pt = ImGui::GetItemRectMin();
  const ImVec2 max_pt = ImGui::GetItemRectMax();

  if (active) {
    draw_list->AddRectFilled(min_pt, max_pt, IM_COL32(58, 130, 246, 200), 3.0f);
  } else if (hovered) {
    draw_list->AddRectFilled(min_pt, max_pt, IM_COL32(54, 54, 60, 255), 3.0f);
  } else {
    draw_list->AddRectFilled(min_pt, max_pt, IM_COL32(36, 36, 40, 255), 3.0f);
  }

  const ImVec2 center{
    (min_pt.x + max_pt.x) * 0.5f,
    (min_pt.y + max_pt.y) * 0.5f
  };
  draw_vector_glyph(draw_list, type, center, size * 0.5f, static_cast<ImU32>(tint_abgr));

  if (hovered && tooltip != nullptr) {
    ImGui::SetTooltip("%s", tooltip);
  }

  return clicked;
}

} // namespace KanVerse::UI
