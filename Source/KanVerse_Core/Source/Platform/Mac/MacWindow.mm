/**
 * @file MacWindow.mm
 * @brief Objective-C++ implementation of KanVerse::Platform::MacWindow.
 *
 * Bridges C++23 window lifecycle calls to native AppKit (NSWindow and
 * NSWindowDelegate) under Automatic Reference Counting (-fobjc-arc).
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Platform/Mac/MacWindow.hpp>

#import <AppKit/AppKit.h>
#import <Foundation/Foundation.h>

/**
 * @class KanVerseWindowDelegate
 * @brief Cocoa NSWindowDelegate tracking window close and resize events.
 *
 * Captures user and programmatic close notifications as well as content resize
 * events so MacWindow state stays synchronized with AppKit.
 */
@interface KanVerseWindowDelegate : NSObject <NSWindowDelegate>

/// Flag set to YES when the window receives a close request or notification.
@property (nonatomic, assign) BOOL shouldClose;

/// Cached content width in points updated on resize.
@property (nonatomic, assign) std::uint32_t contentWidth;

/// Cached content height in points updated on resize.
@property (nonatomic, assign) std::uint32_t contentHeight;

@end

@implementation KanVerseWindowDelegate

- (instancetype)init {
    self = [super init];
    if (self != nil) {
        _shouldClose = NO;
        _contentWidth = 0;
        _contentHeight = 0;
    }
    return self;
}

- (BOOL)windowShouldClose:(NSWindow*)sender {
    (void)sender;
    _shouldClose = YES;
    return YES;
}

- (void)windowWillClose:(NSNotification*)notification {
    (void)notification;
    _shouldClose = YES;
    KV_LOG_INFO("MacWindow received close request.");
}

- (void)windowDidResize:(NSNotification*)notification {
    NSWindow* window = [notification object];
    if (window != nil && [window contentView] != nil) {
        const NSRect bounds = [[window contentView] bounds];
        _contentWidth = static_cast<std::uint32_t>(bounds.size.width);
        _contentHeight = static_cast<std::uint32_t>(bounds.size.height);
    }
    KV_LOG_TRACE("MacWindow focus/state changed.");
}

- (void)windowDidBecomeKey:(NSNotification*)notification {
    (void)notification;
    KV_LOG_TRACE("MacWindow focus/state changed.");
}

- (void)windowDidResignKey:(NSNotification*)notification {
    (void)notification;
    KV_LOG_TRACE("MacWindow focus/state changed.");
}

@end

namespace KanVerse::Platform {

/**
 * @struct MacWindow::Impl
 * @brief Internal Objective-C++ state owned by MacWindow.
 */
struct MacWindow::Impl {
    /// Strong ARC-managed reference to the native Cocoa window.
    NSWindow* window{nil};

    /// Strong ARC-managed reference to the window event delegate.
    KanVerseWindowDelegate* delegate{nil};
};

MacWindow::MacWindow(const std::string& title,
                     std::uint32_t width,
                     std::uint32_t height) noexcept
    : m_impl(std::make_unique<Impl>()) {
    @autoreleasepool {
        const NSRect contentRect = NSMakeRect(
            0.0,
            0.0,
            static_cast<CGFloat>(width),
            static_cast<CGFloat>(height));

        constexpr NSWindowStyleMask styleMask =
            NSWindowStyleMaskTitled |
            NSWindowStyleMaskClosable |
            NSWindowStyleMaskMiniaturizable |
            NSWindowStyleMaskResizable;

        NSWindow* window = [[NSWindow alloc] initWithContentRect:contentRect
                                                       styleMask:styleMask
                                                         backing:NSBackingStoreBuffered
                                                           defer:NO];

        if (window == nil) {
            KV_LOG_WARN("Failed to allocate NSWindow for \"{}\".", title);
            return;
        }

        // Prevent AppKit from over-releasing the window under ARC on close.
        [window setReleasedWhenClosed:NO];

        NSString* nsTitle = [[NSString alloc] initWithBytes:title.data()
                                                     length:title.size()
                                                   encoding:NSUTF8StringEncoding];
        [window setTitle:(nsTitle != nil ? nsTitle : @"KanVerse Kreator - Viewport")];

        // Prepare the content view with a backing layer for future Metal rendering.
        NSView* contentView = [window contentView];
        if (contentView != nil) {
            [contentView setWantsLayer:YES];
        }

        KanVerseWindowDelegate* delegate = [[KanVerseWindowDelegate alloc] init];
        delegate.contentWidth = width;
        delegate.contentHeight = height;
        [window setDelegate:delegate];

        [window center];
        [window makeKeyAndOrderFront:nil];

        m_impl->window = window;
        m_impl->delegate = delegate;

        KV_LOG_INFO("MacWindow created: \"{}\" ({}x{})", title, width, height);
    }
}

MacWindow::~MacWindow() noexcept {
    if (!m_impl) {
        return;
    }

    @autoreleasepool {
        if (m_impl->window != nil) {
            [m_impl->window setDelegate:nil];
            if ([m_impl->window isVisible]) {
                [m_impl->window close];
            }
            m_impl->window = nil;
        }
        m_impl->delegate = nil;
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
    if (!m_impl || m_impl->delegate == nil) {
        return true;
    }
    return m_impl->delegate.shouldClose == YES;
}

void* MacWindow::get_native_handle() const noexcept {
    if (!m_impl || m_impl->window == nil) {
        return nullptr;
    }
    return (__bridge void*)m_impl->window;
}

std::uint32_t MacWindow::get_width() const noexcept {
    if (!m_impl || m_impl->delegate == nil) {
        return 0;
    }
    return m_impl->delegate.contentWidth;
}

std::uint32_t MacWindow::get_height() const noexcept {
    if (!m_impl || m_impl->delegate == nil) {
        return 0;
    }
    return m_impl->delegate.contentHeight;
}

} // namespace KanVerse::Platform
