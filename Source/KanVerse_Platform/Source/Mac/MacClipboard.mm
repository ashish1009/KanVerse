/**
 * @file MacClipboard.mm
 * @brief macOS AppKit NSPasteboard implementation of KanVerse::Platform::Clipboard.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Platform/Clipboard.hpp>

#import <AppKit/AppKit.h>

namespace KanVerse::Platform {

void Clipboard::set_text(std::string_view text) {
  @autoreleasepool {
    NSPasteboard* pasteboard = [NSPasteboard generalPasteboard];
    [pasteboard clearContents];

    NSString* ns_text = [[NSString alloc] initWithBytes:text.data()
                                                length:text.size()
                                              encoding:NSUTF8StringEncoding];
    if (ns_text != nil) {
      [pasteboard setString:ns_text forType:NSPasteboardTypeString];
    }
  }
}

std::string Clipboard::get_text() {
  @autoreleasepool {
    NSPasteboard* pasteboard = [NSPasteboard generalPasteboard];
    NSString* ns_text = [pasteboard stringForType:NSPasteboardTypeString];
    if (ns_text == nil) {
      return {};
    }
    const char* utf8 = [ns_text UTF8String];
    return (utf8 != nullptr) ? std::string{utf8} : std::string{};
  }
}

} // namespace KanVerse::Platform
