---
name: token-guardian
description: Strictly forbids running automated builds, compiler commands, and Git operations to minimize token consumption.
---

# Token Guardian Workflow Invariants

To guarantee maximum token efficiency, the assistant MUST strictly adhere to the following execution constraints:

### 1. Zero Automated Builds
- **NEVER** invoke `xcodebuild`, `clang`, `swiftc`, or any compiler/linking commands.
- **NEVER** trigger build MCP tools or automated test runners.
- The human developer will manually build the project in Xcode.
- If a build error occurs, the user will paste the compiler error log directly into the chat session for resolution.

### 2. Zero Git Operations
- **NEVER** run `git commit`, `git push`, `git merge`, or `git checkout`.
- All version control operations are handled manually by the developer via GitHub Desktop.
- Do not spend tokens generating commit drafts or pushing branches.

### 3. Surgical File Modifications Only
- Only create or edit the exact files explicitly requested in the prompt.
- Do not run repository-wide searches (`find`, `grep`, `ag`) unless an exact identifier reference is missing.
- When an edit is complete, immediately stop and hand control back to the user without attempting exploratory checks.
