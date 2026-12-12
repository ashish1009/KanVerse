# KanVerse Vertical-Slice Engineering Roadmap

This document is the master **100% vertical-slice execution plan** for the **KanVerse** engine, editor (`KanVerse_Kreator`), and flagship 3D game (`KanVerse_Battle`). Every phase yields a tangible, testable in-engine milestone verified inside the live running application on macOS Apple Silicon (C++23, Objective-C++ `.mm`, zero third-party bloat, strict 2-space indentation).

---

## Progress Overview

- [x] **Phase 0:** Workspace, Version Control & Platform Window Bootstrap
- [x] **Phase 1:** Core Subsystems, Memory Arenas & Metal Graphics Hardware Interface (RHI)
- [x] **Phase 2:** 3D Math Engine, Metal Shaders, Buffers & First 3D Perspective Mesh
- [x] **Phase 3:** Application Framework, Event Bus, LayerStack & Platform Layer
- [x] **Phase 4:** First-Person & Orbit Camera Subsystems with Smooth Input Integration
- [x] **Phase 5:** ECS Scene Graph, Task Scheduler, Scripting & Metal Forward/Shadow Rendering
- [x] **Phase 6:** ImGui Metal Docking, Custom Chrome, Welcome Screen & Viewport Host
- [x] **Phase 7:** Ray Picking, Interactive 3D Transform Gizmos & Scene Hierarchy Outliner
- [x] **Phase 8:** Inspector Panel, Undo/Redo Transaction History & Telemetry Profiler
- [x] **Phase 9:** Full 3D Physics Engine (`KanVerse_Physics`) & Multi-Mode Simulation
- [ ] **Phase 10:** Scene Serialization (`.kan`), Project Manager, Asset Pipeline & Shader Hot-Reload
- [ ] **Phase 11:** `KanVerse_Battle` Core: FPS/TPS Controller, Guardhouse Compound, Puzzles & Combat
- [ ] **Phase 12:** Environment Lighting, Procedural Skybox, Fog, HDR Bloom & Particle VFX
- [ ] **Phase 13:** Spatial Audio (`KanVerse_Audio`), Hazards, Behavior Tree AI & Levels 2–3
- [ ] **Phase 14:** Menus, Settings, `.kanpack` Runtime Export & Standalone `.app` Distribution

---

## Phase 0: Workspace, Version Control & Platform Window Bootstrap (Complete)

- [x] **Step 0.1:** Multi-Project Xcode Workspace (`KanVerse.xcworkspace` with `KanVerse_Core` & `KanVerse_Kreator`)
  - *Target:* `KanVerse.xcworkspace`, `Source/KanVerse_Core/KanVerse_Core.xcodeproj`, `Source/KanVerse_Kreator/KanVerse_Kreator.xcodeproj`
  - *Verification:* Both targets compile under `-std=c++23` and `-fobjc-arc` with zero third-party dependencies.
- [x] **Step 0.2:** Programmatic Cocoa Window (`IWindow` / `MacWindow` + `Main.mm` with `Cmd+Q` menu)
  - *Target:* `Source/KanVerse_Core/Include/KanVerse/Platform/Window.hpp`, `MacWindow.hpp/.mm`, `Source/KanVerse_Kreator/Source/Main.mm`
  - *Verification:* Centered `1280x720` native window opens with zero Storyboard/XIB and exits cleanly on close or `Cmd+Q`.

---

## Phase 1: Core Subsystems, Memory Arenas & Metal Graphics Hardware Interface (Complete)

- [x] **Step 1.1:** Zero-Allocation Diagnostic Logger
  - *Target:* `Source/KanVerse_Core/Include/KanVerse/Core/Logger.hpp`, `Source/KanVerse_Core/Source/Core/Logger.cpp`
  - *Verification:* Thread-safe `KV_LOG_TRACE`/`INFO`/`WARN`/`ERROR`/`FATAL` logs color-coded lines with `HH:MM:SS.mmm` timestamps using a 4096-byte stack buffer.
- [x] **Step 1.2:** Monotonic High-Resolution Clock & Frame Pacer
  - *Target:* `Source/KanVerse_Core/Include/KanVerse/Core/Clock.hpp`, `Source/KanVerse_Core/Source/Core/Clock.cpp`
  - *Verification:* `mach_absolute_time` + `wait_for_target_frame_rate(60.0)` locks live `KanVerse_Kreator` loop to $\Delta t \approx 16.67\text{ ms}$ (60.0 FPS).
- [x] **Step 1.3:** Linear Memory Arena (Transient Scratch Allocator)
  - *Target:* `Source/KanVerse_Core/Include/KanVerse/Core/Memory/LinearArena.hpp`, `Source/KanVerse_Core/Source/Core/Memory/LinearArena.cpp`
  - *Verification:* Per-frame `TransientFramePacket` emplaced at 64-byte alignment and reset to `0B` at frame end with zero heap allocations.
- [x] **Step 1.4:** Fixed-Size Pool Allocator (Persistent Subsystems)
  - *Target:* `Source/KanVerse_Core/Include/KanVerse/Core/Memory/PoolAllocator.hpp`, `Source/KanVerse_Core/Source/Core/Memory/PoolAllocator.cpp`
  - *Verification:* Intrusive free-list O(1) block allocation/free reuse verified at startup in `Main.mm`.
- [x] **Step 1.5:** Metal Device & Command Queue Initialization
  - *Target:* `MetalDevice.hpp/.mm`
  - *Verification:* Logs Apple Silicon GPU name, low-power/headless flags, and `maxBufferLength` on startup.
- [x] **Step 1.6:** `CAMetalLayer` & Swapchain Bridge
  - *Target:* `MetalSwapchain.hpp/.mm`
  - *Verification:* Attaches `CAMetalLayer` (`MTLPixelFormatBGRA8Unorm`, V-Sync, Retina `backingScaleFactor`) and acquires `CAMetalDrawable` every frame.
- [x] **Step 1.7:** Metal Render Pass & Dynamic Clear Color Cycling
  - *Target:* `MetalRenderer.hpp/.mm`
  - *Verification:* Window smoothly cycles RGB clear colors via $\sin^2(t)$ at locked 60 FPS.
- [x] **Step 1.8:** Metal Debug Validation & Pipeline Telemetry
  - *Target:* `MetalRenderer.mm`, `Source/KanVerse_Kreator/Source/Main.mm`
  - *Verification:* `addCompletedHandler:` logs CPU encode time ($< 0.2\text{ ms}$) and GPU execution time once per second with zero Metal validation errors.
- [x] **Step 1.9:** Phase 1 Subsystem Integration (`EngineContext`)
  - *Target:* `Source/KanVerse_Core/Include/KanVerse/Core/EngineContext.hpp`, `Source/KanVerse_Core/Source/Core/EngineContext.cpp`
  - *Verification:* `EngineContext` manages deterministic startup and reverse LIFO shutdown with zero leaked arena bytes or pool blocks.

---

## Phase 2: 3D Math Engine, Metal Shaders, Buffers & First 3D Perspective Mesh (Complete)

- [x] **Step 2.0:** Extract Graphics/Metal RHI into `KanVerse_Renderer` Module
  - *Target:* `Source/KanVerse_Renderer/KanVerse_Renderer.xcodeproj`, `Include/KanVerse/Renderer/IRenderer.hpp`, `Include/KanVerse/Renderer/Metal/*`, `Source/Metal/*`
  - *Verification:* `KanVerse_Core` has zero Metal/QuartzCore dependencies; `KanVerse_Kreator` links `libKanVerse_Core.a` + `libKanVerse_Renderer.a` cleanly.
- [x] **Step 2.1:** Column-Major SIMD Vector Library (`Vec2`, `Vec3`, `Vec4`)
  - *Target:* `Source/KanVerse_Core/Include/KanVerse/Math/MathCommon.hpp`, `Vec2.hpp`, `Vec3.hpp`, `Vec4.hpp`, `Math.hpp`
  - *Verification:* `sizeof`/`alignof` static asserts and runtime ARM NEON dot/cross/normalization checks pass on `KanVerse_Kreator` startup.
- [x] **Step 2.2:** 4x4 Matrix Engine (`Mat4x4`) & Transform Projections
  - *Target:* `Source/KanVerse_Core/Include/KanVerse/Math/Mat4x4.hpp`
  - *Verification:* Startup checks verify `sizeof(Mat4x4) == 64`, $M \cdot M^{-1} \approx I_4$, Metal $[0, 1]$ perspective depth mapping, and `look_at()`.
- [x] **Step 2.3:** Gimbal-Lock-Free Quaternion Math (`Quat`)
  - *Target:* `Source/KanVerse_Core/Include/KanVerse/Math/Quat.hpp`
  - *Verification:* Startup checks verify Z-axis $90^\circ$ rotation, unit norm preservation, and `slerp()` at $t = 0.5$.
- [x] **Step 2.4:** Metal Shading Language (MSL) Pipeline & Basic Shader
  - *Target:* `Source/KanVerse_Renderer/Include/KanVerse/Renderer/Metal/MetalPipeline.hpp`, `Source/Metal/MetalPipeline.mm`, `Include/KanVerse/Renderer/Shaders/BasicShaderSource.hpp`
  - *Verification:* Runtime MSL compilation succeeds and `pipeline.is_valid()` passes on startup.
- [x] **Step 2.5:** Metal Vertex & Index Buffers (`MetalBuffer` & `VertexInputLayout`)
  - *Target:* `Source/KanVerse_Renderer/Include/KanVerse/Renderer/Metal/MetalBuffer.hpp`, `Source/Metal/MetalBuffer.mm`
  - *Verification:* Upload indexed quad/triangle buffers via `MTLResourceStorageModeShared` and render a crisp colored 2D triangle in `KanVerse_Kreator` at 60 FPS.
- [x] **Step 2.6:** Uniform Ring Buffer, Depth-Stencil/Rasterizer/Blend States & First 3D Rotating Cube
  - *Target:* `MetalDepthState.hpp/.mm`, `MetalSwapchain` (`Depth32Float`), `MetalPipeline` (`depthAttachmentPixelFormat`), `MetalRenderer` (`set_depth_state`, `set_cull_mode`, `set_vertex_uniform`), `BasicShaderSource.hpp` (MVP uniform)
  - *Verification:* `KanVerse_Kreator` renders a depth-tested, backface-culled, perspective-projected 3D cube rotating smoothly in the viewport at 60 FPS.

---

## Phase 3: Application Framework, Event Bus, LayerStack & Platform Layer (Complete)

- [x] **Step 3.0:** Extract Platform Layer into `KanVerse_Platform` Module
  - *Target:* `Source/KanVerse_Platform/KanVerse_Platform.xcodeproj`, moving `IWindow` and `MacWindow` out of `KanVerse_Core`
  - *Verification:* `KanVerse_Core` is 100% pure C++23 with zero Objective-C/AppKit code; `KanVerse_Kreator` builds and runs identically.
- [x] **Step 3.1:** Core Assertions (`KV_ASSERT`), `TimeStep`, & Thread-Safe 64-bit `UUID` Generator
  - *Target:* `Source/KanVerse_Core/Include/KanVerse/Core/Assert.hpp`, `TimeStep.hpp`, `UUID.hpp`, `Source/Core/UUID.cpp`
  - *Verification:* `KV_ASSERT` / `KV_CORE_ASSERT` log file/line via `KV_LOG_FATAL` on failure; `UUID` generates unique non-zero 64-bit IDs across threads.
- [x] **Step 3.2:** Zero-Allocation Event System (`Event`, `EventDispatcher`, Window/Key/Mouse Events)
  - *Target:* `Source/KanVerse_Core/Include/KanVerse/Core/Events/Event.hpp`, `ApplicationEvent.hpp`, `KeyEvent.hpp`, `MouseEvent.hpp`
  - *Verification:* Typed event dispatch (`WindowResizeEvent`, `WindowCloseEvent`, `KeyPressedEvent`, `MouseMovedEvent`, `MouseScrolledEvent`) executes with zero heap allocations.
- [x] **Step 3.3:** Cocoa Window Event Callback Integration & Cursor/Title Controls
  - *Target:* `Source/KanVerse_Platform/Include/KanVerse/Platform/Window.hpp`, `Source/Mac/MacWindow.mm`
  - *Verification:* Resizing the window, pressing keys, moving/scrolling the mouse, and clicking close emit typed `Event`s; runtime title updates and cursor visibility work cleanly.
- [x] **Step 3.4:** `Layer` & `LayerStack` Architecture
  - *Target:* `Source/KanVerse_Core/Include/KanVerse/Core/Layer.hpp`, `LayerStack.hpp`, `Source/Core/LayerStack.cpp`
  - *Verification:* Pushing a test `Layer` and overlay updates/renders layers in forward order and routes events in reverse overlay-first order.
- [x] **Step 3.5:** `Application` Base Class, CLI Args, Signal Trap & Entry Point Refactor
  - *Target:* `Source/KanVerse_Core/Include/KanVerse/Core/Application.hpp`, `Source/Core/Application.cpp`, `Source/KanVerse_Kreator/Source/Main.mm`
  - *Verification:* `KreatorApp : Application` parses `--project=...`, throttles render cadence when minimized/occluded (`< 0.5%` CPU), handles `SIGINT`/`SIGTERM`, and quits cleanly via `WindowCloseEvent` / `Cmd+Q`.
- [x] **Step 3.6:** Native Input Polling, Action/Axis Mapping & Platform Utilities (`FileSystem`, Clipboard, Dialogs)
  - *Target:* `Source/KanVerse_Platform/Include/KanVerse/Platform/Input.hpp`, `KeyCodes.hpp`, `MouseCodes.hpp`, `Clipboard.hpp`, `PlatformDialogs.hpp`, `Source/Mac/MacInput.mm`, `MacClipboard.mm`, `MacPlatformDialogs.mm`
  - *Verification:* `Input::is_key_pressed()` (`Space`/`W`/`S`/arrows) modulates cube rotation live, `Input::get_mouse_position()` tracks cursor, `Clipboard` round-trip passes, and `NSOpenPanel`/`NSSavePanel` wrappers are ready.

---

## Phase 4: First-Person & Orbit Camera Subsystems with Smooth Input Integration (Complete)

- [x] **Step 4.1:** `PerspectiveCamera` & `OrthographicCamera`
  - *Target:* `Source/KanVerse_Renderer/Include/KanVerse/Renderer/Camera/Camera.hpp`, `PerspectiveCamera.hpp`, `OrthographicCamera.hpp`
  - *Verification:* Live window resize updates `PerspectiveCamera` aspect ratio via `WindowResizeEvent` without stretching the 3D cube.
- [x] **Step 4.2:** Editor `OrbitCamera` Controller & Camera Framing
  - *Target:* `Source/KanVerse_Renderer/Include/KanVerse/Renderer/Camera/OrbitCamera.hpp/.cpp`
  - *Verification:* Alt + Left-click orbits smoothly around target, Alt + Middle-click pans, Alt + Right-click/scroll zooms with clamping, pitch locks at $\pm 89^\circ$, and `F` frames target.
- [x] **Step 4.3:** First-Person `FlyCamera` & Hardware Cursor Lock
  - *Target:* `Source/KanVerse_Renderer/Include/KanVerse/Renderer/Camera/FlyCamera.hpp/.cpp`, `MacInput.mm` (`set_cursor_locked`)
  - *Verification:* Right-click locks cursor (`CGAssociateMouseAndMouseCursorPosition(false)`), enabling smooth WASD/QE + Shift speed-boost navigation around the 3D cube.
- [x] **Step 4.4:** Geometric Primitives & Frustum Culling (`Ray`, `Plane`, `Sphere`, `AABB`, `Frustum`)
  - *Target:* `Source/KanVerse_Core/Include/KanVerse/Math/Geometry.hpp`
  - *Verification:* Off-screen test objects are culled from draw calls and logged in live telemetry.

---

## Phase 5: ECS Scene Graph, Task Scheduler, Scripting & Metal Forward/Shadow Rendering (Complete)

- [x] **Step 5.1:** `KanVerse_ECS` Entity Registry, `SparseSet` Storage & Deferred Deletion
  - *Target:* `Source/KanVerse_ECS/KanVerse_ECS.xcodeproj`, `Entity.hpp`, `SparseSet.hpp`, `Registry.hpp`
  - *Verification:* `KanVerse_Kreator` spawns, queries (`Registry::view<...>`), recycles versioned IDs, and defers mid-frame deletions with O(1) lookup.
- [x] **Step 5.2:** Core Engine Components & Component Event Messaging
  - *Target:* `Source/KanVerse_ECS/Include/KanVerse/ECS/Components.hpp` (`Tag`, `Transform`, `MeshRenderer`, `SpriteRenderer`, `Camera`, `Light`)
  - *Verification:* Scene entities hold transform, mesh, sprite, camera, and light components driving live rendering.
- [x] **Step 5.3:** Scene Hierarchy Graph (`RelationshipComponent` & Dirty-Flag Transform Solver)
  - *Target:* `Source/KanVerse_ECS/Include/KanVerse/ECS/SceneGraph.hpp/.cpp`
  - *Verification:* Rotating a parent entity rotates attached child entities in exact world-space hierarchy ($\text{World}_{child} = \text{World}_{parent} \times \text{Local}_{child}$) with cycle-detection guards.
- [x] **Step 5.4:** Work-Stealing Task Scheduler (`TaskScheduler`)
  - *Target:* `Source/KanVerse_Core/Include/KanVerse/Core/Concurrency/TaskScheduler.hpp`, `Source/Core/Concurrency/TaskScheduler.cpp`
  - *Verification:* Lock-free MPSC worker queues, DAG task dependencies, and main-thread continuations execute parallel workloads with zero TSan data races.
- [x] **Step 5.5:** Native C++ Scripting (`ScriptableEntity` & `NativeScriptComponent`)
  - *Target:* `Source/KanVerse_ECS/Include/KanVerse/ECS/ScriptableEntity.hpp`, `NativeScriptSystem.cpp`
  - *Verification:* Attached C++ scripts execute `on_create()`, `on_update(dt)`, and `on_destroy()` hooks cleanly during frame ticks.
- [x] **Step 5.6:** Procedural Primitives, `.obj`/`.kanmesh` Mesh Loader & `Texture2D` Pipeline
  - *Target:* `Source/KanVerse_Renderer/Include/KanVerse/Renderer/Mesh.hpp`, `MeshPrimitives.hpp`, `ObjLoader.cpp`, `MetalTexture.mm`
  - *Verification:* Renders procedural `Cube`, `Sphere`, `Plane`, `Cylinder`, `Torus`, and `Grid` meshes plus a textured `.obj` model in the scene.
- [x] **Step 5.7:** Metal Forward PBR/Blinn-Phong Lighting, PCF Directional Shadows & `Renderer2D`
  - *Target:* `Source/KanVerse_Renderer/Include/KanVerse/Renderer/Shaders/ForwardLighting.metal`, `ShadowPass.mm`, `Renderer2D.mm`
  - *Verification:* Directional sun + up to 32 point lights illuminate 3D meshes with soft PCF shadows; `Renderer2D` batches 2D sprites and SDF/TrueType text at 60 FPS; viewport switches between Shaded, Unlit, Normals, and Wireframe modes.

---

## Phase 6: ImGui Metal Docking, Custom Chrome, Welcome Screen & Viewport Host (Complete)

- [x] **Step 6.1:** `KanVerse_UI` Module & Dear ImGui Metal + Cocoa Integration
  - *Target:* `Source/KanVerse_UI/KanVerse_UI.xcodeproj`, `ImGuiLayer.hpp/.mm`
  - *Verification:* ImGui overlay renders cleanly on Metal at 60 FPS with full keyboard, character, mouse, and Retina HiDPI input forwarding.
- [x] **Step 6.2:** Borderless Cocoa Title Bar (`EditorTitleBar`) & Window State Persistence
  - *Target:* `MacWindow.mm` (`NSWindowStyleMaskFullSizeContentView`), `Source/KanVerse_Kreator/Source/UI/EditorTitleBar.hpp/.cpp`
  - *Verification:* Custom $38\text{ px}$ obsidian header with close/min/max controls, drag-to-move, border resize, quick-action icons, and dirty `*` indicator works across Retina/1x displays; `editor_state.ini` restores window bounds.
- [x] **Step 6.3:** Studio Welcome Screen, Recent Projects (`projects.ini`) & Project Templates
  - *Target:* `Source/KanVerse_Kreator/Source/UI/WelcomeScreen.hpp/.cpp`
  - *Verification:* Launching without `--project` opens Welcome Screen with recent project search, "Create New Project" folder wizard (`Assets/`, `Scenes/`, `Scripts/`, `Cache/`), and templates (*Empty 3D*, *Physics Playground*).
- [x] **Step 6.4:** Master `DockBuilder` Workspace, Menu Bar & Obsidian DCC Theme
  - *Target:* `Source/KanVerse_UI/Include/KanVerse/UI/Dockspace.hpp/.cpp`, `Theme.hpp/.cpp`, `IconAtlas.mm`
  - *Verification:* Boots into Maya/Blender-style 4-quadrant dockspace (`imgui.ini` persistence + Reset Layout), `File/Edit/Scene/Window/Help` menu bar, Obsidian palette (`Inter` + `JetBrains Mono` fonts), `IconAtlas`, and bottom status bar with FPS/entity/error badges.
- [x] **Step 6.5:** Off-Screen `MetalFramebuffer`, `EditorViewportPanel` & Procedural Infinite Grid
  - *Target:* `MetalFramebuffer.hpp/.mm`, `Source/KanVerse_Kreator/Source/Panels/ViewportPanel.hpp/.cpp`, `Shaders/InfiniteGrid.metal`
  - *Verification:* 3D scene renders into an off-screen color+depth `MTLTexture` inside the dockable `Viewport` panel (aspect-ratio lock Free/16:9/16:10/21:9/4:3, hover/focus input gating, orientation cube, overlay toolbar, and anti-aliased infinite grid with XYZ axes).
- [x] **Step 6.6:** `KanVerse_Graph` Visual Node Canvas & Link System
  - *Target:* `Source/KanVerse_UI/Include/KanVerse/UI/Graph/NodeCanvas.hpp`, `Node.hpp`, `Pin.hpp`, `Link.hpp`, `Source/KanVerse_Kreator/Source/Panels/NodeEditorPanel.hpp/.cpp`
  - *Verification:* `KanVerse_Kreator` docks an interactive `Node Editor` canvas with an infinite grid, smooth zooming (0.1x to 2.0x), pan controls, multi-node marquee selection, typed pins (`Float`, `Vec2`, `Vec3`, `Vec4`, `Texture`, `Flow`), and Hermite/Cubic bezier links with wire cutting.

---

## Phase 7: Ray Picking, Interactive 3D Transform Gizmos & Scene Hierarchy Outliner (Complete)

- [x] **Step 7.1:** Screen-to-Viewport Ray Casting, BVH & Ray-Triangle Entity Picking
  - *Target:* `Source/KanVerse_Kreator/Source/Editor/ViewportPicker.hpp/.cpp`
  - *Verification:* Clicking inside `Viewport` maps screen coordinates to NDC $[-1, 1]$, tests AABB/triangle intersection sorted by distance, selects closest entity (or multi-selects via `Shift`/`Cmd`), and highlights it in Hierarchy & Inspector.
- [x] **Step 7.2:** Interactive 3D Transform Gizmos (Translate, Rotate, Scale + Snapping)
  - *Target:* `Source/KanVerse_Kreator/Source/Editor/TransformGizmo.hpp/.cpp`
  - *Verification:* `W`/`E`/`R`/`Q` hotkeys switch Translate/Rotate/Scale/Select; World vs Local space toggle and `Ctrl` snapping ($1.0\text{ m}$, $15^\circ$, $0.5$) manipulate selected entities smoothly.
- [x] **Step 7.3:** Scene Hierarchy / Entity Outliner Panel
  - *Target:* `Source/KanVerse_Kreator/Source/Panels/SceneHierarchyPanel.hpp/.cpp`
  - *Verification:* Renders nested `RelationshipComponent` tree (`ImGuiListClipper` for 10k+ entities), supports drag-drop reparenting with cycle guards, right-click entity creation, `Cmd+D` duplication, double-click inline rename, and `Delete`.

---

## Phase 8: Inspector Panel, Undo/Redo Transaction History & Telemetry Profiler (Complete)

- [x] **Step 8.1:** Entity Inspector Panel & Component Property Drawers
  - *Target:* `Source/KanVerse_Kreator/Source/Panels/InspectorPanel.hpp/.cpp`
  - *Verification:* Specialized drawers for `Transform`, `MeshRenderer`, `SpriteRenderer`, `Camera`, `RigidBody`, `Collider`, and `Light` update the viewport live; supports Add/Remove Component menus.
- [x] **Step 8.2:** Command Pattern Undo/Redo History (`Cmd+Z` / `Cmd+Shift+Z`)
  - *Target:* `Source/KanVerse_Kreator/Source/Editor/UndoStack.hpp/.cpp` (`IEditorCommand`, `CommandHistory` 200-depth ring buffer)
  - *Verification:* Undoing/redoing gizmo drags, inspector property edits, and entity creation/deletion restores exact state with zero leaks.
- [x] **Step 8.3:** Editor Telemetry Profiler & Console Panels
  - *Target:* `Source/KanVerse_Kreator/Source/Panels/ProfilerPanel.hpp/.cpp`, `ConsolePanel.hpp/.cpp`
  - *Verification:* Displays live rolling FPS graph, CPU encode vs. GPU execution times, `LinearArena` peak watermarks, draw call counts, and severity-filtered console logs.

---

## Phase 9: Full 3D Physics Engine (`KanVerse_Physics`) & Multi-Mode Simulation (Complete)

- [x] **Step 9.1:** Collision Shapes, Broadphase (`SAP` / `DBVT`) & `Raycast` / `SphereCast`
  - *Target:* `Source/KanVerse_Physics/KanVerse_Physics.xcodeproj`, `CollisionShapes.hpp`, `Broadphase.cpp`, `Raycast.cpp`
  - *Verification:* `Box`, `Sphere`, `Plane`, and `Mesh` colliders partition via Sweep & Prune / Dynamic BVH (culling static-static pairs) and support `RaycastAll`, `BoxCast`, and `SphereCast`.
- [x] **Step 9.2:** Narrowphase Collision Detection (`GJK` + `EPA` + Persistent Contact Manifolds)
  - *Target:* `Source/KanVerse_Physics/Source/Narrowphase/GJK.cpp`, `EPA.cpp`, `ContactManifold.hpp`
  - *Verification:* Convex shapes resolve exact contact normals, penetration depths, and 4-point warm-started manifolds for stable box stacking.
- [x] **Step 9.3:** `RigidBody3D` Dynamics & Fixed Timestep Accumulator (`1/60s`)
  - *Target:* `Source/KanVerse_Physics/Include/KanVerse/Physics/PhysicsWorld.hpp/.cpp`, `ECS/PhysicsComponents.hpp`
  - *Verification:* Semi-implicit Euler integration (mass, inertia tensor, torque, angular velocity, linear/angular damping, `Dynamic`/`Static`/`Kinematic`) runs on a deterministic $1/60\text{ s}$ accumulator with render interpolation and substepping.
- [x] **Step 9.4:** Sequential Impulse Constraint Solver & Joint System
  - *Target:* `Source/KanVerse_Physics/Source/Solver/SequentialImpulseSolver.cpp`, `Joints.hpp`
  - *Verification:* Baumgarte stabilization + Sequential Impulse solver stacks 10+ crates without jitter; `Distance`, `Revolute` (Hinge), and `Spring-Damper` joints drive seesaws and bounce pads cleanly.
- [x] **Step 9.5:** Continuous Collision Detection (CCD) & `TriggerVolume` Events
  - *Target:* `Source/KanVerse_Physics/Source/CCD.cpp`, `TriggerVolume.cpp`
  - *Verification:* Time-of-Impact (TOI) prevents fast projectiles from tunneling; `TriggerVolume` fires `OnTriggerEnter` / `Stay` / `Exit` without physical blocking.
- [x] **Step 9.6:** Multi-Mode Execution State Machine (`EditorMode`, `SimulatorMode`, `RunningMode`)
  - *Target:* `Source/KanVerse_Kreator/Source/Editor/ModeManager.hpp/.cpp`
  - *Verification:* Play/Pause/Step toolbar (`Cmd+P` / `Cmd+Shift+P`) captures an in-memory scene snapshot on Play, runs live physics/scripts in `SimulatorMode`, hides editor chrome in `RunningMode`, and restores exact pre-play state on Stop.

---

## Phase 10: Scene Serialization (`.kan`), Project Manager, Asset Pipeline & Shader Hot-Reload

- [x] **Step 10.1:** `KanVerse_Serialization` (`.kan` JSON/YAML, `.kanbin` Binary, `.kanprefab`, `.kanproj`)
  - *Target:* `Source/KanVerse_Serialization/KanVerse_Serialization.xcodeproj`, `SceneSerializer.hpp/.cpp`, `ProjectSerializer.cpp`, `PrefabSerializer.cpp`
  - *Verification:* `Cmd+S` / `Cmd+Shift+S` / `Cmd+O` roundtrip multi-entity scenes, hierarchies, prefabs, and `.kanproj` configs (`assets://` relative paths, NaN/Inf sanitization) with zero data loss.
- [ ] **Step 10.2:** `KanVerse_Asset` Registry, Async Worker Loading & Caching
  - *Target:* `Source/KanVerse_Asset/KanVerse_Asset.xcodeproj`, `AssetRegistry.hpp/.cpp`, `TextureLoader.mm`, `AudioClipBank.cpp`
  - *Verification:* Tracks 64-bit UUID `AssetHandle`s in `assets.kanmeta`, streams textures/meshes/audio via `TaskScheduler` with checkerboard fallbacks, generates mipmaps, and manages an LRU cache + `.kancache` baked blobs.
- [ ] **Step 10.3:** Content Browser Panel & Native macOS File Dialogs
  - *Target:* `Source/KanVerse_Kreator/Source/Panels/ContentBrowserPanel.hpp/.cpp`
  - *Verification:* Browses project `Assets/` & `Scenes/` with memory/VRAM badges; double-clicking `.kan` or dragging `.obj`/`.png` loads directly into the viewport.
- [ ] **Step 10.4:** Live `.metal` Shader Hot-Reloading & File Watcher
  - *Target:* `Source/KanVerse_Asset/Include/KanVerse/Asset/ShaderWatcher.hpp/.cpp`, `MetalPipeline.mm`
  - *Verification:* Editing and saving a `.metal` file on disk recompiles the PSO live without restarting `KanVerse_Kreator` (retaining the previous valid PSO on syntax error).
- [ ] **Step 10.5:** Visual Material Graph & Metal Shading Language Transpiler
  - *Target:* `Source/KanVerse_Asset/Source/Graph/MaterialCompiler.cpp`, `Source/KanVerse_Renderer/Shaders/Generated/`
  - *Verification:* Author PBR surface shaders using `Constant`, `UV`, `TextureSample`, `Math`, `Fresnel`, and `PBRMasterNode`; graph AST performs topological sort and transpiles live `.metal` shader source injected into `ShaderWatcher` for instant viewport PSO updates.

---

## Phase 11: `KanVerse_Battle` Core: FPS/TPS Controller, Guardhouse Compound, Puzzles & Combat

- [ ] **Step 11.1:** Hybrid Switchable FPS/TPS Player Controller & Mario-Weight Jump Physics
  - *Target:* `Source/KanVerse_Battle/Player/PlayerController.hpp/.cpp`
  - *Verification:* `SphereCast` `IsGrounded` + moving platform carry, snappy WASD, coyote time ($0.12\text{ s}$), jump buffer ($0.12\text{ s}$), variable jump height, stamina dash, and live `FirstPerson` / `ThirdPerson` `OrbitSpringCamera` wall pull-in work seamlessly.
- [ ] **Step 11.2:** Realistic Guardhouse Compound, Courtyard Props & Physics Puzzles
  - *Target:* `Scenes/Level01_Compound.kan`, `Source/KanVerse_Battle/World/PuzzleMechanisms.cpp`
  - *Verification:* Walkable Guardhouse interior + courtyard barriers/crates/drums; carryable puzzle crates, weighted pressure plates, hinge seesaws, bounce pads/vents, breakable attic barricades, sliding steel gates, levers, and collectibles are solvable in both FPS & TPS.
- [ ] **Step 11.3:** Tactical Weaponry, Swept Raycast Fire & Adaptive HUD (`Renderer2D`)
  - *Target:* `Source/KanVerse_Battle/Combat/WeaponController.cpp`, `AnimationCurvePlayer.hpp`
  - *Verification:* Dual FPS/TPS weapon rig, ADS zoom (`Right-Click`), swept raycast fire (`Left-Click`), muzzle flash `PointLight`, surface impact sparks/dust, bullet physics impulse, Jump-Stomp shockwave, reload (`R`), and post-tonemap `Renderer2D` HUD (vitals, crosshair, hit-markers, ammo, objective prompts) run at 60 FPS.

---

## Phase 12: Environment Lighting, Procedural Skybox, Fog, HDR Bloom & Particle VFX

- [ ] **Step 12.1:** Procedural Skybox, Exponential Distance/Height Fog & ACES Tone Mapping
  - *Target:* `Shaders/Skybox.metal`, `ForwardLighting.metal`, `EnvironmentSettings`
  - *Verification:* $360^\circ$ sky dome with solar disc tracks `DirectionalLight`, distant props blend into distance/height fog, and Day/Overcast/Golden Hour/Night presets switch in $< 0.2\text{ ms}$.
- [ ] **Step 12.2:** `RGBA16Float` HDR Framebuffer & 5-Mip Progressive Bloom Pipeline
  - *Target:* `Shaders/BloomThreshold.metal`, `BloomBlur.metal`, `MetalFramebuffer.mm`
  - *Verification:* `EmissiveColor`/`EmissiveIntensity` beacons, doorway strips, and muzzle flashes radiate smooth Karis-downsampled 5-mip bloom (`< 0.6\text{ ms}$ GPU) without clipping UI text.
- [ ] **Step 12.3:** Instanced Particle VFX System (Dust Motes, Smoke Plumes & Sparks)
  - *Target:* `Source/KanVerse_Renderer/ParticleSystem.hpp/.mm`, `Shaders/Particle.metal`
  - *Verification:* Fixed-capacity particle pool renders 3,000+ depth-softened (`DepthFade`) smoke/dust/spark particles with zero steady-state heap allocations at 60 FPS.

---

## Phase 13: Spatial Audio (`KanVerse_Audio`), Hazards, Behavior Tree AI & Levels 2–3

- [ ] **Step 13.1:** `KanVerse_Audio` CoreAudio / `AVAudioEngine` 3D Spatial Mixer
  - *Target:* `Source/KanVerse_Audio/KanVerse_Audio.xcodeproj`, `AudioEngine.mm`, `AudioSourceComponent`, `AudioListenerComponent`
  - *Verification:* 3D inverse-distance rolloff, stereo panning, `.wav`/`.ogg` playback, surface-aware footsteps (`Stone`/`Dirt`/`Wood`), wind ambiance, and indoor/outdoor acoustic zone ducking run 32 voices with zero dropouts.
- [ ] **Step 13.2:** Health, Explosive Barrels, Hazards & Checkpoints
  - *Target:* `Source/KanVerse_Battle/Combat/HealthAndHazards.cpp`
  - *Verification:* `HealthComponent` + `ApplyDamage` drive explosive fuel drums (fuse sparks -> radial blast impulse + smoke/fire + boom SFX), hazard zones, Health/Ammo pickups, and checkpoint/extraction loops.
- [ ] **Step 13.3:** Enemy Archetypes & `BehaviorTreeExecutionEngine`
  - *Target:* `Source/KanVerse_Battle/AI/BehaviorTree.hpp/.cpp`, `PatrolScout` & `ArmoredHeavy` prefabs
  - *Verification:* Enemies patrol, perceive gunfire/LOS via raycasts, alert squadmates, steer around obstacles, take cover when wounded, and route `PlaySound`/`TriggerAnimation` signals within $< 0.4\text{ ms}$ CPU budget.
- [ ] **Step 13.4:** Campaign Level 2 (`Level02_Outpost`) & Level 3 (`Level03_Vault` + Warden Boss)
  - *Target:* `Scenes/Level02_Outpost.kan`, `Scenes/Level03_Vault.kan`, `WardenBossAI.cpp`
  - *Verification:* Completes the full 3-level `KanVerse_Battle` campaign (rain/mist watchtowers, moving cranes, power-grid puzzle, collapsing reactor shaft tiles, thermal embers, Warden mini-boss, and finale extraction) in both FPS and TPS modes at 60 FPS.
- [ ] **Step 13.5:** Visual Behavior Tree Graph Editor & Live Debugger
  - *Target:* `Source/KanVerse_Kreator/Source/Panels/BehaviorTreePanel.hpp/.cpp`, `Source/KanVerse_Battle/AI/BehaviorTreeSerializer.cpp`
  - *Verification:* Visually author squad AI logic via execution pins connecting Composite, Decorator, and Action nodes; live execution debugger highlights active (green), succeeded (blue), and failed (red) states in real-time and serializes to `.kanbehavior`.

---

## Phase 14: Menus, Settings, `.kanpack` Runtime Export & Standalone `.app` Distribution

- [ ] **Step 14.1:** Main Menu, Live FPS/TPS Settings Menu, Pause Menu & Save Slots
  - *Target:* `Source/KanVerse_Battle/UI/GameMenus.cpp`, `Saved/Config/GameSettings.json`, `Saved/SaveSlot0.kansave`
  - *Verification:* Scenic 3D title camera, glassmorphic menus, live FPS/TPS switching in Settings, `Esc` pause state freeze, Victory/Defeat screens, and checkpoint save/continue persist across restarts.
- [ ] **Step 14.2:** `.kanpack` Asset Bundler & Standalone `KanVerse_Runtime` Executable
  - *Target:* `Source/KanVerse_Asset/KanPackager`, `Source/KanVerse_Runtime/`
  - *Verification:* Bundles levels, `.kanbehavior` trees, shaders, meshes, textures, and audio into `KanVerse_Battle.kanpack` mounted via `mmap` with zero ImGui editor overhead.
- [ ] **Step 14.3:** Apple Silicon 60 FPS Profiling, ASan/TSan Audit & `.app` Bundle Distribution
  - *Target:* `KanVerse_Kreator.app` & `KanVerse_Battle.app` Release builds
  - *Verification:* Full 3-level playthrough passes ASan/TSan/`-Wall -Wextra -Werror` with zero leaks/races, holds locked $60\text{ FPS}$ ($< 16.6\text{ ms}$), and quits cleanly via `Cmd+Q`.
