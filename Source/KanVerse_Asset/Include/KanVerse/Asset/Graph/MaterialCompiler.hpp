/**
 * @file MaterialCompiler.hpp
 * @brief MaterialGraph AST validator, topological sorter, and MSL transpiler.
 *
 * Declares MaterialCompileResult and MaterialCompiler for compiling a
 * MaterialGraph into a self-contained `.metal` fragment shader compatible with
 * KanVerse_Renderer and ShaderWatcher hot-reloading.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Asset/Graph/MaterialGraph.hpp>

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace KanVerse::Asset::Graph {

/**
 * @struct MaterialCompileResult
 * @brief Output artifact and diagnostics from MaterialCompiler::compile().
 */
struct MaterialCompileResult {
  /// True when AST validation, topological sort, MSL generation, and disk write succeeded.
  bool success{false};

  /// Complete generated Metal Shading Language (`.metal`) source text.
  std::string generatedMsl{};

  /// Filesystem path where the `.metal` file was written.
  std::filesystem::path outputPath{};

  /// Reachable node IDs in dependency-first (Kahn's topological) order.
  std::vector<std::uint64_t> sortedNodeIds{};

  /// Texture AssetHandles ordered by sequential `[[texture(n)]]` slot index.
  std::vector<AssetHandle> boundTextures{};

  /// Validation, cycle-detection, type-coercion, or I/O error diagnostics.
  std::vector<std::string> errors{};
};

/**
 * @class MaterialCompiler
 * @brief Compiles MaterialGraph ASTs into `.metal` PBR fragment shaders.
 */
class MaterialCompiler final {
public:
  /// Default output directory monitored by ShaderWatcher / MetalPipeline.
  static constexpr const char* kDefaultOutputDir{
    "Source/KanVerse_Renderer/Shaders/Generated"};

  /**
   * @brief Validates, topologically sorts, and transpiles `graph` to `.metal`.
   *
   * Prunes unreachable nodes, detects cycles via Kahn's algorithm, validates
   * pin type coercions, emits deterministic MSL code, and writes the resulting
   * `.metal` file to `<outputDir>/<sanitized_name>.metal`.
   *
   * @param graph Input MaterialGraph AST.
   * @param outputDir Destination directory for generated `.metal` files.
   * @return MaterialCompileResult containing source, path, sorted IDs, and errors.
   */
  [[nodiscard]] static MaterialCompileResult compile(
    const MaterialGraph& graph,
    const std::filesystem::path& outputDir = kDefaultOutputDir);

  /**
   * @brief Sanitizes a material name into a safe `.metal` filename stem.
   *
   * @param name Raw material name.
   * @return Alphanumeric/underscore stem (defaults to `"GeneratedMaterial"` if empty).
   */
  [[nodiscard]] static std::string sanitize_shader_name(std::string_view name);
};

} // namespace KanVerse::Asset::Graph
