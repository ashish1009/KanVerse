/**
 * @file Renderer2D.mm
 * @brief Objective-C++ implementation of KanVerse::Renderer::Renderer2D.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Renderer/Renderer2D.hpp>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <cmath>
#include <cstring>
#include <vector>

namespace KanVerse::Renderer {

namespace {

constexpr std::uint32_t k_max_vertices{Renderer2D::k_max_quads * 4U};
constexpr std::uint32_t k_max_indices{Renderer2D::k_max_quads * 6U};

struct alignas(16) QuadVertex {
  Math::Vec3 position{};
  Math::Vec4 color{1.0f, 1.0f, 1.0f, 1.0f};
  Math::Vec2 uv{0.0f, 0.0f};
  float padding_[2]{0.0f, 0.0f};
};
static_assert(sizeof(QuadVertex) == 48, "QuadVertex must be 48 bytes");

constexpr const char* k_quad_2d_msl_source = R"metal(
#include <metal_stdlib>
using namespace metal;

struct QuadVertex {
  float3 position;
  float4 color;
  float2 uv;
};

struct QuadUniforms {
  float4x4 view_proj;
};

struct QuadOut {
  float4 position [[position]];
  float4 color;
  float2 uv;
};

vertex QuadOut quad_2d_vertex_main(uint vertexID [[vertex_id]],
                                   constant QuadVertex* vertices [[buffer(0)]],
                                   constant QuadUniforms& uniforms [[buffer(1)]]) {
  const QuadVertex v = vertices[vertexID];
  QuadOut out;
  out.position = uniforms.view_proj * float4(v.position, 1.0);
  out.color = v.color;
  out.uv = v.uv;
  return out;
}

fragment float4 quad_2d_fragment_main(QuadOut in [[stage_in]],
                                      texture2d<float> tex [[texture(0)]],
                                      sampler samp [[sampler(0)]]) {
  return tex.sample(samp, in.uv) * in.color;
}
)metal";

struct Renderer2DState {
  id<MTLBuffer> vertex_buffer{nil};
  id<MTLBuffer> index_buffer{nil};
  id<MTLRenderPipelineState> pipeline_state{nil};
  id<MTLDepthStencilState> depth_state{nil};
  std::shared_ptr<Texture2D> white_texture;
  std::shared_ptr<Texture2D> active_texture;

  std::vector<QuadVertex> cpu_vertices;
  std::uint32_t index_count{0};
  Math::Mat4x4 view_proj{Math::Mat4x4::identity()};
  bool initialized{false};
};

Renderer2DState& get_state() noexcept {
  static Renderer2DState state;
  return state;
}

void push_quad_vertices(const Math::Vec3& p0,
                        const Math::Vec3& p1,
                        const Math::Vec3& p2,
                        const Math::Vec3& p3,
                        const Math::Vec4& color) noexcept {
  auto& state = get_state();
  if (!state.initialized || state.index_count + 6U > k_max_indices) {
    return;
  }

  state.cpu_vertices.push_back(QuadVertex{p0, color, Math::Vec2{0.0f, 1.0f}, {}});
  state.cpu_vertices.push_back(QuadVertex{p1, color, Math::Vec2{1.0f, 1.0f}, {}});
  state.cpu_vertices.push_back(QuadVertex{p2, color, Math::Vec2{1.0f, 0.0f}, {}});
  state.cpu_vertices.push_back(QuadVertex{p3, color, Math::Vec2{0.0f, 0.0f}, {}});
  state.index_count += 6U;
}

} // namespace

void Renderer2D::init(Metal::MetalDevice& device) {
  auto& state = get_state();
  if (state.initialized) {
    return;
  }

  @autoreleasepool {
    id<MTLDevice> mtl_device = (__bridge id<MTLDevice>)device.get_native_device();
    if (mtl_device == nil) {
      KV_LOG_ERROR("Renderer2D::init failed: MetalDevice is null.");
      return;
    }

    state.vertex_buffer = [mtl_device newBufferWithLength:k_max_vertices * sizeof(QuadVertex)
                                                  options:MTLResourceStorageModeShared];

    std::vector<std::uint32_t> indices(k_max_indices);
    std::uint32_t offset = 0;
    for (std::uint32_t i = 0; i < k_max_indices; i += 6U) {
      indices[i + 0U] = offset + 0U;
      indices[i + 1U] = offset + 1U;
      indices[i + 2U] = offset + 2U;
      indices[i + 3U] = offset + 0U;
      indices[i + 4U] = offset + 2U;
      indices[i + 5U] = offset + 3U;
      offset += 4U;
    }

    state.index_buffer = [mtl_device newBufferWithBytes:indices.data()
                                                 length:k_max_indices * sizeof(std::uint32_t)
                                                options:MTLResourceStorageModeShared];

    NSError* error = nil;
    NSString* src = [NSString stringWithUTF8String:k_quad_2d_msl_source];
    id<MTLLibrary> lib = [mtl_device newLibraryWithSource:src options:nil error:&error];
    if (lib == nil) {
      KV_LOG_ERROR("Renderer2D MSL compilation failed: {}",
                   error ? [error.localizedDescription UTF8String] : "Unknown");
      return;
    }

    MTLRenderPipelineDescriptor* pso_desc = [[MTLRenderPipelineDescriptor alloc] init];
    pso_desc.vertexFunction = [lib newFunctionWithName:@"quad_2d_vertex_main"];
    pso_desc.fragmentFunction = [lib newFunctionWithName:@"quad_2d_fragment_main"];
    pso_desc.colorAttachments[0].pixelFormat = MTLPixelFormatBGRA8Unorm;
    pso_desc.colorAttachments[0].blendingEnabled = YES;
    pso_desc.colorAttachments[0].rgbBlendOperation = MTLBlendOperationAdd;
    pso_desc.colorAttachments[0].alphaBlendOperation = MTLBlendOperationAdd;
    pso_desc.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
    pso_desc.colorAttachments[0].destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
    pso_desc.colorAttachments[0].sourceAlphaBlendFactor = MTLBlendFactorOne;
    pso_desc.colorAttachments[0].destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
    pso_desc.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;

    state.pipeline_state = [mtl_device newRenderPipelineStateWithDescriptor:pso_desc
                                                                       error:&error];
    if (state.pipeline_state == nil) {
      KV_LOG_ERROR("Renderer2D PSO creation failed: {}",
                   error ? [error.localizedDescription UTF8String] : "Unknown");
      return;
    }

    MTLDepthStencilDescriptor* depth_desc = [[MTLDepthStencilDescriptor alloc] init];
    depth_desc.depthCompareFunction = MTLCompareFunctionAlways;
    depth_desc.depthWriteEnabled = NO;
    state.depth_state = [mtl_device newDepthStencilStateWithDescriptor:depth_desc];

    state.white_texture = Texture2D::create_white_texture(device);
    state.active_texture = state.white_texture;
    state.cpu_vertices.reserve(1024);
    state.initialized = true;

    KV_LOG_INFO("Renderer2D initialized (batch capacity: {} quads)", k_max_quads);
  }
}

void Renderer2D::shutdown() noexcept {
  auto& state = get_state();
  @autoreleasepool {
    state.active_texture.reset();
    state.white_texture.reset();
    state.depth_state = nil;
    state.pipeline_state = nil;
    state.index_buffer = nil;
    state.vertex_buffer = nil;
  }
  state.cpu_vertices.clear();
  state.index_count = 0;
  state.initialized = false;
}

void Renderer2D::begin_scene(const Camera::Camera& camera) noexcept {
  begin_scene(camera.get_projection());
}

void Renderer2D::begin_scene(const Math::Mat4x4& view_proj) noexcept {
  auto& state = get_state();
  state.view_proj = view_proj;
  state.cpu_vertices.clear();
  state.index_count = 0;
  state.active_texture = state.white_texture;
}

void Renderer2D::end_scene(void* native_encoder) noexcept {
  auto& state = get_state();
  if (!state.initialized || native_encoder == nullptr || state.index_count == 0U) {
    return;
  }

  @autoreleasepool {
    const std::size_t byte_size = state.cpu_vertices.size() * sizeof(QuadVertex);
    std::memcpy([state.vertex_buffer contents], state.cpu_vertices.data(), byte_size);

    id<MTLRenderCommandEncoder> encoder = (__bridge id<MTLRenderCommandEncoder>)native_encoder;
    [encoder setRenderPipelineState:state.pipeline_state];
    [encoder setDepthStencilState:state.depth_state];
    [encoder setCullMode:MTLCullModeNone];
    [encoder setVertexBuffer:state.vertex_buffer offset:0 atIndex:0];
    [encoder setVertexBytes:&state.view_proj length:sizeof(state.view_proj) atIndex:1];

    const auto& tex = state.active_texture ? state.active_texture : state.white_texture;
    if (tex != nullptr) {
      tex->bind(native_encoder, 0U);
    }

    [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                        indexCount:static_cast<NSUInteger>(state.index_count)
                         indexType:MTLIndexTypeUInt32
                       indexBuffer:state.index_buffer
                 indexBufferOffset:0];
  }
}

void Renderer2D::draw_quad(const Math::Vec2& position,
                           const Math::Vec2& size,
                           const Math::Vec4& color) noexcept {
  draw_quad(Math::Vec3{position.x, position.y, 0.0f}, size, nullptr, color);
}

void Renderer2D::draw_quad(const Math::Vec3& position,
                           const Math::Vec2& size,
                           const std::shared_ptr<Texture2D>& texture,
                           const Math::Vec4& tint) noexcept {
  auto& state = get_state();
  if (texture != nullptr) {
    state.active_texture = texture;
  }

  const float hw = size.x * 0.5f;
  const float hh = size.y * 0.5f;

  push_quad_vertices(
    Math::Vec3{position.x - hw, position.y - hh, position.z},
    Math::Vec3{position.x + hw, position.y - hh, position.z},
    Math::Vec3{position.x + hw, position.y + hh, position.z},
    Math::Vec3{position.x - hw, position.y + hh, position.z},
    tint);
}

void Renderer2D::draw_rotated_quad(const Math::Vec3& position,
                                   const Math::Vec2& size,
                                   float rotation_radians,
                                   const Math::Vec4& color) noexcept {
  const float hw = size.x * 0.5f;
  const float hh = size.y * 0.5f;
  const float c = std::cos(rotation_radians);
  const float s = std::sin(rotation_radians);

  auto rotate_pt = [&](float lx, float ly) -> Math::Vec3 {
    return Math::Vec3{
      position.x + (lx * c - ly * s),
      position.y + (lx * s + ly * c),
      position.z
    };
  };

  push_quad_vertices(
    rotate_pt(-hw, -hh),
    rotate_pt( hw, -hh),
    rotate_pt( hw,  hh),
    rotate_pt(-hw,  hh),
    color);
}

} // namespace KanVerse::Renderer
