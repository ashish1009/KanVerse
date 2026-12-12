/**
 * @file MacWindow.mm
 * @brief Objective-C++ implementation of KanVerse::Platform::MacWindow.
 *
 * Bridges C++23 window lifecycle calls and native AppKit NSWindow/NSView
 * callbacks to stack-allocated KanVerse::Core::Events instances under
 * Automatic Reference Counting (-fobjc-arc).
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Events/ApplicationEvent.hpp>
#include <KanVerse/Core/Events/KeyEvent.hpp>
#include <KanVerse/Core/Events/MouseEvent.hpp>
#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Platform/Mac/MacWindow.hpp>

#import <AppKit/AppKit.h>
#import <Foundation/Foundation.h>

#include <algorithm>

namespace KanVerse::Platform {

/**
 * @struct MacWindowState
 * @brief Internal Objective-C++ state shared with Cocoa view and delegate responders.
 */
struct MacWindowState {
  /// Strong ARC-managed reference to the native Cocoa window.
  NSWindow* window{nil};

  /// Strong ARC-managed reference to the window event delegate.
  id delegate{nil};

  /// Registered event callback invoked for window and input events.
  IWindow::EventCallbackFn event_callback{};

  /// Tracks whether the OS cursor is currently visible.
  bool cursor_visible{true};

  /// Flag set to true when the window receives a close request or notification.
  bool should_close{false};

  /**
   * @brief Dispatches a stack-allocated Event if an event callback is bound.
   *
   * @param event Stack-allocated Event reference.
   */
  void dispatch(KanVerse::Core::Events::Event& event) const {
    if (event_callback) {
      event_callback(event);
    }
  }
};

} // namespace KanVerse::Platform

/**
 * @class KanVerseView
 * @brief Custom NSView intercepting keyboard, mouse, and scroll events.
 */
@interface KanVerseView : NSView {
@private
  /// Tracking area enabling mouseMoved: callbacks without button hold.
  NSTrackingArea* m_tracking_area;
}

/// Non-owning pointer to the owning MacWindowState.
@property (nonatomic, assign) KanVerse::Platform::MacWindowState* windowState;

@end

@implementation KanVerseView

- (BOOL)acceptsFirstResponder {
  return YES;
}

- (void)updateTrackingAreas {
  [super updateTrackingAreas];

  if (m_tracking_area != nil) {
    [self removeTrackingArea:m_tracking_area];
    m_tracking_area = nil;
  }

  constexpr NSTrackingAreaOptions options =
    NSTrackingMouseMoved |
    NSTrackingActiveInKeyWindow |
    NSTrackingInVisibleRect;

  m_tracking_area = [[NSTrackingArea alloc] initWithRect:NSZeroRect
                                                 options:options
                                                   owner:self
                                                userInfo:nil];
  [self addTrackingArea:m_tracking_area];
}

- (BOOL)performKeyEquivalent:(NSEvent*)event {
  if (_windowState == nullptr) {
    return [super performKeyEquivalent:event];
  }

  const NSEventModifierFlags flags = [event modifierFlags];
  if ((flags & NSEventModifierFlagCommand) != 0) {
    const unsigned short key_code = [event keyCode];
    // Preserve standard macOS app shortcuts: Cmd+Q (0x0C), Cmd+H (0x04), Cmd+M (0x2E).
    if (key_code == 0x0C || key_code == 0x04 || key_code == 0x2E) {
      return [super performKeyEquivalent:event];
    }

    const int repeat_count = [event isARepeat] ? 1 : 0;
    KanVerse::Core::Events::KeyPressedEvent pressed_event(
      static_cast<int>(key_code),
      repeat_count);
    _windowState->dispatch(pressed_event);
    return YES;
  }

  return [super performKeyEquivalent:event];
}

- (void)flagsChanged:(NSEvent*)event {
  if (_windowState == nullptr) {
    return;
  }

  const unsigned short key_code = [event keyCode];
  const NSEventModifierFlags flags = [event modifierFlags];

  bool is_down = false;
  switch (key_code) {
    case 0x37: // Left Command
    case 0x36: // Right Command
      is_down = (flags & NSEventModifierFlagCommand) != 0;
      break;
    case 0x38: // Left Shift
    case 0x3C: // Right Shift
      is_down = (flags & NSEventModifierFlagShift) != 0;
      break;
    case 0x3A: // Left Option
    case 0x3D: // Right Option
      is_down = (flags & NSEventModifierFlagOption) != 0;
      break;
    case 0x3B: // Left Control
    case 0x3E: // Right Control
      is_down = (flags & NSEventModifierFlagControl) != 0;
      break;
    case 0x39: // Caps Lock
      is_down = (flags & NSEventModifierFlagCapsLock) != 0;
      break;
    default:
      return;
  }

  if (is_down) {
    KanVerse::Core::Events::KeyPressedEvent pressed_event(static_cast<int>(key_code), 0);
    _windowState->dispatch(pressed_event);
  } else {
    KanVerse::Core::Events::KeyReleasedEvent released_event(static_cast<int>(key_code));
    _windowState->dispatch(released_event);
  }
}

- (void)keyDown:(NSEvent*)event {
  if (_windowState == nullptr) {
    return;
  }

  const int key_code = static_cast<int>([event keyCode]);
  const int repeat_count = [event isARepeat] ? 1 : 0;
  KanVerse::Core::Events::KeyPressedEvent pressed_event(key_code, repeat_count);
  _windowState->dispatch(pressed_event);

  NSString* chars = [event characters];
  if (chars != nil && [chars length] > 0) {
    const unichar ch = [chars characterAtIndex:0];
    KanVerse::Core::Events::KeyTypedEvent typed_event(static_cast<int>(ch));
    _windowState->dispatch(typed_event);
  }
}

- (void)keyUp:(NSEvent*)event {
  if (_windowState == nullptr) {
    return;
  }

  KanVerse::Core::Events::KeyReleasedEvent released_event(
    static_cast<int>([event keyCode]));
  _windowState->dispatch(released_event);
}

- (void)mouseDown:(NSEvent*)event {
  (void)event;
  if (_windowState == nullptr) {
    return;
  }

  KanVerse::Core::Events::MouseButtonPressedEvent pressed_event(0);
  _windowState->dispatch(pressed_event);
}

- (void)mouseUp:(NSEvent*)event {
  (void)event;
  if (_windowState == nullptr) {
    return;
  }

  KanVerse::Core::Events::MouseButtonReleasedEvent released_event(0);
  _windowState->dispatch(released_event);
}

- (void)rightMouseDown:(NSEvent*)event {
  (void)event;
  if (_windowState == nullptr) {
    return;
  }

  KanVerse::Core::Events::MouseButtonPressedEvent pressed_event(1);
  _windowState->dispatch(pressed_event);
}

- (void)rightMouseUp:(NSEvent*)event {
  (void)event;
  if (_windowState == nullptr) {
    return;
  }

  KanVerse::Core::Events::MouseButtonReleasedEvent released_event(1);
  _windowState->dispatch(released_event);
}

- (void)otherMouseDown:(NSEvent*)event {
  if (_windowState == nullptr) {
    return;
  }

  KanVerse::Core::Events::MouseButtonPressedEvent pressed_event(
    static_cast<int>([event buttonNumber]));
  _windowState->dispatch(pressed_event);
}

- (void)otherMouseUp:(NSEvent*)event {
  if (_windowState == nullptr) {
    return;
  }

  KanVerse::Core::Events::MouseButtonReleasedEvent released_event(
    static_cast<int>([event buttonNumber]));
  _windowState->dispatch(released_event);
}

- (void)dispatchMouseMoved:(NSEvent*)event {
  if (_windowState == nullptr) {
    return;
  }

  const NSPoint pt = [self convertPoint:[event locationInWindow] fromView:nil];
  KanVerse::Core::Events::MouseMovedEvent moved_event(
    static_cast<float>(pt.x),
    static_cast<float>(pt.y));
  _windowState->dispatch(moved_event);
}

- (void)mouseMoved:(NSEvent*)event {
  [self dispatchMouseMoved:event];
}

- (void)mouseDragged:(NSEvent*)event {
  [self dispatchMouseMoved:event];
}

- (void)rightMouseDragged:(NSEvent*)event {
  [self dispatchMouseMoved:event];
}

- (void)otherMouseDragged:(NSEvent*)event {
  [self dispatchMouseMoved:event];
}

- (void)scrollWheel:(NSEvent*)event {
  if (_windowState == nullptr) {
    return;
  }

  KanVerse::Core::Events::MouseScrolledEvent scroll_event(
    static_cast<float>([event scrollingDeltaX]),
    static_cast<float>([event scrollingDeltaY]));
  _windowState->dispatch(scroll_event);
}

@end

/**
 * @class KanVerseWindowDelegate
 * @brief Cocoa NSWindowDelegate translating window notifications to Engine events.
 */
@interface KanVerseWindowDelegate : NSObject <NSWindowDelegate>

/// Non-owning pointer to the owning MacWindowState.
@property (nonatomic, assign) KanVerse::Platform::MacWindowState* windowState;

@end

@implementation KanVerseWindowDelegate

- (BOOL)windowShouldClose:(NSWindow*)sender {
  (void)sender;
  if (_windowState != nullptr) {
    _windowState->should_close = true;
  }
  return YES;
}

- (void)windowWillClose:(NSNotification*)notification {
  (void)notification;
  KV_LOG_INFO("MacWindow received close request.");
  if (_windowState != nullptr) {
    _windowState->should_close = true;
    KanVerse::Core::Events::WindowCloseEvent close_event;
    _windowState->dispatch(close_event);
  }
}

- (void)windowDidResize:(NSNotification*)notification {
  NSWindow* window = [notification object];
  if (window == nil || [window contentView] == nil || _windowState == nullptr) {
    return;
  }

  const NSRect bounds = [[window contentView] bounds];
  const std::uint32_t width = static_cast<std::uint32_t>(std::max<CGFloat>(bounds.size.width, 1.0));
  const std::uint32_t height = static_cast<std::uint32_t>(std::max<CGFloat>(bounds.size.height, 1.0));

  KanVerse::Core::Events::WindowResizeEvent resize_event(width, height);
  _windowState->dispatch(resize_event);
}

- (void)windowDidBecomeKey:(NSNotification*)notification {
  (void)notification;
  if (_windowState != nullptr) {
    KanVerse::Core::Events::WindowFocusEvent focus_event(true);
    _windowState->dispatch(focus_event);
  }
}

- (void)windowDidResignKey:(NSNotification*)notification {
  (void)notification;
  if (_windowState != nullptr) {
    KanVerse::Core::Events::WindowFocusEvent focus_event(false);
    _windowState->dispatch(focus_event);
  }
}

@end

namespace KanVerse::Platform {

/**
 * @struct MacWindow::Impl
 * @brief PIMPL container wrapping MacWindowState.
 */
struct MacWindow::Impl {
  /// Internal Objective-C++ window and event state.
  MacWindowState state{};
};

MacWindow::MacWindow(std::string_view title,
                     std::uint32_t width,
                     std::uint32_t height) noexcept
  : m_impl(std::make_unique<Impl>()) {
  @autoreleasepool {
    const NSRect content_rect = NSMakeRect(
      0.0,
      0.0,
      static_cast<CGFloat>(width),
      static_cast<CGFloat>(height));

    constexpr NSWindowStyleMask style_mask =
      NSWindowStyleMaskTitled |
      NSWindowStyleMaskClosable |
      NSWindowStyleMaskMiniaturizable |
      NSWindowStyleMaskResizable |
      NSWindowStyleMaskFullSizeContentView;

    NSWindow* window = [[NSWindow alloc] initWithContentRect:content_rect
                                                   styleMask:style_mask
                                                     backing:NSBackingStoreBuffered
                                                       defer:NO];

    if (window == nil) {
      KV_LOG_WARN("Failed to allocate NSWindow for \"{}\".", title);
      return;
    }

    // Prevent AppKit from over-releasing the window under ARC on close.
    [window setReleasedWhenClosed:NO];
    [window setTitleVisibility:NSWindowTitleHidden];
    [window setTitlebarAppearsTransparent:YES];
    [window setMovableByWindowBackground:NO];

    NSString* ns_title = [[NSString alloc] initWithBytes:title.data()
                                                  length:title.size()
                                                encoding:NSUTF8StringEncoding];
    [window setTitle:(ns_title != nil ? ns_title : @"KanVerse Kreator - Viewport")];

    KanVerseView* view = [[KanVerseView alloc] initWithFrame:content_rect];
    view.windowState = &m_impl->state;
    [view setWantsLayer:YES];
    [window setContentView:view];
    [window makeFirstResponder:view];
    [window setAcceptsMouseMovedEvents:YES];

    KanVerseWindowDelegate* delegate = [[KanVerseWindowDelegate alloc] init];
    delegate.windowState = &m_impl->state;
    [window setDelegate:delegate];

    [window center];
    [window makeKeyAndOrderFront:nil];

    // Inject runtime brand icon in macOS Dock and Cmd+Tab switcher.
    [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
    NSString* icon_candidates[] = {
      @"Assets/Logo/IKan.png",
      @"Source/KanVerse_Kreator/Assets/Logo/IKan.png"
    };
    for (NSString* candidate : icon_candidates) {
      NSImage* app_icon = [[NSImage alloc] initWithContentsOfFile:candidate];
      if (app_icon != nil) {
        [NSApp setApplicationIconImage:app_icon];
        break;
      }
    }

    m_impl->state.window = window;
    m_impl->state.delegate = delegate;

    KV_LOG_INFO("MacWindow created with NSWindowStyleMaskFullSizeContentView ({}x{})",
                width,
                height);
  }
}

MacWindow::~MacWindow() noexcept {
  if (!m_impl) {
    return;
  }

  @autoreleasepool {
    if (!m_impl->state.cursor_visible) {
      [NSCursor unhide];
      m_impl->state.cursor_visible = true;
    }

    if (m_impl->state.window != nil) {
      if ([[m_impl->state.window contentView] isKindOfClass:[KanVerseView class]]) {
        auto* view = static_cast<KanVerseView*>([m_impl->state.window contentView]);
        view.windowState = nullptr;
      }
      if ([m_impl->state.delegate isKindOfClass:[KanVerseWindowDelegate class]]) {
        auto* delegate = static_cast<KanVerseWindowDelegate*>(m_impl->state.delegate);
        delegate.windowState = nullptr;
      }
      [m_impl->state.window setDelegate:nil];
      if ([m_impl->state.window isVisible]) {
        [m_impl->state.window close];
      }
      m_impl->state.window = nil;
    }
    m_impl->state.delegate = nil;
  }

  m_impl.reset();
  KV_LOG_INFO("MacWindow destroyed cleanly.");
}

void MacWindow::poll_events() noexcept {
  @autoreleasepool {
    NSApplication* app = [NSApplication sharedApplication];
    for (;;) {
      NSEvent* event = [app nextEventMatchingMask:NSEventMaskAny
                                        untilDate:[NSDate distantPast]
                                           inMode:NSDefaultRunLoopMode
                                          dequeue:YES];
      if (event == nil) {
        break;
      }
      [app sendEvent:event];
    }
    [app updateWindows];
  }
}

bool MacWindow::should_close() const noexcept {
  return !m_impl || m_impl->state.should_close;
}

void* MacWindow::get_native_handle() const noexcept {
  if (!m_impl || m_impl->state.window == nil) {
    return nullptr;
  }
  return (__bridge void*)m_impl->state.window;
}

void MacWindow::set_event_callback(const EventCallbackFn& callback) {
  if (m_impl) {
    m_impl->state.event_callback = callback;
  }
}

void MacWindow::set_title(std::string_view title) {
  if (!m_impl || m_impl->state.window == nil) {
    return;
  }

  @autoreleasepool {
    NSString* ns_title = [[NSString alloc] initWithBytes:title.data()
                                                  length:title.size()
                                                encoding:NSUTF8StringEncoding];
    if (ns_title != nil) {
      [m_impl->state.window setTitle:ns_title];
    }
  }
}

void MacWindow::set_cursor_visible(bool visible) {
  if (!m_impl || m_impl->state.cursor_visible == visible) {
    return;
  }

  @autoreleasepool {
    if (visible) {
      [NSCursor unhide];
    } else {
      [NSCursor hide];
    }
    m_impl->state.cursor_visible = visible;
  }
}

bool MacWindow::is_cursor_visible() const noexcept {
  return m_impl ? m_impl->state.cursor_visible : true;
}

void MacWindow::set_position(int x, int y) {
  if (!m_impl || m_impl->state.window == nil) {
    return;
  }

  @autoreleasepool {
    NSWindow* window = m_impl->state.window;
    NSScreen* screen = [window screen] != nil ? [window screen] : [NSScreen mainScreen];
    NSRect frame = [window frame];

    CGFloat target_x = static_cast<CGFloat>(x);
    CGFloat target_y = static_cast<CGFloat>(y);
    if (screen != nil) {
      const NSRect visible = [screen visibleFrame];
      const CGFloat max_x = NSMaxX(visible) - std::min<CGFloat>(frame.size.width, visible.size.width);
      const CGFloat max_y = NSMaxY(visible) - std::min<CGFloat>(frame.size.height, visible.size.height);
      target_x = std::clamp(target_x, visible.origin.x, std::max(visible.origin.x, max_x));
      target_y = std::clamp(target_y, visible.origin.y, std::max(visible.origin.y, max_y));
    }

    [window setFrameOrigin:NSMakePoint(target_x, target_y)];
  }
}

std::pair<int, int> MacWindow::get_position() const noexcept {
  if (!m_impl || m_impl->state.window == nil) {
    return {0, 0};
  }

  @autoreleasepool {
    const NSRect frame = [m_impl->state.window frame];
    return {static_cast<int>(frame.origin.x), static_cast<int>(frame.origin.y)};
  }
}

void MacWindow::set_size(std::uint32_t width, std::uint32_t height) {
  if (!m_impl || m_impl->state.window == nil || width == 0U || height == 0U) {
    return;
  }

  @autoreleasepool {
    NSWindow* window = m_impl->state.window;
    NSScreen* screen = [window screen] != nil ? [window screen] : [NSScreen mainScreen];
    CGFloat clamped_w = static_cast<CGFloat>(width);
    CGFloat clamped_h = static_cast<CGFloat>(height);
    if (screen != nil) {
      const NSRect visible = [screen visibleFrame];
      clamped_w = std::clamp<CGFloat>(clamped_w, 320.0, visible.size.width);
      clamped_h = std::clamp<CGFloat>(clamped_h, 240.0, visible.size.height);
    }

    [window setContentSize:NSMakeSize(clamped_w, clamped_h)];
  }
}

std::pair<std::uint32_t, std::uint32_t> MacWindow::get_size() const noexcept {
  if (!m_impl || m_impl->state.window == nil || [m_impl->state.window contentView] == nil) {
    return {0U, 0U};
  }

  @autoreleasepool {
    const NSRect bounds = [[m_impl->state.window contentView] bounds];
    return {
      static_cast<std::uint32_t>(std::max<CGFloat>(bounds.size.width, 1.0)),
      static_cast<std::uint32_t>(std::max<CGFloat>(bounds.size.height, 1.0))
    };
  }
}

void MacWindow::move_by(float delta_x, float delta_y) {
  if (!m_impl || m_impl->state.window == nil) {
    return;
  }

  @autoreleasepool {
    NSRect frame = [m_impl->state.window frame];
    frame.origin.x += static_cast<CGFloat>(delta_x);
    frame.origin.y -= static_cast<CGFloat>(delta_y);
    [m_impl->state.window setFrameOrigin:frame.origin];
  }
}

void MacWindow::begin_native_drag() noexcept {
  if (!m_impl || m_impl->state.window == nil) {
    return;
  }

  @autoreleasepool {
    NSEvent* current_event = [NSApp currentEvent];
    if (current_event != nil) {
      [m_impl->state.window performWindowDragWithEvent:current_event];
    }
  }
}

bool MacWindow::is_maximized() const noexcept {
  if (!m_impl || m_impl->state.window == nil) {
    return false;
  }

  @autoreleasepool {
    return [m_impl->state.window isZoomed] == YES;
  }
}

void MacWindow::set_maximized(bool maximized) {
  if (!m_impl || m_impl->state.window == nil) {
    return;
  }

  @autoreleasepool {
    const bool currently_zoomed = ([m_impl->state.window isZoomed] == YES);
    if (currently_zoomed != maximized) {
      [m_impl->state.window zoom:nil];
    }
  }
}

void MacWindow::maximize() {
  if (!m_impl || m_impl->state.window == nil) {
    return;
  }

  @autoreleasepool {
    NSWindow* window = m_impl->state.window;
    NSScreen* screen = [window screen] != nil ? [window screen] : [NSScreen mainScreen];
    if (screen != nil) {
      const NSRect visible = [screen visibleFrame];
      [window setFrame:visible display:YES animate:YES];
    }
  }
}

void MacWindow::minimize() {
  if (!m_impl || m_impl->state.window == nil) {
    return;
  }

  @autoreleasepool {
    [m_impl->state.window miniaturize:nil];
  }
}

void MacWindow::set_traffic_lights_visible(bool visible) {
  if (!m_impl || m_impl->state.window == nil) {
    return;
  }

  @autoreleasepool {
    NSWindow* window = m_impl->state.window;
    const NSWindowButton buttons[3]{
      NSWindowCloseButton,
      NSWindowMiniaturizeButton,
      NSWindowZoomButton
    };
    for (NSWindowButton btn : buttons) {
      if (NSButton* b = [window standardWindowButton:btn]) {
        [b setHidden:(visible ? NO : YES)];
      }
    }
  }
}

void MacWindow::set_transparent_mode(bool enabled) {
  if (!m_impl || m_impl->state.window == nil) {
    return;
  }

  @autoreleasepool {
    NSWindow* window = m_impl->state.window;
    [window setOpaque:(enabled ? NO : YES)];
    [window setBackgroundColor:(enabled ? [NSColor clearColor] : [NSColor windowBackgroundColor])];
    [window setHasShadow:YES];

    NSView* content_view = [window contentView];
    if (content_view != nil && [content_view layer] != nil) {
      [content_view layer].opaque = (enabled ? NO : YES);
    }

    const NSWindowButton buttons[3]{
      NSWindowCloseButton,
      NSWindowMiniaturizeButton,
      NSWindowZoomButton
    };
    for (NSWindowButton btn : buttons) {
      if (NSButton* b = [window standardWindowButton:btn]) {
        [b setHidden:(enabled ? YES : NO)];
      }
    }
    [window invalidateShadow];
  }
}

void MacWindow::set_size_and_center(std::uint32_t width, std::uint32_t height) {
  if (!m_impl || m_impl->state.window == nil || width == 0U || height == 0U) {
    return;
  }

  set_size(width, height);
  @autoreleasepool {
    [m_impl->state.window center];
  }
}

} // namespace KanVerse::Platform
