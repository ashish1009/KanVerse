/**
 * @file ImGuiLayer.mm
 * @brief Objective-C++ implementation of KanVerse::UI::ImGuiLayer.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Events/ApplicationEvent.hpp>
#include <KanVerse/Core/Events/KeyEvent.hpp>
#include <KanVerse/Core/Events/MouseEvent.hpp>
#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/UI/ImGuiLayer.hpp>

#include <imgui.h>
#include <imgui_impl_metal.h>

#import <Cocoa/Cocoa.h>
#import <Metal/Metal.h>

#include <cstdlib>
#include <filesystem>
#include <string>

namespace KanVerse::UI {

namespace {

[[nodiscard]] ImGuiKey mac_key_code_to_imgui_key(int mac_key_code) noexcept {
  switch (mac_key_code) {
    case 0x00: return ImGuiKey_A;
    case 0x01: return ImGuiKey_S;
    case 0x02: return ImGuiKey_D;
    case 0x03: return ImGuiKey_F;
    case 0x04: return ImGuiKey_H;
    case 0x05: return ImGuiKey_G;
    case 0x06: return ImGuiKey_Z;
    case 0x07: return ImGuiKey_X;
    case 0x08: return ImGuiKey_C;
    case 0x09: return ImGuiKey_V;
    case 0x0B: return ImGuiKey_B;
    case 0x0C: return ImGuiKey_Q;
    case 0x0D: return ImGuiKey_W;
    case 0x0E: return ImGuiKey_E;
    case 0x0F: return ImGuiKey_R;
    case 0x10: return ImGuiKey_Y;
    case 0x11: return ImGuiKey_T;
    case 0x12: return ImGuiKey_1;
    case 0x13: return ImGuiKey_2;
    case 0x14: return ImGuiKey_3;
    case 0x15: return ImGuiKey_4;
    case 0x16: return ImGuiKey_6;
    case 0x17: return ImGuiKey_5;
    case 0x18: return ImGuiKey_Equal;
    case 0x19: return ImGuiKey_9;
    case 0x1A: return ImGuiKey_7;
    case 0x1B: return ImGuiKey_Minus;
    case 0x1C: return ImGuiKey_8;
    case 0x1D: return ImGuiKey_0;
    case 0x1E: return ImGuiKey_RightBracket;
    case 0x1F: return ImGuiKey_O;
    case 0x20: return ImGuiKey_U;
    case 0x21: return ImGuiKey_LeftBracket;
    case 0x22: return ImGuiKey_I;
    case 0x23: return ImGuiKey_P;
    case 0x24: return ImGuiKey_Enter;
    case 0x25: return ImGuiKey_L;
    case 0x26: return ImGuiKey_J;
    case 0x27: return ImGuiKey_Apostrophe;
    case 0x28: return ImGuiKey_K;
    case 0x29: return ImGuiKey_Semicolon;
    case 0x2A: return ImGuiKey_Backslash;
    case 0x2B: return ImGuiKey_Comma;
    case 0x2C: return ImGuiKey_Slash;
    case 0x2D: return ImGuiKey_N;
    case 0x2E: return ImGuiKey_M;
    case 0x2F: return ImGuiKey_Period;
    case 0x30: return ImGuiKey_Tab;
    case 0x31: return ImGuiKey_Space;
    case 0x32: return ImGuiKey_GraveAccent;
    case 0x33: return ImGuiKey_Backspace;
    case 0x35: return ImGuiKey_Escape;
    case 0x36: return ImGuiKey_RightSuper;
    case 0x37: return ImGuiKey_LeftSuper;
    case 0x38: return ImGuiKey_LeftShift;
    case 0x39: return ImGuiKey_CapsLock;
    case 0x3A: return ImGuiKey_LeftAlt;
    case 0x3B: return ImGuiKey_LeftCtrl;
    case 0x3C: return ImGuiKey_RightShift;
    case 0x3D: return ImGuiKey_RightAlt;
    case 0x3E: return ImGuiKey_RightCtrl;
    case 0x75: return ImGuiKey_Delete;
    case 0x7B: return ImGuiKey_LeftArrow;
    case 0x7C: return ImGuiKey_RightArrow;
    case 0x7D: return ImGuiKey_DownArrow;
    case 0x7E: return ImGuiKey_UpArrow;
    default:   return ImGuiKey_None;
  }
}

} // namespace

struct ImGuiLayer::Impl {
  NSWindow* window{nil};
  id<MTLDevice> device{nil};
  std::string ini_path{};
  bool initialized{false};
};

ImGuiLayer::ImGuiLayer(void* native_window_handle, void* native_metal_device) noexcept
  : Layer("ImGuiLayer")
  , m_impl(std::make_unique<Impl>()) {
  @autoreleasepool {
    m_impl->window = (__bridge NSWindow*)native_window_handle;
    m_impl->device = (__bridge id<MTLDevice>)native_metal_device;
  }
}

ImGuiLayer::~ImGuiLayer() = default;

void ImGuiLayer::on_attach() {
  if (!m_impl || m_impl->device == nil) {
    KV_LOG_ERROR("ImGuiLayer::on_attach failed: Metal device is null.");
    return;
  }

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();

  ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
  io.BackendFlags |= ImGuiBackendFlags_HasMouseCursors;

  namespace fs = std::filesystem;
  fs::path ini_file = fs::path("Config/editor_layout.ini");
  if (const char* home = std::getenv("HOME"); home != nullptr && home[0] != '\0') {
    ini_file = fs::path(home) / "Library/Application Support/KanVerse/editor_layout.ini";
  }
  std::error_code ini_ec;
  if (ini_file.has_parent_path()) {
    fs::create_directories(ini_file.parent_path(), ini_ec);
  }
  m_impl->ini_path = ini_file.string();
  io.IniFilename = m_impl->ini_path.c_str();
  if (fs::exists(ini_file, ini_ec)) {
    ImGui::LoadIniSettingsFromDisk(io.IniFilename);
  }

  ImGui::StyleColorsDark();
  ImGuiStyle& style = ImGui::GetStyle();
  style.WindowRounding = 6.0f;
  style.FrameRounding = 4.0f;

  // Load studio typography from Assets/Fonts/ if available.
  const fs::path candidate_dirs[] = {
    fs::path("Assets/Fonts"),
    fs::path("Source/KanVerse_Kreator/Assets/Fonts")
  };
  for (const fs::path& dir : candidate_dirs) {
    const fs::path regular_font = dir / "Opensans/Regular.ttf";
    if (fs::exists(regular_font)) {
      io.Fonts->AddFontFromFileTTF(regular_font.c_str(), 15.0f);
      const fs::path bold_font = dir / "Opensans/Bold.ttf";
      if (fs::exists(bold_font)) {
        io.Fonts->AddFontFromFileTTF(bold_font.c_str(), 15.0f);
      }
      const fs::path mono_font = dir / "HfMonorita/Regular.ttf";
      if (fs::exists(mono_font)) {
        io.Fonts->AddFontFromFileTTF(mono_font.c_str(), 14.0f);
      }
      const fs::path header_font = dir / "Headers/Header.ttf";
      if (fs::exists(header_font)) {
        io.Fonts->AddFontFromFileTTF(header_font.c_str(), 22.0f);
      }
      KV_LOG_INFO("Loaded fonts from {}", dir.string());
      break;
    }
  }

  @autoreleasepool {
    ImGui_ImplMetal_Init(m_impl->device);
    m_impl->initialized = true;

    const float scale = (m_impl->window != nil)
      ? static_cast<float>([m_impl->window backingScaleFactor])
      : 1.0f;
    io.DisplayFramebufferScale = ImVec2(scale, scale);

    KV_LOG_INFO("ImGuiLayer attached. Dear ImGui initialized with Metal backend.");
    KV_LOG_INFO("ImGui Docking enabled. Backing Scale Factor: {:.1f}x ({})",
                scale,
                (scale >= 2.0f) ? "Retina" : "Standard");
  }
}

void ImGuiLayer::on_detach() {
  if (!m_impl || !m_impl->initialized) {
    return;
  }

  @autoreleasepool {
    if (ImGui::GetCurrentContext() != nullptr && ImGui::GetIO().IniFilename != nullptr) {
      ImGui::SaveIniSettingsToDisk(ImGui::GetIO().IniFilename);
    }
    ImGui_ImplMetal_Shutdown();
    ImGui::DestroyContext();
    m_impl->initialized = false;
  }
  KV_LOG_INFO("ImGuiLayer detached and shut down cleanly.");
}

void ImGuiLayer::on_event(KanVerse::Core::Events::Event& event) {
  if (!m_impl || !m_impl->initialized) {
    return;
  }

  ImGuiIO& io = ImGui::GetIO();
  KanVerse::Core::Events::EventDispatcher dispatcher(event);

  dispatcher.dispatch<KanVerse::Core::Events::MouseMovedEvent>(
    [this, &io](KanVerse::Core::Events::MouseMovedEvent& e) {
      float flipped_y = e.get_y();
      @autoreleasepool {
        if (m_impl->window != nil && m_impl->window.contentView != nil) {
          const CGFloat height = m_impl->window.contentView.bounds.size.height;
          flipped_y = static_cast<float>(height) - e.get_y();
        }
      }
      io.AddMousePosEvent(e.get_x(), flipped_y);
      return m_block_events && io.WantCaptureMouse;
    });

  dispatcher.dispatch<KanVerse::Core::Events::MouseButtonPressedEvent>(
    [this, &io](KanVerse::Core::Events::MouseButtonPressedEvent& e) {
      const int button = e.get_mouse_button();
      if (button >= 0 && button < ImGuiMouseButton_COUNT) {
        io.AddMouseButtonEvent(button, true);
      }
      return m_block_events && io.WantCaptureMouse;
    });

  dispatcher.dispatch<KanVerse::Core::Events::MouseButtonReleasedEvent>(
    [this, &io](KanVerse::Core::Events::MouseButtonReleasedEvent& e) {
      const int button = e.get_mouse_button();
      if (button >= 0 && button < ImGuiMouseButton_COUNT) {
        io.AddMouseButtonEvent(button, false);
      }
      return m_block_events && io.WantCaptureMouse;
    });

  dispatcher.dispatch<KanVerse::Core::Events::MouseScrolledEvent>(
    [this, &io](KanVerse::Core::Events::MouseScrolledEvent& e) {
      io.AddMouseWheelEvent(e.get_x_offset(), e.get_y_offset());
      return m_block_events && io.WantCaptureMouse;
    });

  dispatcher.dispatch<KanVerse::Core::Events::KeyPressedEvent>(
    [this, &io](KanVerse::Core::Events::KeyPressedEvent& e) {
      const ImGuiKey key = mac_key_code_to_imgui_key(e.get_key_code());
      if (key != ImGuiKey_None) {
        io.AddKeyEvent(key, true);
      }
      return m_block_events && io.WantCaptureKeyboard;
    });

  dispatcher.dispatch<KanVerse::Core::Events::KeyReleasedEvent>(
    [this, &io](KanVerse::Core::Events::KeyReleasedEvent& e) {
      const ImGuiKey key = mac_key_code_to_imgui_key(e.get_key_code());
      if (key != ImGuiKey_None) {
        io.AddKeyEvent(key, false);
      }
      return m_block_events && io.WantCaptureKeyboard;
    });

  dispatcher.dispatch<KanVerse::Core::Events::KeyTypedEvent>(
    [this, &io](KanVerse::Core::Events::KeyTypedEvent& e) {
      const int codepoint = e.get_key_code();
      if (codepoint > 0) {
        io.AddInputCharacter(static_cast<unsigned int>(codepoint));
      }
      return m_block_events && io.WantCaptureKeyboard;
    });
}

void ImGuiLayer::begin(float delta_seconds,
                       void* native_render_pass_descriptor) noexcept {
  if (!m_impl || !m_impl->initialized || native_render_pass_descriptor == nullptr) {
    return;
  }

  ImGuiIO& io = ImGui::GetIO();
  io.DeltaTime = (delta_seconds > 0.0f) ? delta_seconds : (1.0f / 60.0f);

  @autoreleasepool {
    if (m_impl->window != nil && m_impl->window.contentView != nil) {
      const NSRect bounds = m_impl->window.contentView.bounds;
      const float scale = static_cast<float>([m_impl->window backingScaleFactor]);
      io.DisplaySize = ImVec2(
        static_cast<float>(bounds.size.width),
        static_cast<float>(bounds.size.height));
      io.DisplayFramebufferScale = ImVec2(scale, scale);
    }

    MTLRenderPassDescriptor* rpd =
      (__bridge MTLRenderPassDescriptor*)native_render_pass_descriptor;
    ImGui_ImplMetal_NewFrame(rpd);
    ImGui::NewFrame();
  }
}

void ImGuiLayer::end(void* native_encoder,
                     void* native_command_buffer) noexcept {
  if (!m_impl || !m_impl->initialized ||
      native_encoder == nullptr ||
      native_command_buffer == nullptr) {
    return;
  }

  @autoreleasepool {
    ImGui::Render();
    id<MTLCommandBuffer> cmd = (__bridge id<MTLCommandBuffer>)native_command_buffer;
    id<MTLRenderCommandEncoder> encoder =
      (__bridge id<MTLRenderCommandEncoder>)native_encoder;
    ImGui_ImplMetal_RenderDrawData(ImGui::GetDrawData(), cmd, encoder);
  }
}

} // namespace KanVerse::UI
