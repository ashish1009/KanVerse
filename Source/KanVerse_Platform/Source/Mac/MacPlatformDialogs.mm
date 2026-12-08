/**
 * @file MacPlatformDialogs.mm
 * @brief macOS AppKit implementation of KanVerse::Platform::PlatformDialogs.
 *
 * Invokes NSOpenPanel and NSSavePanel with optional UniformTypeIdentifiers
 * extension filtering under Automatic Reference Counting (-fobjc-arc).
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Platform/PlatformDialogs.hpp>

#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

namespace KanVerse::Platform {

namespace {

/**
 * @brief Builds an array of UTType instances from a file extension string.
 *
 * @param filter File extension without leading dot (e.g., "kan").
 * @return NSArray<UTType*>* or nil if filter is empty or unknown.
 */
[[nodiscard]] NSArray<UTType*>* make_allowed_types(std::string_view filter) {
  if (filter.empty()) {
    return nil;
  }

  NSString* ext = [[NSString alloc] initWithBytes:filter.data()
                                           length:filter.size()
                                         encoding:NSUTF8StringEncoding];
  if (ext == nil) {
    return nil;
  }

  UTType* type = [UTType typeWithFilenameExtension:ext];
  return (type != nil) ? @[type] : nil;
}

} // namespace

std::string PlatformDialogs::open_file_dialog(std::string_view filter) {
  @autoreleasepool {
    NSOpenPanel* panel = [NSOpenPanel openPanel];
    [panel setCanChooseFiles:YES];
    [panel setCanChooseDirectories:NO];
    [panel setAllowsMultipleSelection:NO];

    NSArray<UTType*>* allowed_types = make_allowed_types(filter);
    if (allowed_types != nil) {
      [panel setAllowedContentTypes:allowed_types];
    }

    if ([panel runModal] == NSModalResponseOK) {
      NSURL* url = [panel URL];
      if (url != nil && [url path] != nil) {
        return std::string{[[url path] UTF8String]};
      }
    }
    return {};
  }
}

std::string PlatformDialogs::save_file_dialog(std::string_view filter) {
  @autoreleasepool {
    NSSavePanel* panel = [NSSavePanel savePanel];

    NSArray<UTType*>* allowed_types = make_allowed_types(filter);
    if (allowed_types != nil) {
      [panel setAllowedContentTypes:allowed_types];
    }

    if ([panel runModal] == NSModalResponseOK) {
      NSURL* url = [panel URL];
      if (url != nil && [url path] != nil) {
        return std::string{[[url path] UTF8String]};
      }
    }
    return {};
  }
}

std::string PlatformDialogs::open_folder_dialog(std::string_view title) {
  @autoreleasepool {
    NSOpenPanel* panel = [NSOpenPanel openPanel];
    [panel setCanChooseFiles:NO];
    [panel setCanChooseDirectories:YES];
    [panel setCanCreateDirectories:YES];
    [panel setAllowsMultipleSelection:NO];

    if (!title.empty()) {
      NSString* ns_title = [[NSString alloc] initWithBytes:title.data()
                                                    length:title.size()
                                                  encoding:NSUTF8StringEncoding];
      if (ns_title != nil) {
        [panel setMessage:ns_title];
      }
    }

    if ([panel runModal] == NSModalResponseOK) {
      NSURL* url = [panel URL];
      if (url != nil && [url path] != nil) {
        return std::string{[[url path] UTF8String]};
      }
    }
    return {};
  }
}

} // namespace KanVerse::Platform
