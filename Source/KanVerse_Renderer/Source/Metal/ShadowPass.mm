/**
 * @file ShadowPass.mm
 * @brief Objective-C++ implementation of KanVerse::Renderer::ShadowPass.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Renderer/Metal/ShadowPass.hpp>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <cmath>

namespace KanVerse::Renderer {

namespace {

constexpr const char* k_shadow_msl_source = R"metal(
#include <metal_stdlib>
using namespace metal;

struct Vertex {
  float3 position;
  float3 normal;
  float2 uv;
  float3 tangent;
};

struct ShadowPassUniforms {
  float4x4 light_view_proj;
};

struct ShadowModelUniforms {
  float4x4 model;
};

vertex float4 shadow_vertex_main(uint vertexID [[vertex_id]],
                                 constant Vertex* vertices [[buffer(0)]],
                                 constant ShadowPassUniforms& pass_u [[buffer(1)]],
                                 constant ShadowModelUniforms& model_u [[buffer(2)]]) {
  const float4 world_pos = model_u.model * float4(vertices[vertexID].position, 1.0);
  return pass_u.light_view_proj * world_pos;
}
)metal";

} // namespace

struct ShadowPass::Impl {
  id<MTLTexture> depth_texture{nil};
  id<MTLSamplerState> shadow_sampler{nil};
  id<MTLRenderPipelineState> pipeline_state{nil};
  id<MTLDepthStencilState> depth_state{nil};
  id<MTLCommandBuffer> owned_command_buffer{nil};
  id<MTLRenderCommandEncoder> current_encoder{nil};
};

ShadowPass::ShadowPass(Metal::MetalDevice& device) noexcept
  : m_impl(std::make_unique<Impl>()) {
  @autoreleasepool {
    id<MTLDevice> mtl_device = (__bridge id<MTLDevice>)device.get_native_device();
    if (mtl_device == nil) {
      KV_LOG_ERROR("ShadowPass creation failed: MetalDevice is null.");
      return;
    }

    MTLTextureDescriptor* tex_desc =
      [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float
                                                         width:k_shadow_map_size
                                                        height:k_shadow_map_size
                                                     mipmapped:NO];
    tex_desc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    tex_desc.storageMode = MTLStorageModePrivate;

    m_impl->depth_texture = [mtl_device newTextureWithDescriptor:tex_desc];
    if (m_impl->depth_texture == nil) {
      KV_LOG_ERROR("ShadowPass failed to create 2048x2048 Depth32Float texture.");
      return;
    }

    MTLSamplerDescriptor* samp_desc = [[MTLSamplerDescriptor alloc] init];
    samp_desc.minFilter = MTLSamplerMinMagFilterLinear;
    samp_desc.magFilter = MTLSamplerMinMagFilterLinear;
    samp_desc.sAddressMode = MTLSamplerAddressModeClampToEdge;
    samp_desc.tAddressMode = MTLSamplerAddressModeClampToEdge;
    samp_desc.compareFunction = MTLCompareFunctionLessEqual;
    m_impl->shadow_sampler = [mtl_device newSamplerStateWithDescriptor:samp_desc];

    NSError* error = nil;
    NSString* src = [NSString stringWithUTF8String:k_shadow_msl_source];
    id<MTLLibrary> lib = [mtl_device newLibraryWithSource:src options:nil error:&error];
    if (lib == nil) {
      KV_LOG_ERROR("ShadowPass MSL compilation failed: {}",
                   error ? [error.localizedDescription UTF8String] : "Unknown");
      return;
    }

    MTLRenderPipelineDescriptor* pso_desc = [[MTLRenderPipelineDescriptor alloc] init];
    pso_desc.vertexFunction = [lib newFunctionWithName:@"shadow_vertex_main"];
    pso_desc.fragmentFunction = nil;
    pso_desc.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;

    m_impl->pipeline_state = [mtl_device newRenderPipelineStateWithDescriptor:pso_desc
                                                                        error:&error];
    if (m_impl->pipeline_state == nil) {
      KV_LOG_ERROR("ShadowPass PSO creation failed: {}",
                   error ? [error.localizedDescription UTF8String] : "Unknown");
      return;
    }

    MTLDepthStencilDescriptor* depth_desc = [[MTLDepthStencilDescriptor alloc] init];
    depth_desc.depthCompareFunction = MTLCompareFunctionLess;
    depth_desc.depthWriteEnabled = YES;
    m_impl->depth_state = [mtl_device newDepthStencilStateWithDescriptor:depth_desc];

    KV_LOG_INFO("ShadowPass initialized ({}x{} MTLPixelFormatDepth32Float)",
                k_shadow_map_size,
                k_shadow_map_size);
  }
}

ShadowPass::~ShadowPass() noexcept {
  if (!m_impl) {
    return;
  }
  @autoreleasepool {
    m_impl->current_encoder = nil;
    m_impl->owned_command_buffer = nil;
    m_impl->depth_state = nil;
    m_impl->pipeline_state = nil;
    m_impl->shadow_sampler = nil;
    m_impl->depth_texture = nil;
  }
  m_impl.reset();
}

ShadowPass::ShadowPass(ShadowPass&&) noexcept = default;
ShadowPass& ShadowPass::operator=(ShadowPass&&) noexcept = default;

Math::Mat4x4 ShadowPass::compute_light_view_proj(const Math::Vec3& light_dir,
                                                 const Math::Vec3& target,
                                                 float ortho_extent) noexcept {
  const Math::Vec3 dir = light_dir.normalized();
  const Math::Vec3 eye = target - (dir * 20.0f);
  const Math::Vec3 up = (std::abs(dir.y) > 0.99f)
    ? Math::Vec3{0.0f, 0.0f, 1.0f}
    : Math::Vec3::up();

  const Math::Mat4x4 view = Math::Mat4x4::look_at(eye, target, up);
  const Math::Mat4x4 proj = Math::Mat4x4::orthographic(
    -ortho_extent,
    ortho_extent,
    -ortho_extent,
    ortho_extent,
    0.1f,
    50.0f);
  return proj * view;
}

void ShadowPass::begin_pass(Metal::MetalDevice& device,
                            const Math::Mat4x4& light_view_proj) noexcept {
  if (!is_valid()) {
    return;
  }

  @autoreleasepool {
    id<MTLCommandQueue> queue =
      (__bridge id<MTLCommandQueue>)device.get_native_command_queue();
    if (queue == nil) {
      return;
    }
    id<MTLCommandBuffer> cmd = [queue commandBuffer];
    if (cmd == nil) {
      return;
    }
    m_impl->owned_command_buffer = cmd;
    begin_pass((__bridge void*)cmd, light_view_proj);
  }
}

void ShadowPass::begin_pass(void* native_command_buffer,
                            const Math::Mat4x4& light_view_proj) noexcept {
  if (!is_valid() || native_command_buffer == nullptr) {
    return;
  }

  @autoreleasepool {
    id<MTLCommandBuffer> cmd = (__bridge id<MTLCommandBuffer>)native_command_buffer;
    MTLRenderPassDescriptor* rpd = [MTLRenderPassDescriptor renderPassDescriptor];
    rpd.depthAttachment.texture = m_impl->depth_texture;
    rpd.depthAttachment.loadAction = MTLLoadActionClear;
    rpd.depthAttachment.storeAction = MTLStoreActionStore;
    rpd.depthAttachment.clearDepth = 1.0;

    id<MTLRenderCommandEncoder> encoder = [cmd renderCommandEncoderWithDescriptor:rpd];
    if (encoder == nil) {
      return;
    }

    [encoder setRenderPipelineState:m_impl->pipeline_state];
    [encoder setDepthStencilState:m_impl->depth_state];
    [encoder setFrontFacingWinding:MTLWindingCounterClockwise];
    [encoder setCullMode:MTLCullModeBack];
    [encoder setDepthBias:1.5f slopeScale:2.0f clamp:0.05f];
    [encoder setVertexBytes:&light_view_proj length:sizeof(light_view_proj) atIndex:1];

    m_impl->current_encoder = encoder;
  }
}

void ShadowPass::draw_mesh(const Metal::MetalBuffer& vertex_buffer,
                           const Metal::MetalBuffer& index_buffer,
                           std::uint32_t index_count,
                           const Math::Mat4x4& model_matrix) noexcept {
  if (!m_impl || m_impl->current_encoder == nil || index_count == 0U) {
    return;
  }

  @autoreleasepool {
    id<MTLBuffer> vbuf = (__bridge id<MTLBuffer>)vertex_buffer.get_native_buffer();
    id<MTLBuffer> ibuf = (__bridge id<MTLBuffer>)index_buffer.get_native_buffer();
    if (vbuf == nil || ibuf == nil) {
      return;
    }

    [m_impl->current_encoder setVertexBuffer:vbuf offset:0 atIndex:0];
    [m_impl->current_encoder setVertexBytes:&model_matrix
                                     length:sizeof(model_matrix)
                                    atIndex:2];
    [m_impl->current_encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                                        indexCount:static_cast<NSUInteger>(index_count)
                                         indexType:MTLIndexTypeUInt32
                                       indexBuffer:ibuf
                                 indexBufferOffset:0];
  }
}

void ShadowPass::end_pass() noexcept {
  if (!m_impl || m_impl->current_encoder == nil) {
    return;
  }

  @autoreleasepool {
    [m_impl->current_encoder endEncoding];
    m_impl->current_encoder = nil;
    if (m_impl->owned_command_buffer != nil) {
      [m_impl->owned_command_buffer commit];
      m_impl->owned_command_buffer = nil;
    }
  }
}

void ShadowPass::bind_shadow_map(void* native_encoder,
                                 std::uint32_t texture_slot,
                                 std::uint32_t sampler_slot) const noexcept {
  if (!is_valid() || native_encoder == nullptr) {
    return;
  }

  @autoreleasepool {
    id<MTLRenderCommandEncoder> encoder = (__bridge id<MTLRenderCommandEncoder>)native_encoder;
    [encoder setFragmentTexture:m_impl->depth_texture
                        atIndex:static_cast<NSUInteger>(texture_slot)];
    [encoder setFragmentSamplerState:m_impl->shadow_sampler
                             atIndex:static_cast<NSUInteger>(sampler_slot)];
  }
}

bool ShadowPass::is_valid() const noexcept {
  return m_impl &&
         m_impl->depth_texture != nil &&
         m_impl->shadow_sampler != nil &&
         m_impl->pipeline_state != nil &&
         m_impl->depth_state != nil;
}

} // namespace KanVerse::Renderer
