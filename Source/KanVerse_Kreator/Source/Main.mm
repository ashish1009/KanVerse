/**
 * @file Main.mm
 * @brief Programmatic macOS application entry point for KanVerse_Kreator.
 *
 * Bootstraps NSApplication without Storyboard or XIB resources, logs engine
 * identity and version metadata, instantiates the primary 1280x720
 * KanVerse::Platform::MacWindow viewport, and runs the native Cocoa event loop.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#import <Cocoa/Cocoa.h>

#include <KanVerse/Core/Version.hpp>
#include <KanVerse/Platform/Mac/MacWindow.hpp>

#include <iostream>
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

@end

@implementation KanVerseAppDelegate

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

- (void)applicationDidFinishLaunching:(NSNotification*)notification {
    (void)notification;

    [self setupMainMenu];

    std::cout << KanVerse::Core::get_engine_name()
              << " v"
              << KanVerse::Core::get_version_string()
              << '\n';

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

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender {
    (void)sender;
    return YES;
}

- (void)applicationWillTerminate:(NSNotification*)notification {
    (void)notification;
    m_window.reset();
}

@end

/**
 * @brief Native macOS entry point for KanVerse_Kreator.
 *
 * Configures NSApplication with regular activation policy, attaches
 * KanVerseAppDelegate, and enters the Cocoa run loop.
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

        [app run];
    }

    return 0;
}
