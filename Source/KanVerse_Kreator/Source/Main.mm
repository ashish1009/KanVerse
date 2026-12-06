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
#include <KanVerse/Core/Memory/LinearArena.hpp>
#include <KanVerse/Core/Memory/PoolAllocator.hpp>
#include <KanVerse/Core/Version.hpp>
#include <KanVerse/Graphics/Metal/MetalDevice.hpp>
#include <KanVerse/Graphics/Metal/MetalRenderer.hpp>
#include <KanVerse/Graphics/Metal/MetalSwapchain.hpp>
#include <KanVerse/Platform/Mac/MacWindow.hpp>

#include <cassert>
#include <cmath>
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

    KanVerse::Core::Memory::LinearArena frame_arena;
    KanVerse::Core::Memory::PoolAllocator entity_pool(64, 1024, 64);
    KanVerse::Graphics::Metal::MetalDevice metal_device;
    KanVerse::Graphics::Metal::MetalSwapchain swapchain(
      metal_device,
      window != nullptr ? window->get_native_handle() : nullptr);
    KanVerse::Graphics::Metal::MetalRenderer renderer(metal_device, swapchain);

    KV_LOG_INFO("Swapchain ready: {}x{} pixels.",
          swapchain.get_drawable_width(),
          swapchain.get_drawable_height());

    // Startup sanity check: 64-byte alignment, arena reset, and O(1) pool block reuse.
    {
      void* unaligned_probe = frame_arena.allocate(1, 1);
      void* aligned_probe = frame_arena.allocate(64, 64);
      assert(unaligned_probe != nullptr);
      assert(aligned_probe != nullptr);
      assert((reinterpret_cast<std::uintptr_t>(aligned_probe) % 64) == 0);
      frame_arena.reset();
      assert(frame_arena.get_allocated_bytes() == 0);

      void* block_a = entity_pool.allocate_block();
      assert(block_a != nullptr);
      assert(entity_pool.get_active_count() == 1);
      entity_pool.free_block(block_a);
      assert(entity_pool.get_active_count() == 0);
      void* block_b = entity_pool.allocate_block();
      assert(block_b == block_a);
      entity_pool.free_block(block_b);
      assert(entity_pool.get_active_count() == 0);

      KV_LOG_INFO("Memory allocators initialized (LinearArena: {} MB, PoolAllocator: {}x{} B).",
            frame_arena.get_capacity() / (1024 * 1024),
            entity_pool.get_capacity(),
            entity_pool.get_block_size());
    }

    /**
     * @struct TransientFramePacket
     * @brief Per-frame scratch payload allocated from LinearArena.
     */
    struct alignas(64) TransientFramePacket {
      /// Monotonic frame counter.
      std::uint64_t frame_index{0};
      /// Frame delta time in seconds.
      double delta_seconds{0.0};
    };

    std::uint64_t frame_count = 0;
    double log_accumulator_seconds = 0.0;

    while (window != nullptr && !window->should_close()) {
      @autoreleasepool {
        window->poll_events();
        clock.tick();

        ++frame_count;
        const double dt_seconds = clock.get_delta_time_seconds();
        const double elapsed_seconds = clock.get_elapsed_seconds();

        const double r = std::sin(elapsed_seconds) * std::sin(elapsed_seconds);
        const double g = std::sin(elapsed_seconds + 2.0) * std::sin(elapsed_seconds + 2.0);
        const double b = std::sin(elapsed_seconds + 4.0) * std::sin(elapsed_seconds + 4.0);

        renderer.begin_frame(r, g, b, 1.0);
        renderer.end_frame();

        TransientFramePacket* packet =
          frame_arena.emplace<TransientFramePacket>(frame_count, dt_seconds);
        assert(packet != nullptr);
        assert((reinterpret_cast<std::uintptr_t>(packet) % 64) == 0);
        (void)packet;

        frame_arena.reset();

        log_accumulator_seconds += dt_seconds;

        if (log_accumulator_seconds >= 1.0) {
          const double cpu_encode_ms = renderer.get_last_cpu_encode_time_ms();
          const double gpu_exec_ms = renderer.get_last_gpu_execution_time_ms();

          KV_LOG_INFO("FPS: {:.1f} | CPU Encode: {:.3f}ms | GPU Exec: {:.3f}ms | Allocated: {}B / {}MB (Reset)",
                clock.get_smoothed_fps(),
                cpu_encode_ms,
                gpu_exec_ms,
                frame_arena.get_allocated_bytes(),
                frame_arena.get_capacity() / (1024 * 1024));
          log_accumulator_seconds -= 1.0;
        }

        clock.wait_for_target_frame_rate(60.0);
      }
    }
  }

  return 0;
}
