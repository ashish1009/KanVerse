# AGY Project Configuration & Default Skills

## Active Skills
- Always load and enforce all rules defined in `.agy/kanverse_coding_standards.md`.

## Mandatory Rules for Every Task:
1. Standard: Strict ISO C++23 (`-std=c++23`), Objective-C++ (`.mm`) where native macOS APIs are invoked.
2. Zero External Dependencies: Never introduce external libraries or package managers.
3. Documentation: Provide complete Doxygen headers for all files, classes, methods, and variables as defined in `coding-standards.md`.
4. Memory: Zero runtime heap allocations (`malloc`, `free`, `new`, `delete`) inside the game loop; use arenas.
5. Compilation Verification: Always run `xcodebuild` via the terminal and verify that the build succeeds with 0 errors and 0 warnings before completing the task.


### 3. Code Style & Indentation Invariants
- **Indentation:** Strictly use **2 spaces** per indentation level across all C++23 (`.hpp`, `.cpp`), Objective-C++ (`.mm`), Metal (`.metal`), and build scripts.
- **Tabs vs Spaces:** Never emit hard tab characters (`\t`). Always use soft spaces (`indent = 2`).
- **Xcode Text Settings:** Any generated or modified `.pbxproj` file must specify:
  ```text
  indentWidth = 2;
  tabWidth = 2;
  usesTabs = 0;
