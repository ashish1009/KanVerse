/**
 * @file KreatorApp.mm
 * @brief Objective-C++ implementation of KanVerse::Kreator::KreatorApp.
 *
 * Bootstraps NSApplication without Storyboard or XIB resources, wires
 * MacWindow events into Application::on_event(), and pushes KreatorLayer.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#import <Cocoa/Cocoa.h>

#include <KanVerse/Core/Assert.hpp>
#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Core/Version.hpp>
#include <KanVerse/Kreator/KreatorApp.hpp>
#include <KanVerse/Kreator/KreatorLayer.hpp>
#include <KanVerse/Platform/Mac/MacWindow.hpp>
#include <KanVerse/Platform/Window.hpp>
#include <KanVerse/UI/ImGuiLayer.hpp>

#include "UI/EditorState.hpp"

#include <cstdint>
#include <memory>

/**
 * @class KanVerseAppDelegate
 * @brief Cocoa NSApplicationDelegate managing the programmatic app menu and window.
 */
@interface KanVerseAppDelegate : NSObject <NSApplicationDelegate> {
@private
  /// RAII-owned primary viewport window instance.
  std::unique_ptr<KanVerse::Platform::IWindow> m_window;
}

/**
 * @brief Initializes the main menu and primary viewport window.
 *
 * @param title UTF-8 window title string.
 * @param width Initial logical window width in points.
 * @param height Initial logical window height in points.
 */
- (void)initializeViewportWithTitle:(const char*)title
                              width:(std::uint32_t)width
                             height:(std::uint32_t)height;

/**
 * @brief Returns a non-owning pointer to the primary viewport window.
 *
 * @return Non-owning IWindow* managed by the application delegate.
 */
- (KanVerse::Platform::IWindow*)mainWindow;

@end

@implementation KanVerseAppDelegate

- (KanVerse::Platform::IWindow*)mainWindow {
  return m_window.get();
}

/**
 * @brief Constructs and assigns the programmatic Cocoa main menu bar.
 */
- (void)setupMainMenu {
  NSMenu* mainMenu = [[NSMenu alloc] init];
  NSMenuItem* appMenuItem = [[NSMenuItem alloc] init];
  NSMenu* appMenu = [[NSMenu alloc] init];

  NSMenuItem* quitMenuItem = [[NSMenuItem alloc] initWithTitle:@"Quit KanVerse Kreator"
                                                        action:@selector(terminate:)
                                                 keyEquivalent:@"q"];
  [appMenu addItem:quitMenuItem];

  [appMenuItem setSubmenu:appMenu];
  [mainMenu addItem:appMenuItem];
  [NSApp setMainMenu:mainMenu];
}

- (void)initializeViewportWithTitle:(const char*)title
                              width:(std::uint32_t)width
                             height:(std::uint32_t)height {
  if (m_window != nullptr) {
    return;
  }

  [self setupMainMenu];

  KV_LOG_INFO("Starting {} v{}",
        KanVerse::Core::get_engine_name(),
        KanVerse::Core::get_version_string());

  m_window = std::make_unique<KanVerse::Platform::MacWindow>(
    title != nullptr ? title : "KanVerse Kreator",
    width,
    height);

  if (@available(macOS 14.0, *)) {
    [NSApp activate];
  } else {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    [NSApp activateIgnoringOtherApps:YES];
#pragma clang diagnostic pop
  }
}

- (void)applicationDidFinishLaunching:(NSNotification*)notification {
  (void)notification;
  [self initializeViewportWithTitle:"KanVerse Kreator" width:1280 height:720];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender {
  (void)sender;
  return YES;
}

- (void)applicationWillTerminate:(NSNotification*)notification {
  (void)notification;
  m_window.reset();
}

@end

namespace KanVerse::Kreator {

/**
 * @struct KreatorApp::Impl
 * @brief Internal Objective-C++ Cocoa delegate and window references.
 */
struct KreatorApp::Impl {
  /// Strong ARC-managed Cocoa application delegate owning MacWindow.
  KanVerseAppDelegate* app_delegate{nil};

  /// Non-owning pointer to the active MacWindow managed by app_delegate.
  KanVerse::Platform::IWindow* window{nullptr};
};

KreatorApp::KreatorApp(const KanVerse::Core::ApplicationSpecification& spec)
  : Application(spec)
  , m_impl(std::make_unique<Impl>()) {
  NSApplication* ns_app = [NSApplication sharedApplication];
  [ns_app setActivationPolicy:NSApplicationActivationPolicyRegular];

  m_impl->app_delegate = [[KanVerseAppDelegate alloc] init];
  [ns_app setDelegate:m_impl->app_delegate];
  [ns_app finishLaunching];
  [m_impl->app_delegate initializeViewportWithTitle:spec.name.c_str()
                                              width:spec.window_width
                                             height:spec.window_height];

  m_impl->window = [m_impl->app_delegate mainWindow];
  KV_CORE_ASSERT(m_impl->window != nullptr, "Failed to initialize MacWindow!");

  EditorWindowState win_state{};
  if (EditorState::load(win_state)) {
    m_impl->window->set_size(win_state.window_width, win_state.window_height);
    m_impl->window->set_position(win_state.window_x, win_state.window_y);
    if (win_state.maximized) {
      m_impl->window->set_maximized(true);
    }
  }

  m_impl->window->set_event_callback([this](KanVerse::Core::Events::Event& event) {
    on_event(event);
  });

  auto* kreator_layer = new KreatorLayer(m_impl->window->get_native_handle());
  auto* imgui_layer = new KanVerse::UI::ImGuiLayer(
    m_impl->window->get_native_handle(),
    kreator_layer->get_native_metal_device());
  kreator_layer->set_imgui_layer(imgui_layer);
  kreator_layer->set_window(m_impl->window);

  push_overlay(imgui_layer);
  push_layer(kreator_layer);
}

KreatorApp::~KreatorApp() = default;

void KreatorApp::on_poll_events() {
  if (!m_impl || m_impl->window == nullptr) {
    close();
    return;
  }

  m_impl->window->poll_events();
  if (m_impl->window->should_close()) {
    close();
  }
}

void KreatorApp::on_shutdown() {
  if (m_impl) {
    if (m_impl->window != nullptr) {
      const auto [wx, wy] = m_impl->window->get_position();
      const auto [ww, wh] = m_impl->window->get_size();
      EditorState::save(EditorWindowState{
        wx,
        wy,
        ww,
        wh,
        m_impl->window->is_maximized()
      });
    }
    m_impl->window = nullptr;
    m_impl->app_delegate = nil;
  }
}

} // namespace KanVerse::Kreator
