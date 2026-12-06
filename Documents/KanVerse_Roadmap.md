# Master Engineering Roadmap: Vertical Game Engine & Game Project

A comprehensive, zero-dependency architectural roadmap designed for vertical-slice development on macOS (Metal / Cocoa) using Xcode and an AI agent CLI workflow (`agy` + Xcode MCP). 

Each phase is strictly vertical: every step yields an immediately runnable native application verifying that subsystem visually or functionally.

---

## Architectural Principles & Workflow Rules

1. **Pure Vertical Slices:** No abstract modules written in isolation. Every single step must be wired directly into the engine's main executable and verified via runtime execution.
2. **Zero Runtime Dependencies:** No external third-party libraries (no SDL, GLFW, GLM, ImGui, or Boost). Memory, SIMD math, RHI, geometry, typography, UI, and audio run on native Apple frameworks (`Metal`, `AppKit`, `CoreAudio`) and custom C++20 implementations.
3. **Multi-Platform Scope:** While initially targeting macOS with Metal, the Platform Abstraction Layer (PAL) and Render Hardware Interface (RHI) must strictly isolate OS and graphics API details so that Windows, Linux, Vulkan, and OpenGL backends can be added cleanly later.
4. **Agentic Workflow Division:**
   - **Architect (Chat):** Interface design, data layouts, header specifications, and prompt authoring.
   - **Worker (`agy` CLI):** Executes hyper-targeted prompts, edits designated files, compiles via Xcode MCP, and launches the target.
   - **Token Discipline:** Reset session (`/clear`) in `agy` after every completed step to prevent context accumulation.
5. **Final Target Product:** A hybrid 3D Action-Adventure Game combining:
   - **GTA Style:** Open streets, drivable vehicles, urban layout.
   - **Call of Duty Style:** Tight FPS shooting mechanics, weapon handling, recoil, indoor cover combat, intelligent enemy AI.
   - **Mario Style:** Kinematic platforming, precise jump physics, moving platforms, puzzle switches, interactive environmental triggers.
   - **Interactive Simulation:** Dynamic grid-based fire spread, particle systems, and rigid-body physical destruction.

---

## Phase 0: Workspace, Version Control & Toolchain Bootstrap

### Step 0.1: Git Repository & Workspace Scaffold
- **Objective:** Establish the clean repository foundation and native Xcode project structure.
- **Components:**
  - Git repository initialization with strict `.gitignore` for macOS and Xcode (`DerivedData`, `.DS_Store`, `xcuserdata`, `.build`).
  - Source directory layout:
    ```text
    ProjectRoot/
    ├── Assets/
    │   ├── Shaders/
    │   ├── Textures/
    │   ├── Models/
    │   └── Audio/
    ├── Source/
    │   ├── Core/
    │   ├── Platform/
    │   │   └── Mac/
    │   ├── RHI/
    │   │   └── Metal/
    │   ├── Scene/
    │   ├── Systems/
    │   └── Main.mm
    └── Docs/
        └── ARCHITECTURE.md
    ```
- **Xcode Configuration:** Native macOS `App` target, C++20 language standard, Objective-C++ (`.mm`) compilation enabled, Automatic Reference Counting (ARC) enabled. No CMake files.
- **Verification:** Clean build via Xcode MCP with zero errors and zero warnings.

### Step 0.2: Native Cocoa Window & Application Lifecycle
- **Objective:** Open a native macOS desktop window driven entirely by programmatic AppKit code without storyboards or XIBs.
- **Components:**
  - `Source/Platform/Mac/MacWindow.h/.mm`: Cocoa window wrapper wrapping `NSWindow`.
  - Resolution: 1280x720 windowed, centered on screen.
  - Window style mask: `NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable`.
  - `Source/Main.mm`: Implements `NSApplicationDelegate` with programmatic initialization:
    - Sets activation policy to `NSApplicationActivationPolicyRegular`.
    - Handles `applicationShouldTerminateAfterLastWindowClosed: YES`.
    - Spawns and displays the window on startup.
- **Verification:** Running the application opens a clean 1280x720 native window that closes and terminates the process when the red close button is clicked.

---

## Phase 1: Core Subsystems & Graphics Hardware Interface (RHI)

### Step 1.1: Zero-Allocation Logger & High-Resolution Clock
- **Objective:** Establish deterministic runtime timing and diagnostic output with zero heap allocations during the game loop.
- **Components:**
  - `Source/Core/Logger.hpp/.cpp`: Compile-time formatted logging macros (`LOG_INFO`, `LOG_WARN`, `LOG_ERROR`) writing to `stdout`/`stderr` using stack-allocated buffers.
  - `Source/Core/Clock.hpp/.cpp`: Monotonic high-resolution timer wrapping macOS `mach_absolute_time` and `mach_timebase_info`:
    - Tracks raw time, elapsed seconds, frame delta time ($\Delta t$).
    - Computes smoothed frames-per-second (FPS) over a rolling 60-frame window.
- **Verification:** Console outputs engine initialization messages and logs current frame count and FPS once per second without memory growth.

### Step 1.2: Metal Device & Swapchain Initialization
- **Objective:** Bring up the graphics device and clear the native window with dynamic color cycling.
- **Components:**
  - `Source/RHI/Metal/MetalDevice.hpp/.mm`: Wraps default system `id<MTLDevice>` and creates an `id<MTLCommandQueue>`.
  - `Source/RHI/Metal/MetalSwapchain.hpp/.mm`: Integrates `CAMetalLayer` as the window's content view layer:
    - Configured for `MTLPixelFormatBGRA8Unorm`.
    - Retrieves next drawable surface each frame.
  - Master loop hook: Encodes a render pass with `MTLLoadActionClear` and `MTLStoreActionStore`.
- **Verification:** Launching the app displays an animated color-cycling background (e.g., sine-wave RGB oscillating over time) rendered directly via Metal.

### Step 1.3: Linear Frame Arena & Permanent Memory Allocators
- **Objective:** Eliminate runtime heap allocations (`malloc`, `free`, `new`, `delete`) during frame updates.
- **Components:**
  - `Source/Core/Memory/LinearArena.hpp/.cpp`: Contiguous memory block with bump pointer:
    - `allocate(size, alignment)`: Fast pointer bump with cache-line alignment.
    - `reset()`: Resets allocation offset back to 0 at the end of every frame (Transient Arena).
  - `Source/Core/Memory/PoolAllocator.hpp`: Fixed-size chunk allocator for fast entity/node allocation.
  - Global `MemoryContext` managing:
    - 512 MB Persistent Arena (assets, scenes, persistent state).
    - 64 MB Transient Arena (per-frame command buffers, scratch math).
- **Verification:** Startup sanity check logs total reserved and committed memory metrics to console. End-of-frame assertion proves transient arena offset returns to 0 every tick.

---

## Phase 2: Math Engine, Mesh Buffers & First 3D Primitives

### Step 2.1: SIMD Column-Major Math Foundations
- **Objective:** Provide a fast, self-contained 3D linear algebra library without external dependencies.
- **Components:**
  - `Source/Core/Math/MathTypes.hpp`:
    - `Vec2`, `Vec3`, `Vec4`: Vector math with dot product, cross product, normalization, and linear interpolation (`lerp`).
    - `Mat4x4`: 4x4 column-major matrix with identity, multiplication, translation, rotation (axis-angle), and non-uniform scaling.
    - Matrix projections: `perspective(fov_y, aspect, z_near, z_far)` and `orthographic(left, right, bottom, top, near, far)`.
    - View matrix: `look_at(eye, target, up)`.
    - `Quat`: Quaternion operations for gimbal-lock-free 3D rotations, slerp, and conversion to `Mat4x4`.
- **Verification:** Compile-time `static_assert` tests and runtime assertions verifying matrix inverse identity, vector orthogonality, and quaternion rotation transforms.

### Step 2.2: RHI Vertex Buffers & Metal Shaders
- **Objective:** Compile GPU shaders and stream vertex geometry from memory to the screen.
- **Components:**
  - `Assets/Shaders/Basic.metal`: Metal Shading Language (MSL) vertex and fragment shaders accepting position (`float3`) and color (`float4`).
  - `Source/RHI/Metal/MetalBuffer.hpp/.mm`: Wraps `id<MTLBuffer>` with CPU-to-GPU data streaming.
  - `Source/RHI/Metal/MetalPipeline.hpp/.mm`: Compiles `MTLRenderPipelineState` with vertex descriptors defining interleaved vertex layout.
  - Mesh representation: Interleaved vertex array containing position and color.
- **Verification:** A colored 2D triangle or quad renders cleanly in the center of the native window.

### Step 2.3: 3D Geometry Generators & Depth-Stencil Buffer
- **Objective:** Enable full 3D rendering with correct front-to-back depth sorting.
- **Components:**
  - Depth buffer setup: Configures `MTLPixelFormatDepth32Float` on swapchain with an allocated depth texture.
  - Depth-stencil state: `id<MTLDepthStencilState>` configured with depth-write enabled and `MTLCompareFunctionLess`.
  - `Source/Systems/GeometryGenerator.hpp/.cpp`: Procedural mesh generation algorithms:
    - Unit Cube (vertices, normals, colors, indices).
    - Grid/Plane floor mesh.
    - UV Sphere mesh.
- **Verification:** A 3D colored cube spins continuously in perspective view, occluding its own back faces properly with no z-fighting or inversion artifacts.

---

## Phase 3: Spatial Node Hierarchy & 3D Camera System

### Step 3.1: Hierarchical Node Tree & Dirty-Flag Transform Solver
- **Objective:** Create the core data-driven spatial structure that will govern all engine entities.
- **Components:**
  - `Source/Scene/Node.hpp/.cpp`: Base entity class:
    - Tree pointers: `parent`, `first_child`, `next_sibling`.
    - Lifecycle hooks: `on_enter_tree()`, `on_ready()`, `on_process(float dt)`, `on_exit_tree()`.
  - `Source/Scene/Node3D.hpp/.cpp`: Spatial node inheriting `Node`:
    - Local transform: `Vec3 position`, `Quat rotation`, `Vec3 scale`.
    - Cached `Mat4x4 world_matrix`.
    - Dirty flag: Marks local transform changes and recursively invalidates children's world matrices.
    - World matrix resolution:
      $$\text{World}_{\text{child}} = \text{World}_{\text{parent}} \times \text{Local}_{\text{child}}$$
- **Verification:** A parent node orbits in 3D space with a child node offset from it; the child tracks the parent's rotation and translation correctly on screen.

### Step 3.2: Camera3D Node & Perspective Projection
- **Objective:** Separate the rendering perspective from the world origin into a dedicated spatial node.
- **Components:**
  - `Source/Scene/Camera3D.hpp/.cpp`: Node inheriting `Node3D`:
    - Projection parameters: Field of View (FOV), Aspect Ratio, Near Clip ($0.1\text{m}$), Far Clip ($1000.0\text{m}$).
    - View Matrix: Derived from the inverse of the camera's own world matrix:
      $$\text{View} = \text{World}_{\text{camera}}^{-1}$$
    - Projection Matrix: Perspective matrix recalculation on window resize events.
- **Verification:** Moving and rotating the `Camera3D` node in code changes the viewpoint rendering multiple stationary cubes placed throughout 3D space.

### Step 3.3: Native Input System (Keyboard & Mouse Deltas)
- **Objective:** Capture direct user input with high precision and zero OS repeat delay.
- **Components:**
  - `Source/Platform/Mac/MacInput.mm`: Intercepts raw macOS `NSEvent` calls:
    - Key down / key up states stored in a contiguous 256-boolean lookup array.
    - Raw mouse delta tracking (`deltaX`, `deltaY`).
    - Mouse cursor capture and lock mode (`CGAssociateMouseAndMouseCursorPosition(false)` and `CGDisplayHideCursor`).
  - `Source/Core/Input.hpp`: Static query API:
    - `Input::is_key_pressed(KeyCode code)`
    - `Input::is_key_just_pressed(KeyCode code)`
    - `Input::get_mouse_delta()`
- **Verification:** Moving the mouse logs delta coordinates to console, and pressing keys triggers instant discrete state changes without text-input delay.

### Step 3.4: First-Person Controller (FPS Camera Node)
- **Objective:** Provide full real-time 60 FPS first-person navigation around the 3D environment.
- **Components:**
  - `Source/Scene/FPSController.hpp/.cpp`: Script node inheriting `Node3D` and driving a child `Camera3D`:
    - WASD movement: Moves along horizontal forward and right planar vectors.
    - Space/Shift: Vertical translation or sprint multiplier.
    - Mouse look: Yaw (horizontal) and pitch (vertical) rotation clamped to $\pm 89^\circ$ to prevent camera flipping.
- **Verification:** The user navigates freely through the 3D scene using mouse look and WASD keys with smooth, responsive first-person movement.

---

## Phase 4: Textures, Materials & Multi-Light Rendering

### Step 4.1: Texture Loading & Metal Sampler States
- **Objective:** Map 2D texture images onto 3D surfaces with proper filtering and mipmapping.
- **Components:**
  - `Source/RHI/Metal/MetalTexture.hpp/.mm`: Wraps `id<MTLTexture>` with upload buffers.
  - `Source/Platform/Mac/ImageLoader.mm`: Zero-dependency image decoder using macOS `CoreGraphics` / `ImageIO` to extract uncompressed 32-bit RGBA pixel arrays from PNG/TGA files.
  - Sampler State: `id<MTLSamplerState>` supporting linear filtering, nearest neighbor, and clamp/repeat wrap modes.
- **Verification:** The 3D cube and a large ground plane render with high-resolution checkerboard and grid textures applied.

### Step 4.2: Directional Lighting & Phong/Blinn-Phong Shading
- **Objective:** Implement physical surface lighting with ambient, diffuse, and specular components.
- **Components:**
  - Vertex attributes updated: `position`, `normal`, `uv`, `color`.
  - `Assets/Shaders/Phong.metal`:
    - Ambient lighting calculation.
    - Diffuse reflection using Lambertian cosine law:
      $$I_{\text{diffuse}} = \max(0.0, \mathbf{N} \cdot \mathbf{L})$$
    - Specular highlights using Blinn-Phong half-angle vector:
      $$\mathbf{H} = \frac{\mathbf{L} + \mathbf{V}}{\|\mathbf{L} + \mathbf{V}\|}, \quad I_{\text{spec}} = (\max(0.0, \mathbf{N} \cdot \mathbf{H}))^{\text{shininess}}$$
  - Lighting uniform buffer passing light direction, color, camera position, and material specular properties.
- **Verification:** Surface brightness and specular highlights react dynamically as the player moves around 3D geometry under a simulated sun.

### Step 4.3: Multiple Dynamic Lights & Point Light Attenuation
- **Objective:** Support localized light sources with distance-based falloff.
- **Components:**
  - Light structure supporting up to 16 dynamic lights:
    ```cpp
    struct PointLightData {
        Vec3 position;
        float intensity;
        Vec3 color;
        float radius;
    };
    ```
  - Attenuation formula in fragment shader:
    $$\text{Atten} = \max\left(0.0, 1.0 - \frac{\text{dist}}{\text{radius}}\right)^2$$
- **Verification:** Three moving point lights (red, green, blue) cast distinct colored illumination and shadows against the floor and nearby objects.

### Step 4.4: Custom Framebuffers & Off-Screen Render Targets
- **Objective:** Render complete scenes into off-screen textures for post-processing and in-world displays.
- **Components:**
  - `Source/RHI/Metal/MetalFramebuffer.hpp/.mm`: Encapsulates custom color and depth texture attachments.
  - Multi-pass rendering pipeline:
    - Pass 1: Render the 3D scene from a security camera viewpoint into an off-screen framebuffer.
    - Pass 2: Bind that off-screen texture onto a 3D monitor screen mesh within the main game scene.
- **Verification:** The player walks up to a 3D in-game television monitor displaying a live, real-time security camera feed of another part of the room (picture-in-picture).

---

## Phase 5: Asset Management & Scene Serialization

### Step 5.1: Asset Registry & Memory Caching
- **Objective:** Centralize asset ownership to ensure zero duplicate GPU allocations for shared models and textures.
- **Components:**
  - `Source/Systems/AssetManager.hpp/.cpp`:
    - 64-bit hashed ID handle system (`AssetHandle`).
    - Cache tables for `MeshBuffer`, `Texture2D`, and `Material`.
    - Reference counting and lifetime tracking.
- **Verification:** Spawning 100 identical textured cubes consumes GPU memory for only a single mesh buffer and a single texture instance.

### Step 5.2: Wavefront OBJ 3D Model Parser
- **Objective:** Load external 3D models directly without heavy third-party parsing dependencies.
- **Components:**
  - `Source/Systems/OBJLoader.hpp/.cpp`: Zero-dependency parser reading ASCII `.obj` files:
    - Parses `v` (positions), `vn` (normals), `vt` (UVs), and `f` (faces).
    - Unrolls indexed polygonal faces into flat triangulated vertex arrays.
    - Computes missing vertex normals via cross products of face edges when omitted.
- **Verification:** A detailed 3D mesh (e.g., a weapon, vehicle body, or architectural prop) loads from disk and renders correctly with textures and lighting.

### Step 5.3: Text-Based Scene Serialization (.scene)
- **Objective:** Decouple world design from compiled C++ code using declarative scene files.
- **Components:**
  - `Source/Scene/SceneSerializer.hpp/.cpp`:
    - Human-readable declarative format defining nodes, hierarchies, transform values, and attached asset handles:
      ```text
      Node3D "House_Root" pos=[0,0,0] rot=[0,0,0,1] scale=[1,1,1]
        MeshInstance "Wall_North" mesh="Meshes/Wall.obj" mat="Mats/Brick" pos=[0,0,5]
        MeshInstance "Wall_South" mesh="Meshes/Wall.obj" mat="Mats/Brick" pos=[0,0,-5]
        PointLight "CeilingLight" color=[1,0.9,0.7] intensity=5.0 radius=12.0 pos=[0,3,0]
      ```
    - In-engine parser constructing the live node tree dynamically on startup.
- **Verification:** The engine launches with an empty scene, loads `Level0.scene` from disk, and populates a complete multi-room architectural space with zero hardcoded node setup in C++.

---

## Phase 6: Physics Engine & Collision Detection

### Step 6.1: Bounding Volumes & Raycasting
- **Objective:** Provide fast intersection queries for gameplay interactions, shooting, and spatial culling.
- **Components:**
  - `Source/Physics/AABB.hpp`: Axis-Aligned Bounding Box with min/max bounds and box-box overlap tests.
  - `Source/Physics/Sphere.hpp`: Bounding sphere intersection tests.
  - `Source/Physics/Ray.hpp/.cpp`: Ray structure:
    - Ray-versus-AABB slab method intersection test.
    - Ray-versus-Sphere analytical quadratic test.
    - Returns intersection point, distance $t$, and surface normal vector.
- **Verification:** Clicking the left mouse button casts a ray from the camera crosshair; hitting any object in the scene triggers an immediate visual hit highlight and normal-aligned impact marker.

### Step 6.2: Static World Geometry & Character Capsule Collision
- **Objective:** Prevent the player from clipping through walls, floors, and architectural obstacles.
- **Components:**
  - `Source/Physics/Capsule.hpp`: Vertical character collision capsule defined by radius and cylinder height.
  - Collision response pipeline:
    - Broadphase AABB overlap queries.
    - Narrowphase capsule-versus-box penetration depth and minimum translation vector (MTV) calculation.
    - Position correction resolving penetrations without stickiness or wall-climbing bugs.
- **Verification:** The player walks around the indoor house environment, collides firmly with walls and door frames, and slides smoothly along walls when walking at an angle.

### Step 6.3: Gravity, Jumping & Kinematic Platforming (Mario Mechanics)
- **Objective:** Implement responsive, deterministic jumping and moving platform mechanics.
- **Components:**
  - `Source/Physics/KinematicBody.hpp/.cpp`:
    - Downward gravitational acceleration with terminal velocity clamping.
    - Ground check raycasts detecting contact with surfaces below feet.
    - Upward jump impulse calculation.
    - Moving platform attachment: When standing on a moving kinematic platform, the player inherits the platform's velocity and moves along with it.
- **Verification:** The player jumps across gaps between elevated blocks, lands on a horizontally moving floating platform, and rides it smoothly across a chasm without sliding off.

### Step 6.4: Rigid Body Dynamics & Impulse Physics Solver
- **Objective:** Allow dynamic physical objects to react to forces, gravity, and player collisions.
- **Components:**
  - `Source/Physics/RigidBody.hpp/.cpp`:
    - Physical properties: mass, inverse mass, center of mass, linear velocity, angular velocity, restitution (bounciness), friction.
    - Numerical integration: Semi-implicit Euler integration updating positions and velocities.
    - Collision impulse solver resolving linear and rotational momentum transfers on contact.
- **Verification:** Walking into or shooting small physics crates on tables sends them tumbling realistically across the floor, bouncing off walls, and settling with friction.

---

## Phase 7: Audio Engine & 3D Spatial Sound

### Step 7.1: Native Audio Pipeline (CoreAudio / AudioToolbox)
- **Objective:** Output multi-channel audio directly through native macOS audio APIs with low latency.
- **Components:**
  - `Source/Audio/AudioDevice.hpp/.mm`: Audio hardware setup utilizing `AudioQueue` or `AudioUnit` directly.
  - `Source/Audio/WAVLoader.hpp/.cpp`: In-engine zero-dependency parser for 16-bit PCM uncompressed WAV files.
  - Thread-safe ring buffer streaming audio data to the output hardware callback.
- **Verification:** Pressing a test hotkey plays a clean, uncompressed sound effect (e.g., jump or footstep) instantly with zero audio popping, distortion, or latency.

### Step 7.2: 3D Spatial Audio & Positional Attenuation
- **Objective:** Position sound emitters in 3D space with distance falloff and stereo panning based on player head orientation.
- **Components:**
  - `Source/Audio/AudioListener.hpp`: Tracks camera world position, forward vector, and up vector.
  - `Source/Audio/AudioSourceNode.hpp/.cpp`: Spatial audio node in the scene tree:
    - Computes relative angle $\theta$ between sound source and listener orientation for stereo panning:
      $$\text{Pan}_{\text{left}} = \frac{1.0 - \sin\theta}{2}, \quad \text{Pan}_{\text{right}} = \frac{1.0 + \sin\theta}{2}$$
    - Distance attenuation applying inverse-square law with maximum roll-off clamp.
- **Verification:** A radio or generator prop placed in the room sounds progressively louder as the player walks toward it, and pans from the left ear to the right ear as the player circles around it.

---

## Phase 8: Typography, 2D UI System & HUD

### Step 8.1: Bitmap / Signed Distance Field (SDF) Font Renderer
- **Objective:** Render crisp, resolution-independent typography on top of the 3D scene.
- **Components:**
  - `Source/UI/FontAtlas.hpp/.cpp`: Pre-baked bitmap or Signed Distance Field font atlas descriptor parsing character glyph bounds and kerning tables.
  - `Assets/Shaders/FontSDF.metal`: Fragment shader evaluating distance fields for anti-aliased text rendering at arbitrary scales.
  - Dynamic 2D mesh generator converting ASCII strings into textured quads.
- **Verification:** Text overlays render crisply at any window scale, displaying dynamic coordinates, frame timings, and player statistics on screen.

### Step 8.2: 2D Orthographic UI Layout Framework
- **Objective:** Provide a structured 2D hierarchy for menus, buttons, health bars, and HUD overlays.
- **Components:**
  - `Source/UI/UIElement.hpp/.cpp`: 2D UI element with anchoring presets (TopLeft, TopRight, Center, BottomLeft, Stretch).
  - UI widgets:
    - `UIImage`: Textured 2D panel with 9-slice border support.
    - `UIProgressBar`: Health and stamina fill bars with dynamic percentage width.
    - `UIButton`: Interactive button with hover, pressed, and normal states handling mouse clicks.
- **Verification:** An interactive HUD overlays the game screen displaying a working health bar, ammunition counter, targeting crosshair, and a toggleable pause menu.

---

## Phase 9: In-Engine World Editor, Theme & Performance Profiler

### Step 9.1: Real-Time Performance Profiler & Telemetry Overlay
- **Objective:** Identify performance bottlenecks across CPU ticks and GPU passes in real time.
- **Components:**
  - `Source/Core/Profiler.hpp`: Scoped instrumentation macro (`PROFILE_SCOPE("PassName")`) measuring execution duration down to microseconds.
  - `Source/UI/TelemetryOverlay.hpp/.cpp`:
    - Renders rolling graphs of frame times, physics ticks, and render pass times.
    - Displays active memory consumption for the persistent and transient memory arenas.
- **Verification:** Pressing `F3` toggles an in-game telemetry display showing live microsecond timing graphs and memory allocations.

### Step 9.2: 3D Gizmos & Interactive Transform Handles
- **Objective:** Allow spatial manipulation of objects directly in the 3D viewport.
- **Components:**
  - Wireframe rendering pass drawing coordinate axes (X=Red, Y=Green, Z=Blue) and bounding box outlines.
  - Interactive 3D translation gizmo:
    - Raycasts against gizmo axis cylinders.
    - Dragging along an axis projects mouse deltas onto that world axis to translate selected nodes in real time.
- **Verification:** Clicking an object in the world displays transform handles that can be dragged with the mouse to reposition the object in 3D space.

### Step 9.3: Editor Docking Panels & Dark Theme
- **Objective:** Provide a complete in-engine world authoring environment toggleable via hotkey.
- **Components:**
  - Editor shell with consistent dark theme styling (`#1E1E1E` background, `#2D2D2D` panels, `#007ACC` highlights).
  - **Scene Hierarchy Panel:** Interactive tree view listing all active nodes, allowing selection, parenting, and deletion.
  - **Inspector Panel:** Displays selected node's properties (Transform values, Material IDs, Light intensities) with direct numerical text editing.
- **Verification:** Pressing the `Tab` or `F1` key unlocks the mouse cursor and opens the editor interface; selecting a cube in the hierarchy updates the inspector, and editing its transform moves it live in the viewport.

---

## Phase 10: Advanced Simulation & Visual FX (Fire, Particles & Puzzles)

### Step 10.1: Instanced Particle System Pipeline
- **Objective:** Render thousands of dynamic visual effect particles with minimal draw calls.
- **Components:**
  - `Source/Systems/ParticleEmitter.hpp/.cpp`:
    - Particle state array: position, velocity, acceleration, color, size, lifetime, age.
    - GPU Instancing: Single draw call streaming an array of per-instance transform and color buffers to an instanced quad shader (`Assets/Shaders/Particle.metal`).
  - Particle presets: Muzzle flash, smoke puff, impact spark bursts.
- **Verification:** Firing a weapon or detonating an explosive spawns thousands of colored particles that emit outward, react to gravity, fade in opacity, and cleanly expire.

### Step 10.2: Grid-Based Fire Propagation System
- **Objective:** Simulate combustible materials that catch fire, burn, propagate, and disintegrate.
- **Components:**
  - `Source/Systems/FireSystem.hpp/.cpp`:
    - 3D spatial voxel grid tracking temperature, fuel level, and combustion state for flammable objects (wood walls, crates, furniture).
    - Thermal transfer formula:
      $$\Delta T_i = \sum_{j \in \text{neighbors}} k \cdot (T_j - T_i) \cdot \Delta t$$
    - Ignition threshold: When a cell's temperature exceeds threshold, it catches fire, emits smoke/fire particles, flickers a localized dynamic point light, and consumes fuel until the geometry collapses.
- **Verification:** Lighting one corner of a wooden house causes the fire to spread naturally across adjacent walls and beams, eventually destroying the structure with falling ember particles.

### Step 10.3: Puzzle Mechanics & Interactive Triggers
- **Objective:** Build physical environment puzzles requiring logic and spatial interaction.
- **Components:**
  - `Source/Scene/Area3D.hpp`: Trigger volume firing `on_body_entered` and `on_body_exited` callbacks.
  - Puzzle elements:
    - Pressure Plate: Sinks under physical weight (player or physics crate), sending an activation signal.
    - Interactive Switch / Lever: Activates when the player looks at it and presses `E`.
    - Sliding Door / Moving Gate: Interpolates smoothly between closed and open transforms upon receiving trigger signals.
- **Verification:** The player pushes a heavy crate onto a weighted floor switch, which triggers an adjacent security gate to slide open with accompanying sound effects and indicator lights.

---

## Phase 11: Gameplay Systems & Combat (GTA / Call of Duty Hybrid)

### Step 11.1: Weapon Framework, Ballistics & Recoil
- **Objective:** Deliver tactical first-person shooting mechanics with realistic feedback.
- **Components:**
  - `Source/Gameplay/Weapon.hpp/.cpp`:
    - Weapon properties: Fire rate, magazine capacity, reload time, damage, bullet spread cone, range.
    - First-person weapon viewmodel rendering with procedural sway based on mouse velocity and movement walking bob.
    - Recoil model: Generates upward and horizontal procedural camera recoil kick with smooth recovery interpolation.
    - Ballistic raycast hit detection: Computes bullet trajectory, checks material hit tags, spawns surface-specific impact particles, and leaves persistent bullet decal marks.
- **Verification:** Firing the weapon triggers authentic viewmodel recoil, muzzle flash particles, shell casing ejection, spatial gunfire audio, and surface impact decals.

### Step 11.2: AI Entities, State Machines & Combat Behavior
- **Objective:** Implement hostile enemy guards that patrol, detect the player, take cover, and attack.
- **Components:**
  - `Source/Gameplay/AIEnemy.hpp/.cpp`:
    - Finite State Machine (FSM): `Patrol`, `Investigate`, `Combat_Attack`, `Combat_TakeCover`, `Dead`.
    - Vision cone calculation: Raycast-checked Field of View testing direct line-of-sight against the player.
    - Navigation: 3D waypoint navigation grid with obstacle steering and cornering.
    - Combat actions: Aiming, shooting bursts at the player, taking cover behind walls when health drops.
- **Verification:** Enemy guards walk along patrol routes; upon spotting the player, they take aim, shout an alert, seek cover behind crates, and fire dynamic rounds at the player.

### Step 11.3: Vehicle Simulation & Entry/Exit Mechanics
- **Objective:** Provide responsive open-world vehicle driving mechanics (GTA style).
- **Components:**
  - `Source/Gameplay/Vehicle.hpp/.cpp`:
    - Raycast suspension model: 4 raycasts cast downward from chassis corners computing spring suspension forces.
    - Longitudinal forces (throttle acceleration, brakes, reverse) and lateral forces (tire grip friction, drifting).
    - Steering angle interpolation.
  - Interaction transition:
    - Walking up to a vehicle door and pressing `F` smoothly fades or transitions the camera into third-person chase-cam mode behind the car.
    - Transfers WASD input from character controller to vehicle acceleration and steering.
    - Pressing `F` again ejects the player character back beside the driver door.
- **Verification:** The player walks through the city, enters a parked vehicle, drives it down the street with realistic tire suspension and corner drifting, and exits on command.

---

## Phase 12: Production Level Assembly & Full Game Integration

### Step 12.1: Open Urban / Platformer Compound Level
- **Objective:** Assemble all engine systems into a unified, seamless game environment.
- **Components:**
  - Comprehensive `.scene` descriptor defining:
    - **Urban Streets:** Drivable roadways with streetlights, parked cars, and obstacles.
    - **Infiltrated Compound:** Multi-story office and warehouse interiors with destructible wooden barriers, flammable furniture, and enemy guard patrols.
    - **Rooftop Platforming:** Elevated routes featuring jump pads, moving platforms, and weighted puzzle switches accessing high vantage points.
- **Verification:** The player drives down the street, steps out of the car, shoots through enemy guards in an interior hallway, solves a switch puzzle to reach the roof, and platform-jumps across towers with stable 60 FPS performance.

### Step 12.2: Objective Manager, Quest State & Complete Mission Loop
- **Objective:** Structure the gameplay experience into a complete, winnable mission with distinct objectives.
- **Components:**
  - `Source/Gameplay/MissionManager.hpp/.cpp`:
    - Objective tracker:
      1. *Infiltrate the Compound.*
      2. *Burn the Evidence Crate (utilizing the fire system).*
      3. *Solve the Rooftop Security Switch Puzzle.*
      4. *Eliminate the Guard Commander.*
      5. *Escape via the Getaway Vehicle.*
    - Game state transitions: Main Menu $\to$ Active Gameplay $\to$ Mission Complete / Player Death $\to$ Restart checkpoint.
- **Verification:** The player can play the full mission from initial start screen through every objective to the victory screen, with death triggers and checkpoint reloading functioning cleanly.

---

## Phase 13: Game Deployment, Optimization & Native Packaging

### Step 13.1: Profile-Guided Optimization & Draw Call Batching
- **Objective:** Maximize runtime throughput and eliminate frame drops on all supported Apple Silicon Macs.
- **Components:**
  - Frustum culling: Tests object bounding spheres against active camera frustum planes, rejecting off-screen draw calls before CPU encoding.
  - State sorting: Groups draw commands by pipeline state and material ID to eliminate redundant GPU pipeline binds.
  - Static mesh batching: Merges non-moving static level geometry into single consolidated vertex/index buffers.
- **Verification:** Viewport renders complex urban scenes with thousands of rendered objects while keeping total draw calls low and maintaining a locked 60+ FPS.

### Step 13.2: Standalone Release Application Bundle (.app)
- **Objective:** Package the entire engine and game into a self-contained macOS production binary.
- **Components:**
  - Xcode Release configuration:
    - Optimization flag `-O3` and Link-Time Optimization (LTO) enabled.
    - Symbol stripping and dead-code elimination.
  - macOS App Bundle layout:
    ```text
    MyGame.app/
    └── Contents/
        ├── Info.plist
        ├── PkgInfo
        ├── MacOS/
        │   └── MyGame (Compiled native binary)
        └── Resources/
            ├── AppIcon.icns
            ├── Shaders/
            ├── Textures/
            ├── Models/
            ├── Scenes/
            └── Audio/
    ```
  - Embedded resource path resolver locating asset directories relative to `[[NSBundle mainBundle] resourcePath]`.
- **Verification:** The `.app` bundle is moved out of the build folder onto the desktop or another Mac machine without developer tools installed; double-clicking launches the full game immediately in standalone mode.