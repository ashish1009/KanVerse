/**
 * @file Main.mm
 * @brief Programmatic macOS application entry point for KanVerse_Kreator.
 *
 * Bootstraps NSApplication without Storyboard or XIB resources, initializes
 * the primary 1280x720 KanVerse::Platform::MacWindow viewport, logs startup
 * diagnostics via KanVerse::Core::Logger, and drives the real-time engine
 * frame loop with KanVerse::Core::Clock.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#import <Cocoa/Cocoa.h>

#include <KanVerse/Core/Clock.hpp>
#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Core/Version.hpp>
#include <KanVerse/Platform/Mac/MacWindow.hpp>

#include <cstdint>
#include <memory>

/**
 * @class KanVerseAppDelegate
 * @brief Cocoa NSApplicationDelegate managing the Kreator application lifecycle.
 *
 * Owns the main viewport window via RAII and configures clean process
 * termination when the last window closes.
 */
@interface KanVerseAppDelegate : NSObject <NSApplicationDelegate> {
@private
    /// RAII-owned primary viewport window instance.
    std::unique_ptr<KanVerse::Platform::IWindow> m_window;
}

/**
 * @brief Initializes the main menu, startup logs, and primary viewport window.
 */
- (void)initializeViewport;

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
 *
 * Creates the root NSMenu and application submenu with a "Quit KanVerse Kreator"
 * item bound to Cmd+Q (@selector(terminate:)) without Storyboard or XIB resources.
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

- (void)initializeViewport {
    if (m_window != nullptr) {
        return;
    }

    [self setupMainMenu];

    KV_LOG_INFO("Starting {} v{}",
                KanVerse::Core::get_engine_name(),
                KanVerse::Core::get_version_string());

    m_window = std::make_unique<KanVerse::Platform::MacWindow>(
        "KanVerse Kreator - Viewport",
        1280,
        720);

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
    [self initializeViewport];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender {
    (void)sender;
    return YES;
}

- (void)applicationWillTerminate:(NSNotification*)notification {
    (void)notification;
    KV_LOG_INFO("Shutting down {}", KanVerse::Core::get_engine_name());
    m_window.reset();
}

@end

/**
 * @brief Native macOS entry point for KanVerse_Kreator.
 *
 * Configures NSApplication with regular activation policy, attaches
 * KanVerseAppDelegate, and drives the monotonic frame loop until window close.
 *
 * @param argc Command-line argument count.
 * @param argv Command-line argument vector.
 * @return Process exit status code (0 on clean termination).
 */
int main(int argc, const char* argv[]) {
    (void)argc;
    (void)argv;

    @autoreleasepool {
        NSApplication* app = [NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];

        KanVerseAppDelegate* delegate = [[KanVerseAppDelegate alloc] init];
        [app setDelegate:delegate];
        [app finishLaunching];
        [delegate initializeViewport];

        KanVerse::Platform::IWindow* window = [delegate mainWindow];
        KanVerse::Core::Clock clock;

        std::uint64_t frame_count = 0;
        double log_accumulator_seconds = 0.0;

        while (window != nullptr && !window->should_close()) {
            window->poll_events();
            clock.tick();

            ++frame_count;
            const double dt_seconds = clock.get_delta_time_seconds();
            log_accumulator_seconds += dt_seconds;

            if (log_accumulator_seconds >= 1.0) {
                KV_LOG_INFO("Frame: {} | dt: {:.3f} ms | Smoothed FPS: {:.1f}",
                            frame_count,
                            dt_seconds * 1000.0,
                            clock.get_smoothed_fps());
                log_accumulator_seconds -= 1.0;
            }
        }
    }

    return 0;
}
