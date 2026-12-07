/**
 * @file MetalPipeline.mm
 * @brief Objective-C++ implementation of KanVerse::Renderer::Metal::MetalPipeline.
 *
 * Compiles MSL source strings via newLibraryWithSource:options:error:, resolves
 * vertex and fragment functions, and creates an MTLRenderPipelineState under
 * Automatic Reference Counting (-fobjc-arc).
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Renderer/Metal/MetalPipeline.hpp>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

namespace KanVerse::Renderer::Metal {

/**
 * @struct MetalPipeline::Impl
 * @brief Internal Objective-C++ shader library and PSO owned by MetalPipeline.
 */
struct MetalPipeline::Impl {
  /// Strong ARC-managed reference to the compiled Metal shader library.
  id<MTLLibrary> library{nil};

  /// Strong ARC-managed reference to the compiled render pipeline state.
  id<MTLRenderPipelineState> pipeline_state{nil};
};

MetalPipeline::MetalPipeline(MetalDevice& device,
                             std::string_view msl_source,
                             const PipelineConfig& config) noexcept
  : m_impl(std::make_unique<Impl>()) {
  @autoreleasepool {
    id<MTLDevice> mtl_device = (__bridge id<MTLDevice>)device.get_native_device();
    if (mtl_device == nil) {
      KV_LOG_ERROR("MetalPipeline creation failed: MetalDevice is null.");
      return;
    }

    NSString* source_string = [[NSString alloc] initWithBytes:msl_source.data()
                                                       length:msl_source.size()
                                                     encoding:NSUTF8StringEncoding];
    if (source_string == nil) {
      KV_LOG_ERROR("MetalPipeline creation failed: invalid UTF-8 MSL source.");
      return;
    }

    NSError* error = nil;
    id<MTLLibrary> library = [mtl_device newLibraryWithSource:source_string
                                                      options:nil
                                                        error:&error];
    if (library == nil) {
      const char* err_msg = (error != nil && error.localizedDescription != nil)
        ? [error.localizedDescription UTF8String]
        : "Unknown MSL compilation error";
      KV_LOG_ERROR("Metal shader compilation failed: {}", err_msg);
      return;
    }

    NSString* vert_name = @(config.vertex_entry_point.c_str());
    NSString* frag_name = @(config.fragment_entry_point.c_str());

    id<MTLFunction> vert_func = [library newFunctionWithName:vert_name];
    if (vert_func == nil) {
      KV_LOG_ERROR("MetalPipeline failed to find vertex function '{}'.",
            config.vertex_entry_point);
      return;
    }

    id<MTLFunction> frag_func = [library newFunctionWithName:frag_name];
    if (frag_func == nil) {
      KV_LOG_ERROR("MetalPipeline failed to find fragment function '{}'.",
            config.fragment_entry_point);
      return;
    }

    MTLRenderPipelineDescriptor* desc = [[MTLRenderPipelineDescriptor alloc] init];
    desc.vertexFunction = vert_func;
    desc.fragmentFunction = frag_func;
    desc.colorAttachments[0].pixelFormat = static_cast<MTLPixelFormat>(config.color_pixel_format);
    if (config.depth_pixel_format != 0) {
      desc.depthAttachmentPixelFormat = static_cast<MTLPixelFormat>(config.depth_pixel_format);
    }

    id<MTLRenderPipelineState> pso = [mtl_device newRenderPipelineStateWithDescriptor:desc
                                                                                error:&error];
    if (pso == nil) {
      const char* err_msg = (error != nil && error.localizedDescription != nil)
        ? [error.localizedDescription UTF8String]
        : "Unknown PSO creation error";
      KV_LOG_ERROR("MetalPipeline PSO creation failed: {}", err_msg);
      return;
    }

    m_impl->library = library;
    m_impl->pipeline_state = pso;

    KV_LOG_INFO("MetalPipeline compiled successfully with entry points: {}, {}",
          config.vertex_entry_point,
          config.fragment_entry_point);
  }
}

MetalPipeline::~MetalPipeline() noexcept {
  if (!m_impl) {
    return;
  }

  @autoreleasepool {
    m_impl->pipeline_state = nil;
    m_impl->library = nil;
  }

  m_impl.reset();
  KV_LOG_INFO("MetalPipeline destroyed cleanly.");
}

void* MetalPipeline::get_native_pipeline_state() const noexcept {
  if (!m_impl || m_impl->pipeline_state == nil) {
    return nullptr;
  }
  return (__bridge void*)m_impl->pipeline_state;
}

bool MetalPipeline::is_valid() const noexcept {
  return m_impl && (m_impl->pipeline_state != nil);
}

} // namespace KanVerse::Renderer::Metal
