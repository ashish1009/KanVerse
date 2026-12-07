/**
 * @file KreatorApp.hpp
 * @brief Concrete KanVerse::Core::Application subclass for KanVerse_Kreator.
 *
 * Declares KanVerse::Kreator::KreatorApp, hosting the Cocoa application
 * delegate, MacWindow lifecycle, and KreatorLayer behind an opaque PIMPL
 * boundary so Main.mm stays a clean platform entry point.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Application.hpp>

#include <memory>

namespace KanVerse::Kreator {

/**
 * @class KreatorApp
 * @brief Studio editor application orchestrating Cocoa windowing and KreatorLayer.
 */
class KreatorApp final : public KanVerse::Core::Application {
public:
  /**
   * @brief Bootstraps NSApplication, creates MacWindow, and pushes KreatorLayer.
   *
   * @param spec Application startup specification.
   */
  explicit KreatorApp(const KanVerse::Core::ApplicationSpecification& spec);

  /**
   * @brief Tears down Cocoa delegate and window resources via RAII.
   */
  ~KreatorApp() override;

protected:
  /**
   * @brief Polls AppKit events from MacWindow each frame.
   */
  void on_poll_events() override;

  /**
   * @brief Releases window and delegate references on shutdown.
   */
  void on_shutdown() override;

private:
  /// Forward-declared Objective-C++ Cocoa host state.
  struct Impl;

  /// RAII-owned pointer to the Objective-C++ delegate and window state.
  std::unique_ptr<Impl> m_impl;
};

} // namespace KanVerse::Kreator
