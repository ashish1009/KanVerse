# KanVerse Master Engineering Roadmap: Vertical 3D Engine & Game Architecture

A micro-detailed, phase-by-phase implementation roadmap for the **KanVerse** engine and game ecosystem.
Unlike horizontal engineering frameworks that implement headless libraries in isolation, this roadmap is **strictly vertical**: every single step is integrated directly into the running executable and verified via live on-screen runtime rendering or direct input interaction.

---

## Architectural Principles & Invariants

1. **Zero External Runtime Dependencies:** No third-party engines, window managers, math libraries, or parsers (no GLFW, SDL, GLM, Assimp, or Boost). Everything is crafted in modern C++23, utilizing native Apple frameworks (`Metal`, `AppKit`, `CoreAudio`) exclusively via clean Objective-C++ (`.mm`) isolation seams.
2. **Strict Vertical-Slice Iteration:** Every step produces a runnable native application. We never leave dead or orphaned code in the repository.
3. **Memory Discipline:** Strict zero-allocation frame loops. Persistent state lives in dedicated memory arenas; per-frame transient scratch data uses reset-to-zero linear arenas.
4. **Agentic Division:** Chat functions as the Principal Systems Architect (planning data layouts and prompts); `agy` CLI acts as the Surgical Worker (editing designated files, never running compiler commands or git commits autonomously per `token-guardian`).
5. **The Target Product:** A hybrid 3D Action-Adventure FPS/Platformer:
   - **GTA Style:** Seamless urban streets, drivable physics vehicles, compound infiltration.
   - **Call of Duty Style:** Tight tactical first-person shooting, responsive weapon sway/recoil, cover lanes, reactive enemy AI behavior trees.
   - **Mario Style:** Kinematic platforming feel, coyote time, jump buffering, moving platforms, weighted puzzles, spring bounce vents.
   - **Interactive Simulation:** Dynamic grid-based voxel fire propagation, instanced GPU particle plumes, and destructive rigid bodies.

---

## Master Table of Contents

- [x] [Phase 0: Workspace, Version Control & Platform Window Bootstrap](#phase-0-workspace-version-control--platform-window-bootstrap)
- [x] [Phase 1: Core Subsystems, Memory Arenas & Metal Graphics Hardware Interface (RHI)](#phase-1-core-subsystems-memory-arenas--metal-graphics-hardware-interface-rhi)
- [ ] [Phase 2: SIMD Math Engine, Vertex Buffers & 3D Primitives](#phase-2-simd-math-engine-vertex-buffers--3d-primitives)
- [ ] [Phase 3: Spatial Node Hierarchy & First-Person 3D Camera System](#phase-3-spatial-node-hierarchy--first-person-3d-camera-system)
- [ ] [Phase 4: Textures, Materials & Multi-Light Forward+ Rendering](#phase-4-textures-materials--multi-light-forward-rendering)
- [ ] [Phase 5: Asset Management, Custom Model Parser & Scene Serialization](#phase-5-asset-management-custom-model-parser--scene-serialization)
- [ ] [Phase 6: Physics Engine, Collision Detection & Mario-Style Kinematics](#phase-6-physics-engine-collision-detection--mario-style-kinematics)
- [ ] [Phase 7: Native Spatial Audio Engine & 3D Soundscapes](#phase-7-native-spatial-audio-engine--3d-soundscapes)
- [ ] [Phase 8: SDF Typography, 2D Orthographic UI & Tactical HUD](#phase-8-sdf-typography-2d-orthographic-ui--tactical-hud)
- [ ] [Phase 9: In-Engine World Editor, Transform Gizmos & Telemetry Profiler](#phase-9-in-engine-world-editor-transform-gizmos--telemetry-profiler)
- [ ] [Phase 10: Advanced Simulation: Voxel Fire Propagation, Particles & Puzzles](#phase-10-advanced-simulation-voxel-fire-propagation-particles--puzzles)
- [ ] [Phase 11: Tactical Combat, Weapon Ballistics, Recoil & Vehicle Physics](#phase-11-tactical-combat-weapon-ballistics-recoil--vehicle-physics)
- [ ] [Phase 12: Production Level Assembly & Full Mission Gameplay Loop](#phase-12-production-level-assembly--full-mission-gameplay-loop)
- [ ] [Phase 13: Engine Optimization, Draw Call Batching & Standalone App Deployment](#phase-13-engine-optimization-draw-call-batching--standalone-app-deployment)

---

## Phase 0: Workspace, Version Control & Platform Window Bootstrap

- [x] **Step 0.1: Git Repository & Multi-Project Xcode Workspace Layout**
  - *Objective:* Establish the two-tier project structure: static library `libKanVerse_Core.a` and host application `KanVerse_Kreator`.
  - *Architecture:* Create root directory folders (`Assets/`, `Source/KanVerse_Core/`, `Source/KanVerse_Kreator/`, `Docs/`). Configure `.gitignore` for Xcode build artifacts, user schemes, and `.DS_Store`. Set C++ language dialect to C++23 (`-std=c++23`) and ARC (`-fobjc-arc`).
  - *Verification:* Open `KanVerse.xcworkspace` in Xcode; build succeeds cleanly with 0 errors and 0 warnings.
- [x] **Step 0.2: Abstract Window Interface (`IWindow`)**
  - *Objective:* Define platform-independent window contracts separating OS windowing from engine logic.
  - *Architecture:* Implement `Source/KanVerse_Core/Include/KanVerse/Platform/Window.hpp` defining pure virtual methods: `poll_events()`, `should_close()`, `get_width()`, `get_height()`, and `get_native_handle()`.
  - *Verification:* Compiles cleanly into static library `libKanVerse_Core.a` without platform framework leakage.
- [x] **Step 0.3: Native Cocoa Window (`MacWindow`) Implementation**
  - *Objective:* Implement AppKit window wrapper wrapping native `NSWindow`.
  - *Architecture:* Implement `Source/KanVerse_Core/Platform/Mac/MacWindow.hpp` and `.mm`. Instantiate `NSWindow` with style masks `Titled`, `Closable`, `Resizable`, and `Miniaturizable`. Configure initial dimensions to 1280x720 and center on screen.
  - *Verification:* Instantiate `MacWindow` in a test harness; opens a centered, styled native macOS window.
- [x] **Step 0.4: Programmatic AppKit Lifecycle & Delegate (`Main.mm`)**
  - *Objective:* Initialize `NSApplication` programmatically without storyboards or XIB files.
  - *Architecture:* In `Source/KanVerse_Kreator/Main.mm`, configure `NSApplicationActivationPolicyRegular`, attach custom `NSApplicationDelegate`, set `applicationShouldTerminateAfterLastWindowClosed: YES`, and enter `[app run]`.
  - *Verification:* Running `KanVerse_Kreator` launches the native app directly to the dock and desktop; closing the window terminates the process.
- [x] **Step 0.5: Window Resize & Framebuffer Coordinate Sync**
  - *Objective:* Handle macOS window resize events and Retina backing scale factors.
  - *Architecture:* Implement `NSWindowDelegate` methods `windowDidResize:` and `windowDidChangeBackingProperties:`. Track physical pixel dimensions versus virtual point dimensions (`backingScaleFactor`).
  - *Verification:* Resizing the window prints dynamically updated pixel widths/heights to console with 2x scaling on Retina displays.
- [x] **Step 0.6: Window State Invariants & Clean Teardown**
  - *Objective:* Ensure complete, leak-free destruction of Cocoa window handles and views.
  - *Architecture:* Implement explicit RAII destructor for `MacWindow` releasing native delegates, detaching content views, and zeroing pointer references.
  - *Verification:* Xcode memory graph debugger verifies zero leaked Objective-C objects upon window closure.
- [x] **Step 0.7: Target Architecture Sync & Universal Binary Setup**
  - *Objective:* Enforce Apple Silicon (`arm64`) architectural targets and optimization presets.
  - *Architecture:* Configure target build settings for Apple Silicon native compilation; set compiler warning levels to `-Wall -Wextra -Wpedantic`.
  - *Verification:* `KanVerse_Kreator` builds with zero compiler warnings under strict flags.
- [x] **Step 0.8: Phase 0 Verification Sign-Off**
  - *Objective:* Verify the unified Phase 0 milestone.
  - *Verification:* Launching the target shows a responsive, resizable 1280x720 window titled `"KanVerse Kreator - Viewport"` that terminates cleanly on close.

---

## Phase 1: Core Subsystems, Memory Arenas & Metal Graphics Hardware Interface (RHI)

- [x] **Step 1.1: Zero-Allocation Diagnostic Logger**
  - *Objective:* High-throughput, thread-safe console logging with zero runtime heap allocation.
  - *Architecture:* Create `Source/KanVerse_Core/Core/Logger.hpp/.cpp`. Implement compile-time formatted macros `KV_LOG_INFO`, `KV_LOG_WARN`, `KV_LOG_ERROR` using fixed stack-allocated scratch buffers (4096 bytes) and ANSI terminal color escape codes.
  - *Verification:* Log mixed variable types (`int`, `float`, `const char*`); console outputs color-coded lines with timestamp tags.
- [x] **Step 1.2: Monotonic High-Resolution Clock & Frame Pacer**
  - *Objective:* High-precision microsecond frame timing and FPS calculations.
  - *Architecture:* Implement `Source/KanVerse_Core/Core/Clock.hpp/.cpp` wrapping Apple's `mach_absolute_time` and `mach_timebase_info`. Compute delta time ($\Delta t$), total elapsed runtime, and rolling 60-frame average FPS.
  - *Verification:* Console outputs smoothed frame time ($\Delta t \approx 16.66\text{ ms}$) and locked 60 FPS readout every second.
- [x] **Step 1.3: Linear Memory Arena (Transient Scratch Allocator)**
  - *Objective:* Eliminate runtime `malloc`/`free` during the frame tick.
  - *Architecture:* Implement `Source/KanVerse_Core/Memory/LinearArena.hpp/.cpp`. Reserve a 64 MB virtual memory block; implement pointer bump allocation with cache-line alignment (`alignas(64)`). Implement `reset()` to zero the offset at the end of each frame.
  - *Verification:* Allocate 10,000 transient math structs per frame; verify arena memory pointer resets to offset 0 with zero OS allocator overhead.
- [x] **Step 1.4: Fixed-Size Pool Allocator (Persistent Subsystems)**
  - *Objective:* Fast $O(1)$ allocation and deallocation for persistent engine entities.
  - *Architecture:* Implement `Source/KanVerse_Core/Memory/PoolAllocator.hpp` using an intrusive singly-linked free list within a contiguous 256 MB block.
  - *Verification:* Allocate and free 50,000 blocks in random sequence; assert zero fragmentation and zero pointer leaks.
- [x] **Step 1.5: Metal Device & Command Queue Initialization**
  - *Objective:* Interface with Apple Silicon GPU hardware.
  - *Architecture:* Create `Source/KanVerse_Core/RHI/Metal/MetalDevice.hpp/.mm`. Acquire default system `MTLCreateSystemDefaultDevice()`, inspect GPU name, and instantiate master `MTLCommandQueue`.
  - *Verification:* Application boots and logs GPU device descriptor (e.g., `"Apple M2 / Apple M3"`) to console.
- [x] **Step 1.6: CAMetalLayer & Swapchain Bridge**
  - *Objective:* Bind native Cocoa window surface to the Metal graphics pipeline.
  - *Architecture:* Create `Source/KanVerse_Core/RHI/Metal/MetalSwapchain.hpp/.mm`. Attach `CAMetalLayer` as the backing layer of `MacWindow` content view. Configure pixel format `MTLPixelFormatBGRA8Unorm` and enable display sync (V-Sync).
  - *Verification:* Acquire `nextDrawable` surface on each frame loop tick; verify drawable dimensions match window backing scale.
- [x] **Step 1.7: Metal Render Pass & Dynamic Clear Color Cycling**
  - *Objective:* Execute GPU command encoding to clear the display.
  - *Architecture:* Implement render loop creating `MTLCommandBuffer` and `MTLRenderCommandEncoder` with `MTLLoadActionClear`. Drive clear colors dynamically via sine wave functions evaluated against elapsed clock time:
  $$R(t) = \sin^2(t), \quad G(t) = \sin^2(t + 2.0), \quad B(t) = \sin^2(t + 4.0)$$
  - *Verification:* Application window smoothly oscillates through vibrant animated color spectrums at steady 60 FPS.
- [x] **Step 1.8: Metal Debug Validation & Pipeline Telemetry**
  - *Objective:* Enable Metal API validation and command buffer completion handlers.
  - *Architecture:* Register `addCompletedHandler:` on `MTLCommandBuffer` to measure GPU execution duration versus CPU frame encode duration.
  - *Verification:* Terminal logs CPU encode time ($< 0.2\text{ ms}$) and GPU execution time without Metal validation errors.
- [x] **Step 1.9: Phase 1 Subsystem Integration**
  - *Objective:* Wire Clock, Memory Arena, Logger, and Metal Swapchain into master `EngineContext`.
  - *Architecture:* Create `Source/KanVerse_Core/Core/EngineContext.hpp` managing subsystem lifecycles and providing global access interfaces.
  - *Verification:* Engine executes 1,000 frames; logs memory usage statistics; transient arena reports zero leaks.

> **Phase 1 Complete:** All 9 Phase 1 subsystems (Logger, Clock & Frame Pacer, LinearArena, PoolAllocator, MetalDevice, MetalSwapchain, MetalRenderer, Pipeline Telemetry, and EngineContext) are implemented and integrated. Proceed to **Step 2.0** to extract `Graphics/Metal/` into `KanVerse_Renderer`.

---

## Phase 2: SIMD Math Engine, Vertex Buffers & 3D Primitives

- [x] **Step 2.0: Extract Graphics/Metal RHI into `KanVerse_Renderer` Module**
  - *Objective:* Separate graphics hardware & rendering concerns out of `KanVerse_Core` into a dedicated `KanVerse_Renderer` static library before adding shaders, buffers, and 3D pipelines.
  - *Architecture:* Create `Source/KanVerse_Renderer/KanVerse_Renderer.xcodeproj` (`libKanVerse_Renderer.a`) linking `KanVerse_Core`. Move `Graphics/Metal/` (`MetalDevice`, `MetalSwapchain`, `MetalRenderer`) and `Metal.framework` / `QuartzCore.framework` linkage from `Source/KanVerse_Core/` to `Source/KanVerse_Renderer/`, register the project in `KanVerse.xcworkspace`, and link `-lKanVerse_Renderer` in `KanVerse_Kreator`.
  - *Verification:* `KanVerse_Core` remains pure OS/core/math/memory with zero Metal dependency; `KanVerse_Kreator` builds and runs identically via `KanVerse_Renderer`.
- [x] **Step 2.1: Column-Major SIMD Vector Library (`Vec2`, `Vec3`, `Vec4`)**
  - *Objective:* Fast, alignment-safe vector math without third-party dependencies.
  - *Architecture:* Create `Source/KanVerse_Core/Math/MathTypes.hpp`. Implement standard vector operators (addition, subtraction, scaling, dot product, cross product, normalization) optimized with ARM NEON intrinsics where applicable.
  - *Verification:* Unit assertions verify vector cross products and normalization within floating-point tolerance $\epsilon = 10^{-6}$.
- [x] **Step 2.2: 4x4 Matrix Engine (`Mat4x4`) & Transform Projections**
  - *Objective:* Column-major matrix transformations matching Metal GPU conventions.
  - *Architecture:* Implement `Mat4x4` struct with translation, scaling, axis-angle rotation, and matrix multiplication. Implement `Mat4x4::perspective(fov, aspect, near, far)` and `Mat4x4::look_at(eye, target, up)`.
  - *Verification:* Multiplying matrix by its analytical inverse produces exact identity matrix $I_4$.
- [x] **Step 2.3: Gimbal-Lock-Free Quaternion Math (`Quat`)**
  - *Objective:* Full 3D rotation representation without Euler angle singularities.
  - *Architecture:* Implement `Quat` with Hamilton product, conjugate, norm, spherical linear interpolation (`slerp`), and conversion to `Mat4x4`.
  - *Verification:* Slerp smoothly interpolates between two $90^\circ$ orientation vectors; asserts unit norm preservation.
- [ ] **Step 2.4: Metal Shading Language (MSL) Pipeline & Basic Shader**
  - *Objective:* Compile GPU shader programs from raw source code at runtime.
  - *Architecture:* Create `Assets/Shaders/Basic.metal`. Write vertex and fragment shaders accepting 3D positions (`float3`) and vertex colors (`float4`). Implement `Source/KanVerse_Core/RHI/Metal/MetalPipeline.hpp/.mm` compiling `MTLRenderPipelineState`.
  - *Verification:* Shader compiles cleanly on boot; logs pipeline state object creation confirmation.
- [ ] **Step 2.5: RHI Vertex & Index Buffer Abstractions**
  - *Objective:* Allocate and stream CPU geometry into GPU-accessible buffers.
  - *Architecture:* Create `Source/KanVerse_Core/RHI/Metal/MetalBuffer.hpp/.mm` wrapping `id<MTLBuffer>` with `MTLResourceStorageModeShared`. Support dynamic CPU-to-GPU data uploads.
  - *Verification:* Stream a simple 3-vertex colored triangle buffer to the GPU; verify allocation byte alignment.
- [ ] **Step 2.6: First 2D Render Slice: Flat Colored Triangle**
  - *Objective:* Render first procedural geometry onto the native Metal window.
  - *Architecture:* In the render pass, bind `MetalPipeline`, set vertex buffer at index 0, and call `drawPrimitives:vertexStart:vertexCount:` for 3 vertices.
  - *Verification:* A crisp, colored 2D triangle renders centered in the viewport over the clear background.
- [ ] **Step 2.7: Depth-Stencil Buffer & Depth Testing State**
  - *Objective:* Ensure proper front-to-back occlusion sorting in 3D perspective space.
  - *Architecture:* Create 32-bit depth texture attachment (`MTLPixelFormatDepth32Float`). Implement `MTLDepthStencilState` with depth write enabled and compare function `MTLCompareFunctionLess`.
  - *Verification:* Render overlapping geometry; foreground shapes occlude background shapes without visual artifacting.
- [ ] **Step 2.8: Procedural 3D Mesh Generator (Unit Cube & Ground Plane)**
  - *Objective:* Generate 3D vertex and index arrays programmatically.
  - *Architecture:* Implement `Source/KanVerse_Core/Geometry/MeshPrimitives.hpp/.cpp`. Generate vertex arrays (positions, vertex colors, indices) for a 3D unit cube (24 vertices, 36 indices) and flat tessellated floor plane.
  - *Verification:* Geometry data verification confirms exact normal winding orders and vertex bounding bounds.
- [ ] **Step 2.9: Rotating 3D Perspective Cube**
  - *Objective:* Render a complete 3D object moving under perspective projection.
  - *Architecture:* Pass uniform buffer containing `MVP = Projection * View * Model` to vertex shader at buffer slot 1. Rotate model matrix continuously over time.
  - *Verification:* A colored 3D cube spins smoothly in the center of the window with correct depth sorting and perspective foreshortening.

---

## Phase 3: Spatial Node Hierarchy & First-Person 3D Camera System

- [ ] **Step 3.0: Extract Platform Layer into `KanVerse_Platform` Module**
  - *Objective:* Isolate all OS windowing, AppKit/Cocoa bridging, and upcoming input/HID subsystems out of `KanVerse_Core` into a dedicated `KanVerse_Platform` static library.
  - *Architecture:* Create `Source/KanVerse_Platform/KanVerse_Platform.xcodeproj` (`libKanVerse_Platform.a`) linking `KanVerse_Core` + `AppKit`/`Cocoa`. Move `Platform/` (`IWindow`, `MacWindow`) from `Source/KanVerse_Core/` to `Source/KanVerse_Platform/`, register it in `KanVerse.xcworkspace`, and link `-lKanVerse_Platform` in `KanVerse_Kreator`.
  - *Verification:* `KanVerse_Core` becomes 100% pure C++23 with zero Objective-C/AppKit dependencies; `KanVerse_Kreator` builds and runs identically.
- [ ] **Step 3.1: Core Node Entity Tree (`Node`)**
  - *Objective:* Establish hierarchical scene-graph infrastructure for all engine objects.
  - *Architecture:* Create `Source/KanVerse_Core/Scene/Node.hpp/.cpp`. Implement parent-child tree pointers (`m_parent`, `m_children`), name tags, and virtual lifecycle hooks: `on_enter_tree()`, `on_ready()`, `on_process(float dt)`, and `on_exit_tree()`.
  - *Verification:* Add child nodes to root; assert tree traversal visits nodes in deterministic depth-first order.
- [ ] **Step 3.2: Spatial 3D Node (`Node3D`) & Transform Solver**
  - *Objective:* Hierarchical spatial transformation with dirty-flag propagation.
  - *Architecture:* Implement `Source/KanVerse_Core/Scene/Node3D.hpp/.cpp`. Store local translation (`Vec3`), rotation (`Quat`), and scale (`Vec3`). Maintain cached `Mat4x4 m_world_matrix` and a dirty bit flag:
  $$\text{World}_{\text{child}} = \text{World}_{\text{parent}} \times \text{Local}_{\text{child}}$$
  - *Verification:* Move and rotate parent node; child node's world transform matrix updates automatically.
- [ ] **Step 3.3: MeshInstance3D Node**
  - *Objective:* Attach procedural or imported geometry to spatial nodes.
  - *Architecture:* Create `Source/KanVerse_Core/Scene/MeshInstance3D.hpp/.cpp` inheriting `Node3D`. Store references to vertex buffers, index buffers, and draw packet definitions.
  - *Verification:* Instantiate 10 `MeshInstance3D` cubes in the scene; all cubes render at their respective local coordinates.
- [ ] **Step 3.4: Camera3D Node & View-Projection Extraction**
  - *Objective:* Dedicated spatial camera node driving viewport viewpoints.
  - *Architecture:* Implement `Source/KanVerse_Core/Scene/Camera3D.hpp/.cpp` inheriting `Node3D`. Compute view matrix from the inverse of its own world matrix:
  $$\text{View} = \text{World}_{\text{camera}}^{-1}$$
  Recalculate perspective projection matrix dynamically on window resize events.
  - *Verification:* Moving `Camera3D` through scene space alters viewport perspective cleanly without distorting object matrices.
- [ ] **Step 3.5: Native Input System (Raw Keyboard & Mouse Deltas)**
  - *Objective:* Low-latency input capture without OS repeat delays.
  - *Architecture:* Create `Source/KanVerse_Core/Platform/Mac/MacInput.mm`. Intercept AppKit `NSEvent` streams; track instantaneous key states in a 256-boolean array. Track mouse coordinates and raw mouse delta values (`deltaX`, `deltaY`).
  - *Verification:* Moving mouse prints raw delta values; pressing multiple keys simultaneously registers concurrent boolean states.
- [ ] **Step 3.6: Mouse Cursor Capture & Lock Modes**
  - *Objective:* Confine and hide mouse pointer for immersive first-person controls.
  - *Architecture:* Implement `Input::set_cursor_locked(bool)` using `CGAssociateMouseAndMouseCursorPosition(false)` and `CGDisplayHideCursor()`.
  - *Verification:* Toggling lock mode hides mouse pointer and confines delta accumulation indefinitely within window borders.
- [ ] **Step 3.7: First-Person Controller Script (`FPSController`)**
  - *Objective:* Real-time 60 FPS free-look and locomotion navigation.
  - *Architecture:* Implement `Source/KanVerse_Core/Scene/FPSController.hpp/.cpp` inheriting `Node3D` and driving a child `Camera3D`. WASD keys drive movement along planar forward/right vectors; mouse deltas drive yaw and pitch. Clamp pitch to $\pm 89^\circ$ to prevent camera inversion.
  - *Verification:* Smooth first-person navigation around the 3D scene using mouse look and WASD keys with zero input lag.
- [ ] **Step 3.8: 3D Multi-Object Scene Layout**
  - *Objective:* Construct an exploratory 3D test arena with spatial reference landmarks.
  - *Architecture:* Spawn a large textured ground plane ($50\text{ m} \times 50\text{ m}$), corner pillars, stepped platforms, and floating monoliths across world space.
  - *Verification:* The user navigates through the spatial environment, walking around pillars and inspecting structures from all angles.

---

## Phase 4: Textures, Materials & Multi-Light Forward+ Rendering

- [ ] **Step 4.1: Native Image Decoder (CoreGraphics Bridge)**
  - *Objective:* Load standard image files into raw uncompressed RGBA8 pixel buffers without third-party libraries.
  - *Architecture:* Implement `Source/KanVerse_Core/Platform/Mac/ImageLoader.mm` utilizing Apple's `CoreGraphics` and `ImageIO` frameworks. Decode PNG, JPG, or TGA files into contiguous 32-bit RGBA memory arrays.
  - *Verification:* Image loader reads a test texture from disk and logs dimensions, byte length, and pixel channels.
- [ ] **Step 4.2: Metal Texture Abstraction (`Texture2D`)**
  - *Objective:* Manage GPU texture memory and mipmaps.
  - *Architecture:* Create `Source/KanVerse_Core/RHI/Metal/MetalTexture.hpp/.mm`. Upload RGBA8 byte arrays into `MTLTexture` with format `MTLPixelFormatRGBA8Unorm`. Generate mipmaps on the GPU using `MTLBlitCommandEncoder`.
  - *Verification:* Texture binds to fragment shader texture slot 0; renders on a 3D surface without distortion.
- [ ] **Step 4.3: Texture Sampler States & Filtering Modes**
  - *Objective:* Configure texture sampling, anisotropic filtering, and wrapping.
  - *Architecture:* Implement `MTLSamplerDescriptor` abstraction supporting `Linear`, `Nearest`, `Repeat`, and `ClampToEdge`.
  - *Verification:* Floor plane texture repeats cleanly across distant tiles without visual seam artifacts.
- [ ] **Step 4.4: Blinn-Phong Shading Pipeline (`Phong.metal`)**
  - *Objective:* Physically inspired lighting calculation with diffuse and specular reflections.
  - *Architecture:* Author `Assets/Shaders/Phong.metal`. Evaluate Lambertian diffuse and Blinn-Phong half-angle specular highlights:
  $$\mathbf{H} = \frac{\mathbf{L} + \mathbf{V}}{\|\mathbf{L} + \mathbf{V}\|}, \quad I_{\text{spec}} = (\max(0.0, \mathbf{N} \cdot \mathbf{H}))^{\text{shininess}}$$
  - *Verification:* Shiny surfaces display specular highlights that move realistically as the player circles the object.
- [ ] **Step 4.5: Directional Sun Light System**
  - *Objective:* Global illumination source simulating sun/moon light.
  - *Architecture:* Implement `Source/KanVerse_Core/Scene/DirectionalLight.hpp`. Pass light direction vector, light color, and ambient intensity uniforms into GPU buffers.
  - *Verification:* Modifying sun pitch in code rotates light vectors and transitions scene shadows from noon to dusk.
- [ ] **Step 4.6: Dynamic Point Light Array & Quadratic Attenuation**
  - *Objective:* Support localized indoor lighting sources with realistic distance falloff.
  - *Architecture:* Implement uniform buffer structure holding up to 16 point lights (position, color, intensity, radius). Apply attenuation formula:
  $$\text{Atten}(d) = \max\left(0.0, 1.0 - \frac{d}{\text{radius}}\right)^2$$
  - *Verification:* Three dynamic point lights (Red, Green, Blue) orbit in the world, casting vibrant localized colored light onto nearby walls and floors.
- [ ] **Step 4.7: Custom Framebuffer & Off-Screen Render Targets**
  - *Objective:* Render scenes to off-screen textures for picture-in-picture and post-processing passes.
  - *Architecture:* Implement `Source/KanVerse_Core/RHI/Metal/MetalFramebuffer.hpp/.mm` managing dedicated color and depth `MTLTexture` attachments.
  - *Verification:* Render 3D scene into an off-screen framebuffer texture; map that texture onto a floating in-game television monitor mesh inside the scene.

---

## Phase 5: Asset Management, Custom Model Parser & Scene Serialization

- [ ] **Step 5.1: Asset Registry & 64-Bit Handle Identifier**
  - *Objective:* High-performance asset caching preventing duplicate GPU allocations.
  - *Architecture:* Implement `Source/KanVerse_Core/Systems/AssetManager.hpp/.cpp`. Store assets in flat arrays keyed by 64-bit hashed `AssetHandle` IDs. Track reference counts and GPU lifetimes.
  - *Verification:* Spawning 100 identical textured cubes consumes GPU memory for only a single mesh buffer and one texture instance.
- [ ] **Step 5.2: In-Engine Wavefront OBJ 3D Model Parser**
  - *Objective:* Load external 3D geometry directly from disk without third-party dependencies.
  - *Architecture:* Create `Source/KanVerse_Core/Systems/OBJLoader.hpp/.cpp`. Parse ASCII `.obj` files: extract `v` (positions), `vn` (normals), `vt` (UV coordinates), and `f` (faces). Unroll polygons into triangulated index buffers; compute missing normals via edge cross products.
  - *Verification:* Load and render a complex 3D model (e.g., Stanford Bunny or weapon model); renders with correct surface normals.
- [ ] **Step 5.3: Custom Binary Mesh Format (`.kanmesh`)**
  - *Objective:* Sub-millisecond binary asset streaming for high-density production scenes.
  - *Architecture:* Implement binary exporter and fast loader serializing raw vertex and index buffers with magic byte headers and bounding boxes directly to disk.
  - *Verification:* `.kanmesh` files load 10x faster than raw ASCII `.obj` files with identical visual fidelity.
- [ ] **Step 5.4: Declarative Text Scene Format (`.scene`)**
  - *Objective:* Human-readable scene composition separating level design from compiled C++ code.
  - *Architecture:* Design declarative grammar defining node hierarchies, local transforms, and attached components:
  ```text
  Node3D "Courtyard_Root" pos=[0,0,0] rot=[0,0,0,1] scale=[1,1,1]
    MeshInstance3D "Wall_North" mesh="Assets/Models/Wall.obj" mat="Brick" pos=[0,0,10]
    PointLight "Lantern" color=[1,0.8,0.4] intensity=4.0 radius=8.0 pos=[0,2,0]
  ```
  - *Verification:* Text parser converts `.scene` string into a fully constructed in-memory node hierarchy.
- [ ] **Step 5.5: Full Scene Save & Load Roundtrip**
  - *Objective:* Instant level persistence and dynamic level streaming.
  - *Architecture:* Implement `SceneSerializer::save_to_file()` and `SceneSerializer::load_from_file()`.
  - *Verification:* Save active scene to disk, clear scene memory, reload file; scene restores 100% of nodes with identical coordinates.

---

## Phase 6: Physics Engine, Collision Detection & Mario-Style Kinematics

- [ ] **Step 6.1: Geometric Bounding Volumes (AABB & Bounding Sphere)**
  - *Objective:* Fast spatial intersection primitives for collision and visibility culling.
  - *Architecture:* Implement `Source/KanVerse_Core/Physics/AABB.hpp` and `Sphere.hpp`. Provide box-box overlap tests and point containment methods.
  - *Verification:* Assertions confirm overlapping AABB pairs return true; separated pairs return false.
- [ ] **Step 6.2: High-Speed 3D Raycasting Engine**
  - *Objective:* Precision ray intersection for weapon hits, mouse selection, and environment queries.
  - *Architecture:* Implement `Source/KanVerse_Core/Physics/Ray.hpp/.cpp`. Provide analytical ray-versus-AABB (slab method), ray-versus-sphere, and ray-versus-triangle (Möller–Trumbore) intersection algorithms returning hit distance $t$, hit position, and surface normal $\mathbf{N}$.
  - *Verification:* Left-clicking in the viewport casts a ray through the crosshair; hits on world objects display dynamic impact coordinates and normals.
- [ ] **Step 6.3: Character Capsule Collider & Sweep Collision**
  - *Objective:* Prevent the player character from clipping through floors, walls, and obstacles.
  - *Architecture:* Implement `CapsuleCollider` (radius $0.4\text{ m}$, height $1.8\text{ m}$). Solve narrowphase capsule-versus-AABB penetration depth; calculate Minimum Translation Vectors (MTV) and project character position outside collision bounds.
  - *Verification:* Player walks into vertical walls and slopes, sliding along surfaces smoothly without snagging or falling through geometry.
- [ ] **Step 6.4: Mario-Style Kinetic Jumping, Gravity & Coyote Time**
  - *Objective:* Fluid, responsive platforming feel with forgiving jump execution.
  - *Architecture:* Implement `KinematicBody3D.hpp/.cpp`. Apply downward gravitational acceleration ($g = 24.0\text{ m/s}^2$). Add ground-check raycast downward from capsule base. Implement **Coyote Time** ($0.12\text{ s}$ window to jump after walking off a ledge) and **Jump Buffering** ($0.12\text{ s}$ window registering jump input before touching ground).
  - *Verification:* Jumping feels snappy and responsive; platforming across narrow blocks succeeds without frustrating edge slips.
- [ ] **Step 6.5: Moving Platforms & Momentum Inheritance**
  - *Objective:* Kinematic platforms carrying the player across spatial chasms.
  - *Architecture:* Create oscillating moving platform node. When the player's ground ray hits a moving platform, attach the platform's velocity vector to the player's position solver.
  - *Verification:* The player jumps onto a horizontally moving platform, stands stably on it without sliding off, and jumps off inheriting the platform's velocity.
- [ ] **Step 6.6: Dynamic Rigid Body Simulation & Impulse Solver**
  - *Objective:* Dynamic physics props reacting to forces, collisions, and gravity.
  - *Architecture:* Implement `RigidBody3D.hpp/.cpp` storing mass, velocity, angular momentum, friction, and restitution. Implement semi-implicit Euler numerical integration and contact impulse resolution.
  - *Verification:* Small physics crates stacked on tables tumble realistically when bumped by the player or shot with projectiles.

---

## Phase 7: Native Spatial Audio Engine & 3D Soundscapes

- [ ] **Step 7.1: Native macOS CoreAudio Output Pipeline**
  - *Objective:* Low-latency multi-channel audio output without third-party frameworks.
  - *Architecture:* Implement `Source/KanVerse_Core/Audio/AudioDevice.hpp/.mm` utilizing Apple's `AudioUnit` / `AudioQueue` services. Implement a thread-safe lock-free ring buffer streaming audio PCM samples to the output callback.
  - *Verification:* Audio device starts cleanly; generates a clean 440 Hz reference test tone without clicks or popping.
- [ ] **Step 7.2: Uncompressed WAV File Parser**
  - *Objective:* Stream raw 16-bit PCM audio samples directly from disk.
  - *Architecture:* Create `Source/KanVerse_Core/Audio/WAVLoader.hpp/.cpp`. Parse RIFF header, format chunks, and data blocks. Support mono and stereo 16-bit audio at 44.1 kHz and 48 kHz.
  - *Verification:* Load and play an uncompressed WAV sound effect (e.g., jump sound) via audio output buffer.
- [ ] **Step 7.3: 3D Spatial Listener & Positional Attenuation**
  - *Objective:* Realistic 3D stereo panning and distance-based volume falloff.
  - *Architecture:* Create `AudioListener3D` tracking `Camera3D` position and forward/up vectors. Create `AudioSource3D` spatial node calculating azimuth angle $\theta$ for stereo channel panning:
  $$\text{Pan}_{\text{L}} = \frac{1.0 - \sin\theta}{2}, \quad \text{Pan}_{\text{R}} = \frac{1.0 + \sin\theta}{2}$$
  Apply inverse-square distance attenuation.
  - *Verification:* A sound emitter placed in the scene pans smoothly from left to right ear as the player circles it, fading naturally with distance.
- [ ] **Step 7.4: Multi-Channel Audio Mixer & Sound Trigger Bus**
  - *Objective:* Mix up to 32 simultaneous sound effects (gunfire, footsteps, wind ambiance).
  - *Architecture:* Implement master audio mixing thread blending voice channels into hardware output buffers with volume clamping.
  - *Verification:* Firing weapons rapidly while walking triggers overlapping footstep and gunfire audio samples cleanly without clipping.

---

## Phase 8: SDF Typography, 2D Orthographic UI & Tactical HUD

- [ ] **Step 8.1: Signed Distance Field (SDF) Font Atlas Generator**
  - *Objective:* Resolution-independent, crisp vector-style typography.
  - *Architecture:* Implement font descriptor parser loading pre-baked SDF character glyph metrics and distance textures. Author `Assets/Shaders/FontSDF.metal` evaluating smooth distance fields:
  $$\alpha = \text{smoothstep}(0.5 - \text{edge}, 0.5 + \text{edge}, \text{distance})$$
  - *Verification:* Text strings render razor-sharp at extreme high resolutions and close-up scales without pixelation.
- [ ] **Step 8.2: 2D Orthographic UI Layout Engine**
  - *Objective:* Anchor-based UI widget hierarchy for menus and HUDs.
  - *Architecture:* Implement `Source/KanVerse_Core/UI/UIElement.hpp/.cpp` supporting anchor presets: `TopLeft`, `Center`, `BottomRight`, and `Stretch`.
  - *Verification:* Resizing the window keeps UI elements anchored predictably to their respective screen borders.
- [ ] **Step 8.3: Tactical Action Game HUD (Health, Ammo & Reticle)**
  - *Objective:* Real-time combat telemetry and aiming crosshairs.
  - *Architecture:* Render dynamic health bar, ammunition gauge, interactive crosshairs (expanding dynamically with movement spread), and objective prompt text.
  - *Verification:* Firing weapons or taking damage updates health and ammo bars immediately on screen.

---

## Phase 9: In-Engine World Editor, Transform Gizmos & Telemetry Profiler

- [ ] **Step 9.1: Real-Time CPU/GPU Microsecond Profiler**
  - *Objective:* Identify performance bottlenecks and verify 60 FPS budgets.
  - *Architecture:* Implement `Source/KanVerse_Core/Core/Profiler.hpp` with scoped RAII macros measuring execution durations of update, physics, and render passes down to microseconds.
  - *Verification:* Pressing `F3` toggles an in-game telemetry overlay rendering real-time rolling graphs of frame times and memory arena allocations.
- [ ] **Step 9.2: 3D Coordinate Axis Wireframes & Debug Bounds**
  - *Objective:* In-viewport visualization of bounding boxes, normals, and light cones.
  - *Architecture:* Implement dedicated debug line render pass streaming line vertices (`position`, `color`) with depth test enabled.
  - *Verification:* Viewport displays colored coordinate axes ($X=\text{Red}, Y=\text{Green}, Z=\text{Blue}$) and bounding boxes around all physical objects.
- [ ] **Step 9.3: Interactive 3D Transform Translation Gizmo**
  - *Objective:* Manipulate object positions directly in the 3D viewport using the mouse.
  - *Architecture:* Render translation gizmo handles (3 colored axis arrows) on selected nodes. Raycast against gizmo axes and project mouse delta onto world axes to reposition nodes live.
  - *Verification:* Clicking an object reveals transform arrows; dragging the red arrow translates the object along the X axis in real time.
- [ ] **Step 9.4: Built-In Editor Docking Mode & Dark Theme Inspector**
  - *Objective:* Full in-engine level editing mode toggleable with a hotkey.
  - *Architecture:* Implement editor state toggle (`F1`). When active, unlock mouse cursor, display Scene Hierarchy panel on the left, and Node Inspector panel on the right with dark theme styling (`#1E1E1E`).
  - *Verification:* Toggling editor mode enables mouse selection of scene nodes; modifying transform numbers in the inspector moves objects in the viewport.

---

## Phase 10: Advanced Simulation: Voxel Fire Propagation, Particles & Puzzles

- [ ] **Step 10.1: Instanced GPU Particle System Pipeline**
  - *Objective:* Render thousands of dynamic particles with a single draw call.
  - *Architecture:* Implement `Source/KanVerse_Core/Systems/ParticleEmitter.hpp/.cpp`. Store particle state (position, velocity, age, color, scale). Stream per-instance transforms to an instanced quad shader (`Particle.metal`).
  - *Verification:* Explosions and muzzle flashes spawn bursts of 2,000 particles that disperse, fade, and terminate cleanly at locked 60 FPS.
- [ ] **Step 10.2: Grid-Based Voxel Fire Propagation System**
  - *Objective:* Combustible materials catching fire, burning, spreading, and collapsing.
  - *Architecture:* Implement `Source/KanVerse_Core/Systems/FireSystem.hpp/.cpp`. Maintain a 3D spatial voxel grid tracking fuel, temperature, and combustion states for flammable objects (wooden crates, wall beams). Apply thermal diffusion:
  $$\Delta T_i = \sum_{j \in \text{neighbors}} k \cdot (T_j - T_i) \cdot \Delta t$$
  Ignited voxels spawn fire particles and localized flickering dynamic point lights.
  - *Verification:* Lighting one corner of a wooden crate causes fire to spread naturally across adjacent wood structures, burning fuel and leaving charred remnants.
- [ ] **Step 10.3: Interactive Trigger Volumes (`Area3D`) & Puzzle Switches**
  - *Objective:* Logic-driven gameplay puzzle mechanisms.
  - *Architecture:* Implement `Area3D` node triggering `on_body_entered` and `on_body_exited` signals. Build pressure plate nodes and interactive lever nodes.
  - *Verification:* The player pushes a heavy physics crate onto a floor plate; the switch triggers an adjacent security gate to slide open with audio and visual feedback.

---

## Phase 11: Tactical Combat, Weapon Ballistics, Recoil & Vehicle Physics

- [ ] **Step 11.1: Weapon Viewmodel, Procedural Sway & Recoil**
  - *Objective:* Authentic first-person shooting feel (Call of Duty style).
  - *Architecture:* Render first-person weapon mesh in foreground pass. Apply procedural position lag and sway based on mouse velocity and movement walking bob. Implement procedural recoil kickback with spring-damper recovery.
  - *Verification:* Moving and looking swills the weapon naturally; firing triggers upward kickback and smooth recovery.
- [ ] **Step 11.2: Ballistic Raycast Hit Detection & Surface Impact FX**
  - *Objective:* High-impact tactical gunplay with instant feedback.
  - *Architecture:* Firing casts a high-speed ballistic ray from camera center. Calculate hit points; spawn surface-specific impact particles (sparks on metal, dust on concrete, splinters on wood) and place persistent bullet decal marks.
  - *Verification:* Shooting walls leaves bullet hole decals, emits spark particles, and plays localized impact sounds.
- [ ] **Step 11.3: Reactive Enemy AI & Finite State Machine (FSM)**
  - *Objective:* Hostile AI entities that patrol, detect the player, take cover, and attack.
  - *Architecture:* Implement `AIEnemy` node with FSM states: `Patrol`, `Alert`, `Attack`, `TakeCover`. Use raycast vision cones to detect line of sight to player; navigate via 3D waypoint graphs.
  - *Verification:* Enemy guards patrol paths; upon spotting the player, they take cover behind crates and return fire with telegraphed bursts.
- [ ] **Step 11.4: Raycast Vehicle Physics Simulation (GTA Style)**
  - *Objective:* Responsive open-world vehicle driving and handling.
  - *Architecture:* Implement `Vehicle3D` using a 4-wheel raycast suspension model. Calculate downward suspension spring forces, tire friction (longitudinal acceleration/braking and lateral cornering grip), and steering angle interpolation.
  - *Verification:* Approaching a parked vehicle and pressing `F` enters the car; camera transitions to third-person driving chase mode with smooth acceleration, drifting, and braking.

---

## Phase 12: Production Level Assembly & Full Mission Gameplay Loop

- [ ] **Step 12.1: Open Urban / Compound Level Environment Assembly**
  - *Objective:* Unify all engine systems into a complete, seamless multi-zone sandbox.
  - *Architecture:* Author master `Level0.scene` containing:
  - Open streets with drivable paths and parked vehicles (GTA style).
  - Multi-story interior buildings with cover lanes, destructible crates, and enemy patrols (Call of Duty style).
  - Elevated rooftops with moving platforms, bounce pads, and puzzle switches (Mario style).
  - *Verification:* The player seamlessly drives down the street, exits the car, fights through a building, and platform-jumps across rooftops with stable 60 FPS performance.
- [ ] **Step 12.2: Objective Manager & Complete Game Loop**
  - *Objective:* Full game progression with clear objectives and win/loss states.
  - *Architecture:* Implement `MissionManager` tracking sequential objectives:
  1. *Infiltrate the Compound.*
  2. *Burn the Evidence Crate with Fire.*
  3. *Solve the Rooftop Security Switch Puzzle.*
  4. *Eliminate the Enemy Commander.*
  5. *Escape via Getaway Vehicle.*
  Handle player health depletion, death screen, checkpoint reloading, and mission victory screen.
  - *Verification:* The user plays through the complete mission loop from title screen to victory screen without crashes or progression blockers.

---

## Phase 13: Engine Optimization, Draw Call Batching & Standalone App Deployment

- [ ] **Step 13.1: Frustum Culling & Bounding Sphere Testing**
  - *Objective:* Eliminate rendering overhead for objects outside camera view.
  - *Architecture:* Extract 6 frustum planes from camera View-Projection matrix. Test object bounding spheres against frustum planes; discard culled objects before CPU command encoding.
  - *Verification:* Looking away from complex urban areas drops active draw calls by over 70% with zero visual popping.
- [ ] **Step 13.2: Static Mesh Batching & Instanced Draw Calls**
  - *Objective:* Maximize GPU throughput by minimizing pipeline state changes.
  - *Architecture:* Consolidate static level geometry into shared vertex/index buffers. Batch identical mesh instances into single `drawIndexedPrimitives:instanceCount:` calls.
  - *Verification:* Scene renders tens of thousands of objects in fewer than 50 total draw calls per frame.
- [ ] **Step 13.3: Standalone macOS Release Application Bundle (`.app`)**
  - *Objective:* Package engine and game into a self-contained production binary.
  - *Architecture:* Configure Xcode Release build with `-O3` compiler optimizations, Link-Time Optimization (LTO), and dead-code stripping. Bundle all compiled shaders, textures, audio files, and scenes into `Contents/Resources/`.
  - *Verification:* The exported `KanVerse_Kreator.app` launches independently from Finder on any compatible Mac without developer tools installed, running the full game smoothly.
