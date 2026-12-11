/**
 * @file MetalFramebuffer.mm
 * @brief Objective-C++ implementation of KanVerse::Renderer::MetalFramebuffer.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Renderer/Metal/MetalFramebuffer.hpp>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

namespace KanVerse::Renderer {

namespace {

struct alignas(16) GridUniforms {
  Math::Mat4x4 view_proj{};
  Math::Mat4x4 inv_view_proj{};
  Math::Vec4 camera_pos{};
};
static_assert(sizeof(GridUniforms) == 144, "GridUniforms must be 144 bytes");

constexpr const char* k_infinite_grid_msl_source = R"metal(
#include <metal_stdlib>
using namespace metal;

struct GridUniforms {
  float4x4 view_proj;
  float4x4 inv_view_proj;
  float4 camera_pos;
};

struct GridVertexOut {
  float4 position [[position]];
  float3 near_point;
  float3 far_point;
};

struct GridFragOut {
  float4 color [[color(0)]];
  float depth [[depth(any)]];
};

static float3 unproject_point(float x, float y, float z, float4x4 inv_vp) {
  const float4 unprojected = inv_vp * float4(x, y, z, 1.0);
  return unprojected.xyz / unprojected.w;
}

vertex GridVertexOut grid_vertex_main(uint vertexID [[vertex_id]],
                                      constant GridUniforms& uniforms [[buffer(1)]]) {
  constexpr float2 ndc_positions[3] = {
    float2(-1.0, -1.0),
    float2( 3.0, -1.0),
    float2(-1.0,  3.0)
  };

  const float2 p = ndc_positions[vertexID];
  GridVertexOut out;
  out.position = float4(p, 0.0, 1.0);
  out.near_point = unproject_point(p.x, p.y, 0.0, uniforms.inv_view_proj);
  out.far_point = unproject_point(p.x, p.y, 1.0, uniforms.inv_view_proj);
  return out;
}

static float4 evaluate_grid(float3 world_pos, float scale, bool draw_axes) {
  const float2 coord = world_pos.xz * scale;
  const float2 derivative = fwidth(coord);
  const float2 grid = abs(fract(coord - 0.5) - 0.5) / max(derivative, float2(0.0001));
  const float line = min(grid.x, grid.y);
  const float alpha = 1.0 - min(line, 1.0);

  float3 color = float3(0.24, 0.25, 0.28);

  if (draw_axes) {
    const float min_x = min(derivative.x, 1.0);
    const float min_z = min(derivative.y, 1.0);
    if (abs(world_pos.x) < (0.045 / scale) * max(min_x, 0.35)) {
      color = float3(0.26, 0.50, 0.92); // Z axis (blue)
    }
    if (abs(world_pos.z) < (0.045 / scale) * max(min_z, 0.35)) {
      color = float3(0.86, 0.26, 0.28); // X axis (red)
    }
  }

  return float4(color, alpha);
}

fragment GridFragOut grid_fragment_main(GridVertexOut in [[stage_in]],
                                        constant GridUniforms& uniforms [[buffer(1)]]) {
  const float denom = in.far_point.y - in.near_point.y;
  if (abs(denom) < 1e-5) {
    discard_fragment();
  }

  const float t = -in.near_point.y / denom;
  if (t <= 0.0) {
    discard_fragment();
  }

  const float3 world_pos = in.near_point + t * (in.far_point - in.near_point);
  const float4 clip_pos = uniforms.view_proj * float4(world_pos, 1.0);
  const float frag_depth = clip_pos.z / clip_pos.w;
  if (frag_depth < 0.0 || frag_depth > 1.0) {
    discard_fragment();
  }

  const float4 minor_grid = evaluate_grid(world_pos, 1.0, true);
  const float4 major_grid = evaluate_grid(world_pos, 0.1, false);
  float4 combined = float4(
    mix(minor_grid.rgb, major_grid.rgb, major_grid.a * 0.65),
    max(minor_grid.a * 0.45, major_grid.a * 0.75));

  const float dist = length(world_pos - uniforms.camera_pos.xyz);
  const float fade = clamp(1.0 - (dist / 65.0), 0.0, 1.0);
  combined.a *= (fade * fade);

  if (combined.a <= 0.005) {
    discard_fragment();
  }

  GridFragOut out;
  out.color = combined;
  out.depth = frag_depth;
  return out;
}
)metal";

[[nodiscard]] constexpr MTLPrimitiveType to_mtl_primitive(PrimitiveType type) noexcept {
  switch (type) {
    case PrimitiveType::Point:         return MTLPrimitiveTypePoint;
    case PrimitiveType::Line:          return MTLPrimitiveTypeLine;
    case PrimitiveType::LineStrip:     return MTLPrimitiveTypeLineStrip;
    case PrimitiveType::Triangle:      return MTLPrimitiveTypeTriangle;
    case PrimitiveType::TriangleStrip: return MTLPrimitiveTypeTriangleStrip;
  }
  return MTLPrimitiveTypeTriangle;
}

[[nodiscard]] constexpr MTLCullMode to_mtl_cull(CullMode mode) noexcept {
  switch (mode) {
    case CullMode::None:  return MTLCullModeNone;
    case CullMode::Front: return MTLCullModeFront;
    case CullMode::Back:  return MTLCullModeBack;
  }
  return MTLCullModeBack;
}

} // namespace

struct MetalFramebuffer::Impl {
  id<MTLDevice> device{nil};
  id<MTLTexture> color_texture{nil};
  id<MTLTexture> depth_texture{nil};
  MTLRenderPassDescriptor* render_pass_desc{nil};

  id<MTLRenderPipelineState> grid_pipeline{nil};
  id<MTLDepthStencilState> grid_depth_state{nil};

  id<MTLCommandBuffer> current_command_buffer{nil};
  id<MTLRenderCommandEncoder> current_encoder{nil};

  std::uint32_t width{0};
  std::uint32_t height{0};
};

MetalFramebuffer::MetalFramebuffer() noexcept
  : m_impl(std::make_unique<Impl>()) {}

MetalFramebuffer::~MetalFramebuffer() noexcept {
  shutdown();
}

MetalFramebuffer::MetalFramebuffer(MetalFramebuffer&&) noexcept = default;
MetalFramebuffer& MetalFramebuffer::operator=(MetalFramebuffer&&) noexcept = default;

void MetalFramebuffer::init(Metal::MetalDevice& device,
                            std::uint32_t width,
                            std::uint32_t height) noexcept {
  if (!m_impl) {
    m_impl = std::make_unique<Impl>();
  }

  @autoreleasepool {
    m_impl->device = (__bridge id<MTLDevice>)device.get_native_device();
    if (m_impl->device == nil) {
      KV_LOG_ERROR("MetalFramebuffer::init failed: MetalDevice is null.");
      return;
    }

    m_impl->width = (width > 0U) ? width : 1U;
    m_impl->height = (height > 0U) ? height : 1U;
    rebuild_attachments();

    // Compile procedural InfiniteGrid pipeline
    NSError* error = nil;
    NSString* src = [NSString stringWithUTF8String:k_infinite_grid_msl_source];
    id<MTLLibrary> lib = [m_impl->device newLibraryWithSource:src options:nil error:&error];
    if (lib != nil) {
      MTLRenderPipelineDescriptor* pso_desc = [[MTLRenderPipelineDescriptor alloc] init];
      pso_desc.vertexFunction = [lib newFunctionWithName:@"grid_vertex_main"];
      pso_desc.fragmentFunction = [lib newFunctionWithName:@"grid_fragment_main"];
      pso_desc.colorAttachments[0].pixelFormat = MTLPixelFormatBGRA8Unorm;
      pso_desc.colorAttachments[0].blendingEnabled = YES;
      pso_desc.colorAttachments[0].rgbBlendOperation = MTLBlendOperationAdd;
      pso_desc.colorAttachments[0].alphaBlendOperation = MTLBlendOperationAdd;
      pso_desc.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
      pso_desc.colorAttachments[0].destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
      pso_desc.colorAttachments[0].sourceAlphaBlendFactor = MTLBlendFactorOne;
      pso_desc.colorAttachments[0].destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
      pso_desc.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;

      m_impl->grid_pipeline =
        [m_impl->device newRenderPipelineStateWithDescriptor:pso_desc error:&error];

      MTLDepthStencilDescriptor* depth_desc = [[MTLDepthStencilDescriptor alloc] init];
      depth_desc.depthCompareFunction = MTLCompareFunctionLessEqual;
      depth_desc.depthWriteEnabled = YES;
      m_impl->grid_depth_state = [m_impl->device newDepthStencilStateWithDescriptor:depth_desc];
    }

    KV_LOG_INFO("MetalFramebuffer initialized ({}x{}, BGRA8Unorm + Depth32Float)",
                m_impl->width,
                m_impl->height);
  }
}

void MetalFramebuffer::resize(std::uint32_t width, std::uint32_t height) noexcept {
  if (!m_impl || m_impl->device == nil || width == 0U || height == 0U) {
    return;
  }
  if (m_impl->width == width && m_impl->height == height) {
    return;
  }

  m_impl->width = width;
  m_impl->height = height;
  rebuild_attachments();
}

void MetalFramebuffer::shutdown() noexcept {
  if (!m_impl) {
    return;
  }
  @autoreleasepool {
    m_impl->current_encoder = nil;
    m_impl->current_command_buffer = nil;
    m_impl->grid_depth_state = nil;
    m_impl->grid_pipeline = nil;
    m_impl->render_pass_desc = nil;
    m_impl->depth_texture = nil;
    m_impl->color_texture = nil;
    m_impl->device = nil;
  }
  m_impl.reset();
}

void MetalFramebuffer::rebuild_attachments() noexcept {
  if (!m_impl || m_impl->device == nil) {
    return;
  }

  @autoreleasepool {
    MTLTextureDescriptor* color_desc =
      [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
                                                         width:m_impl->width
                                                        height:m_impl->height
                                                     mipmapped:NO];
    color_desc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    color_desc.storageMode = MTLStorageModePrivate;
    m_impl->color_texture = [m_impl->device newTextureWithDescriptor:color_desc];

    MTLTextureDescriptor* depth_desc =
      [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float
                                                         width:m_impl->width
                                                        height:m_impl->height
                                                     mipmapped:NO];
    depth_desc.usage = MTLTextureUsageRenderTarget;
    depth_desc.storageMode = MTLStorageModePrivate;
    m_impl->depth_texture = [m_impl->device newTextureWithDescriptor:depth_desc];

    MTLRenderPassDescriptor* rpd = [MTLRenderPassDescriptor renderPassDescriptor];
    rpd.colorAttachments[0].texture = m_impl->color_texture;
    rpd.colorAttachments[0].loadAction = MTLLoadActionClear;
    rpd.colorAttachments[0].storeAction = MTLStoreActionStore;
    // Obsidian dark #141416
    rpd.colorAttachments[0].clearColor = MTLClearColorMake(0.0784, 0.0784, 0.0863, 1.0);

    rpd.depthAttachment.texture = m_impl->depth_texture;
    rpd.depthAttachment.loadAction = MTLLoadActionClear;
    rpd.depthAttachment.storeAction = MTLStoreActionDontCare;
    rpd.depthAttachment.clearDepth = 1.0;

    m_impl->render_pass_desc = rpd;
  }
}

void* MetalFramebuffer::begin_pass(Metal::MetalDevice& device) noexcept {
  if (!m_impl || m_impl->render_pass_desc == nil) {
    return nullptr;
  }

  @autoreleasepool {
    id<MTLCommandQueue> queue =
      (__bridge id<MTLCommandQueue>)device.get_native_command_queue();
    if (queue == nil) {
      return nullptr;
    }

    id<MTLCommandBuffer> cmd = [queue commandBuffer];
    id<MTLRenderCommandEncoder> encoder =
      [cmd renderCommandEncoderWithDescriptor:m_impl->render_pass_desc];
    if (encoder == nil) {
      return nullptr;
    }

    m_impl->current_command_buffer = cmd;
    m_impl->current_encoder = encoder;
    return (__bridge void*)encoder;
  }
}

void MetalFramebuffer::end_pass() noexcept {
  if (!m_impl) {
    return;
  }

  @autoreleasepool {
    if (m_impl->current_encoder != nil) {
      [m_impl->current_encoder endEncoding];
      m_impl->current_encoder = nil;
    }
    if (m_impl->current_command_buffer != nil) {
      [m_impl->current_command_buffer commit];
      m_impl->current_command_buffer = nil;
    }
  }
}

void MetalFramebuffer::set_pipeline(const Metal::MetalPipeline& pipeline) noexcept {
  if (!m_impl || m_impl->current_encoder == nil || !pipeline.is_valid()) {
    return;
  }
  id<MTLRenderPipelineState> pso =
    (__bridge id<MTLRenderPipelineState>)pipeline.get_native_pipeline_state();
  [m_impl->current_encoder setRenderPipelineState:pso];
}

void MetalFramebuffer::set_depth_state(const Metal::MetalDepthState& depth_state) noexcept {
  if (!m_impl || m_impl->current_encoder == nil) {
    return;
  }
  id<MTLDepthStencilState> state =
    (__bridge id<MTLDepthStencilState>)depth_state.get_native_depth_state();
  [m_impl->current_encoder setDepthStencilState:state];
}

void MetalFramebuffer::set_cull_mode(CullMode mode) noexcept {
  if (!m_impl || m_impl->current_encoder == nil) {
    return;
  }
  [m_impl->current_encoder setFrontFacingWinding:MTLWindingCounterClockwise];
  [m_impl->current_encoder setCullMode:to_mtl_cull(mode)];
}

void MetalFramebuffer::set_vertex_buffer(const Metal::MetalBuffer& buffer,
                                         std::uint32_t index,
                                         std::size_t offset) noexcept {
  if (!m_impl || m_impl->current_encoder == nil) {
    return;
  }
  id<MTLBuffer> buf = (__bridge id<MTLBuffer>)buffer.get_native_buffer();
  [m_impl->current_encoder setVertexBuffer:buf
                                    offset:static_cast<NSUInteger>(offset)
                                   atIndex:static_cast<NSUInteger>(index)];
}

void MetalFramebuffer::set_vertex_uniform(const void* data,
                                          std::size_t size,
                                          std::uint32_t slot) noexcept {
  if (!m_impl || m_impl->current_encoder == nil || data == nullptr || size == 0) {
    return;
  }
  [m_impl->current_encoder setVertexBytes:data
                                   length:static_cast<NSUInteger>(size)
                                  atIndex:static_cast<NSUInteger>(slot)];
}

void MetalFramebuffer::set_fragment_uniform(const void* data,
                                            std::size_t size,
                                            std::uint32_t slot) noexcept {
  if (!m_impl || m_impl->current_encoder == nil || data == nullptr || size == 0) {
    return;
  }
  [m_impl->current_encoder setFragmentBytes:data
                                     length:static_cast<NSUInteger>(size)
                                    atIndex:static_cast<NSUInteger>(slot)];
}

void MetalFramebuffer::set_fragment_texture(const Texture2D& texture,
                                            std::uint32_t slot) noexcept {
  if (!m_impl || m_impl->current_encoder == nil) {
    return;
  }
  texture.bind((__bridge void*)m_impl->current_encoder, slot);
}

void MetalFramebuffer::bind_shadow_map(const ShadowPass& shadow_pass,
                                       std::uint32_t texture_slot,
                                       std::uint32_t sampler_slot) noexcept {
  if (!m_impl || m_impl->current_encoder == nil) {
    return;
  }
  shadow_pass.bind_shadow_map((__bridge void*)m_impl->current_encoder, texture_slot, sampler_slot);
}

void MetalFramebuffer::draw_indexed_primitives(PrimitiveType type,
                                               std::size_t index_count,
                                               const Metal::MetalBuffer& index_buffer,
                                               std::size_t index_offset,
                                               bool use_uint32_indices) noexcept {
  if (!m_impl || m_impl->current_encoder == nil || index_count == 0) {
    return;
  }
  id<MTLBuffer> ibuf = (__bridge id<MTLBuffer>)index_buffer.get_native_buffer();
  [m_impl->current_encoder drawIndexedPrimitives:to_mtl_primitive(type)
                                      indexCount:static_cast<NSUInteger>(index_count)
                                       indexType:use_uint32_indices
                                                 ? MTLIndexTypeUInt32
                                                 : MTLIndexTypeUInt16
                                     indexBuffer:ibuf
                               indexBufferOffset:static_cast<NSUInteger>(index_offset)];
}

void MetalFramebuffer::draw_infinite_grid(const Math::Mat4x4& view_proj,
                                          const Math::Vec3& camera_pos) noexcept {
  if (!m_impl || m_impl->current_encoder == nil ||
      m_impl->grid_pipeline == nil || m_impl->grid_depth_state == nil) {
    return;
  }

  const GridUniforms uniforms{
    view_proj,
    view_proj.inverse(),
    Math::Vec4{camera_pos, 1.0f}
  };

  [m_impl->current_encoder setRenderPipelineState:m_impl->grid_pipeline];
  [m_impl->current_encoder setDepthStencilState:m_impl->grid_depth_state];
  [m_impl->current_encoder setCullMode:MTLCullModeNone];
  [m_impl->current_encoder setVertexBytes:&uniforms length:sizeof(uniforms) atIndex:1];
  [m_impl->current_encoder setFragmentBytes:&uniforms length:sizeof(uniforms) atIndex:1];
  [m_impl->current_encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
}

void* MetalFramebuffer::get_render_pass_descriptor() const noexcept {
  return (m_impl && m_impl->render_pass_desc != nil)
    ? (__bridge void*)m_impl->render_pass_desc
    : nullptr;
}

void* MetalFramebuffer::get_color_texture() const noexcept {
  return (m_impl && m_impl->color_texture != nil)
    ? (__bridge void*)m_impl->color_texture
    : nullptr;
}

void* MetalFramebuffer::get_depth_texture() const noexcept {
  return (m_impl && m_impl->depth_texture != nil)
    ? (__bridge void*)m_impl->depth_texture
    : nullptr;
}

void* MetalFramebuffer::get_current_encoder() const noexcept {
  return (m_impl && m_impl->current_encoder != nil)
    ? (__bridge void*)m_impl->current_encoder
    : nullptr;
}

std::uint32_t MetalFramebuffer::get_width() const noexcept {
  return m_impl ? m_impl->width : 0U;
}

std::uint32_t MetalFramebuffer::get_height() const noexcept {
  return m_impl ? m_impl->height : 0U;
}

float MetalFramebuffer::get_aspect_ratio() const noexcept {
  if (!m_impl || m_impl->height == 0U) {
    return 16.0f / 9.0f;
  }
  return static_cast<float>(m_impl->width) / static_cast<float>(m_impl->height);
}

} // namespace KanVerse::Renderer
