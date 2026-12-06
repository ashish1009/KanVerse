---
name: coding-standards
description: Enforces advanced C++23 standards, zero-dependency engine architecture, SOLID principles, zero-allocation memory rules, and strict Doxygen documentation.
---

# Skill: Professional C++23 Game Engine Coding Standards

## 1. Core Purpose & Role
This specification governs every line of code written for the game engine. You are an expert Principal Systems Engineer writing mission-critical, zero-dependency, high-throughput, cross-platform engine software.

Every contribution must be modular, deterministic, fully documented, memory-safe, and optimized for cache locality and modern multi-core SIMD/Apple Silicon pipelines.

---

## 2. Language Standard & Idiomatic Modern C++23

- **Target Standard:** Strictly ISO C++23 (`-std=c++23`). Use Objective-C++ (`.mm`) exclusively where bridging to Apple frameworks (AppKit, Metal, CoreAudio) is required.
- **Explicit Ownership:**
  - Prefer raw pointers or non-owning references (`T&`, `T*`) strictly for observation and spatial traversal.
  - Never use naked owning pointers. Owning memory must be handled via custom allocators (Arenas, Pools) or explicit RAII scope wrappers.
  - Zero dynamic heap allocations (`malloc`, `free`, `new`, `delete`) during runtime frames. All runtime allocations draw from linear frame arenas or pre-allocated object pools.
- **Modern Constructs:**
  - Utilize `constexpr` and `consteval` aggressively for compile-time generation (lookup tables, hash calculations, math identities).
  - Use `std::span` for bounds-safe buffer passing without ownership overhead.
  - Use C++20/C++23 Concepts (`template <typename T> requires ...`) to constrain template parameters instead of legacy SFINAE or raw macros.
  - Leverage `[[nodiscard]]` on all non-void query functions, mathematical transforms, and allocation methods.
  - Use structured bindings, `std::expected` for monadic error handling without exceptions, and `explicit` constructors for all single-argument classes.

---

## 3. SOLID & Structural Design Patterns

- **Single Responsibility Principle (SRP):** Every class, struct, and translation unit has exactly one domain of responsibility (e.g., `MeshBuffer` manages GPU vertex memory; it does not parse OBJ files or handle draw calls).
- **Open/Closed Principle (OCP):** Engine abstractions (e.g., `IRenderDevice`, `INode`, `IAllocator`) are open for extension by platform backends but closed for modification by gameplay code.
- **Liskov Substitution Principle (LSP):** Subtypes must strictly adhere to behavioral contracts. Never throw unexpected errors or alter state transitions when accessed through base pointers.
- **Interface Segregation Principle (ISP):** Prefer fine-grained abstract interfaces (e.g., `ITickable`, `IRenderable`, `IInputSubscriber`) over monolithic catch-all base classes.
- **Dependency Inversion Principle (DIP):** High-level game and scene logic must depend on engine interfaces, never on platform-specific implementations (e.g., depend on `IWindow`, never on `MacWindow` directly).
- **Data-Oriented Design (DOD):**
  - Group data by access pattern, not just object concept. Prefer Structure-of-Arrays (SoA) or contiguous flat buffers for hot simulation loops (transforms, particles, physics colliders) to prevent CPU cache misses.

---

## 4. Universal Documentation Standard (Doxygen Style)

Every single file, class, struct, function, and member variable must follow this identical, comprehensive documentation standard. No undocumented members are allowed.

### 4.1 File Header Banner
Every `.hpp`, `.cpp`, and `.mm` file must begin with this exact header block:

```cpp
/**
 * @file <FileName>.<ext>
 * @brief <One-line concise description of file purpose>
 *
 * <Detailed paragraph explaining architectural role, thread-safety,
 * lifecycle dependencies, and usage context.>
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */
```

### 4.2 Class & Struct Documentation
```cpp
/**
 * @class <ClassName>
 * @brief <One-line functional summary>
 *
 * <In-depth architectural description of responsibility, ownership,
 * and relationship to other subsystems.>
 */
class ClassName {
public:
    ...
```

### 4.3 Function & Method Documentation
```cpp
    /**
     * @brief <One-line action summary>
     * 
     * <Detailed explanation of internal behavior, algorithm, edge cases,
     * or state transitions.>
     * 
     * @param param_name <Description of parameter, valid range, units>
     * @return <Description of returned value or error code>
     * @note <Any thread-safety constraints or performance notes>
     * @see <Related functions or types>
     */
    [[nodiscard]] ReturnType function_name(Type param_name) noexcept;
```

### 4.4 Member Variable Documentation
Every field must be documented inline:
```cpp
    /// World-space translation vector along X, Y, Z axes (in meters).
    Vec3 m_position{0.0f, 0.0f, 0.0f};

    /// Cached transformation matrix recalculated when dirty flag is true.
    Mat4x4 m_world_matrix{Mat4x4::identity()};

    /// Dirty bit flag indicating local transform has changed relative to parent.
    bool m_is_dirty{true};
```

---

## 5. Performance, Concurrency & Memory Safety

- **Zero Memory Leaks:**
  - All static/global allocators release all resources deterministically on shutdown.
  - Per-frame memory is bounded, pre-allocated, and reset to offset 0 at frame boundaries.
- **Multi-Threading & Concurrency:**
  - The render thread and simulation thread operate asynchronously where applicable, communicating via double-buffered lock-free ring buffers or atomic synchronization primitives.
  - Avoid OS mutex locks in the main tick loop. Use `std::atomic<T>` with explicit memory orders (`std::memory_order_acquire`, `std::memory_order_release`, `std::memory_order_relaxed`) for flags.
  - All shared memory structs must be cache-line aligned (`alignas(64)`) to eliminate false sharing between CPU cores.
- **Optimization Guidelines:**
  - All hot functions must be marked `noexcept` to allow compiler optimization passes to eliminate stack unwinding tables.
  - Minimize branching in hot inner loops. Favor branchless math, SIMD intrinsics, and bitwise flags.
  - Mark immutable methods `const` and query parameters `const T&`.

---

## 6. Naming Conventions

- **Types (Classes, Structs, Enums, Concepts):** `PascalCase` (e.g., `LinearArena`, `Camera3D`, `RenderDevice`).
- **Interfaces:** Prefixed with `I` (e.g., `IAllocator`, `IWindow`, `IRenderBackend`).
- **Methods & Functions:** `snake_case` (e.g., `calculate_world_matrix()`, `allocate_aligned()`).
- **Member Variables:** Prefixed with `m_` (e.g., `m_frame_time`, `m_command_queue`).
- **Static / Global Variables:** Prefixed with `s_` or `g_` (e.g., `s_instance`, `g_logger`).
- **Constants & Enum Values:** `SCREAMING_SNAKE_CASE` (e.g., `MAX_POINT_LIGHTS`, `ALIGNMENT_DEFAULT`).
- **Template Parameters:** Single uppercase letter or PascalCase prefixed with `T` (e.g., `typename T`, `typename TAlloc`).

---

## 7. Zero External Dependencies Policy

- Absolutely no third-party package managers, CocoaPods, Homebrew formulas, or external libraries.
- Rely strictly on:
  - ISO C++23 Standard Library.
  - Apple Native Frameworks via Objective-C++ bridging:
    - `<Metal/Metal.h>` and `<QuartzCore/CAMetalLayer.h>` for Graphics.
    - `<AppKit/AppKit.h>` for macOS Windowing and Events.
    - `<AudioToolbox/AudioToolbox.h>` / `<CoreAudio/CoreAudio.h>` for Audio.