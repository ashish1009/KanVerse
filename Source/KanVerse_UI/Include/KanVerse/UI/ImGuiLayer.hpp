/**
 * @file ImGuiLayer.hpp
 * @brief Dear ImGui (Docking) Metal + Cocoa integration layer for KanVerse_UI.
 *
 * Defines KanVerse::UI::ImGuiLayer inheriting from KanVerse::Core::Layer,
 * managing ImGui context creation, Retina HiDPI scaling, Metal backend
 * frame delimiters, and Core Event -> ImGuiIO input forwarding.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Events/Event.hpp>
#include <KanVerse/Core/Layer.hpp>

#include <memory>

namespace KanVerse::UI {

/**
 * @class ImGuiLayer
 * @brief Overlay layer driving Dear ImGui rendering and input capture on Metal/Cocoa.
 */
class ImGuiLayer final : public KanVerse::Core::Layer {
public:
  /**
   * @brief Constructs ImGuiLayer bound to native Cocoa window and Metal device handles.
   *
   * @param native_window_handle Opaque NSWindow* pointer from IWindow::get_native_handle().
   * @param native_metal_device Opaque id<MTLDevice> pointer from MetalDevice::get_native_device().
   */
  ImGuiLayer(void* native_window_handle, void* native_metal_device) noexcept;

  /**
   * @brief Default destructor.
   */
  ~ImGuiLayer() override;

  /**
   * @brief Initializes Dear ImGui context, Docking flags, dark theme, and Metal backend.
   */
  void on_attach() override;

  /**
   * @brief Shuts down ImGui Metal backend and destroys the ImGui context.
   */
  void on_detach() override;

  /**
   * @brief Forwards mouse, scroll, key, and text events to ImGuiIO and gates consumption.
   *
   * @param event Stack-allocated Event reference.
   */
  void on_event(KanVerse::Core::Events::Event& event) override;

  /**
   * @brief Begins a new Dear ImGui frame targeting the active Metal render pass.
   *
   * @param delta_seconds Frame delta time in seconds.
   * @param native_render_pass_descriptor Opaque MTLRenderPassDescriptor* pointer.
   */
  void begin(float delta_seconds, void* native_render_pass_descriptor) noexcept;

  /**
   * @brief Finalizes ImGui draw lists and encodes them into the Metal render encoder.
   *
   * @param native_encoder Opaque id<MTLRenderCommandEncoder> pointer.
   * @param native_command_buffer Opaque id<MTLCommandBuffer> pointer.
   */
  void end(void* native_encoder, void* native_command_buffer) noexcept;

  /**
   * @brief Controls whether ImGui marks captured mouse/keyboard events as handled.
   *
   * @param block true to consume captured events, false to let lower layers receive them.
   */
  void block_events(bool block) noexcept {
    m_block_events = block;
  }

private:
  struct Impl;
  std::unique_ptr<Impl> m_impl;
  bool m_block_events{true};
};

} // namespace KanVerse::UI
