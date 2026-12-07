/**
 * @file Main.mm
 * @brief Clean entry point for KanVerse_Kreator.
 *
 * Configures ApplicationSpecification, instantiates KreatorApp, and executes
 * the engine run loop.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#import <Foundation/Foundation.h>

#include <KanVerse/Kreator/KreatorApp.hpp>

#include <memory>

/**
 * @brief Native macOS entry point for KanVerse_Kreator.
 *
 * @param argc Command-line argument count.
 * @param argv Command-line argument vector.
 * @return Process exit status code (0 on clean termination).
 */
int main(int argc, char** argv) {
  @autoreleasepool {
    KanVerse::Core::ApplicationSpecification spec;
    spec.name = "KanVerse Kreator";
    spec.window_width = 1280;
    spec.window_height = 720;
    spec.command_line_args = {argc, argv};

    auto app = std::make_unique<KanVerse::Kreator::KreatorApp>(spec);
    app->run();
  }

  return 0;
}
