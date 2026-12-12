/**
 * @file MaterialCompiler.cpp
 * @brief Implementation of KanVerse::Asset::Graph::MaterialCompiler.
 *
 * Performs reachability pruning from PBRMasterNode, Kahn's topological sort
 * with explicit cycle diagnostics, pin type coercion validation, and Metal
 * Shading Language code generation.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Asset/Graph/MaterialCompiler.hpp>
#include <KanVerse/Core/Logger.hpp>

#include <algorithm>
#include <cctype>
#include <format>
#include <fstream>
#include <queue>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace KanVerse::Asset::Graph {

namespace {

[[nodiscard]] const char* msl_type_name(PinType type) noexcept {
  switch (type) {
    case PinType::Float:     return "float";
    case PinType::Float2:    return "float2";
    case PinType::Float3:    return "float3";
    case PinType::Float4:    return "float4";
    case PinType::Texture2D: return "texture2d<float>";
  }
  return "float";
}

[[nodiscard]] bool is_numeric_type(PinType type) noexcept {
  return type != PinType::Texture2D;
}

[[nodiscard]] bool can_coerce_pin(PinType fromType, PinType toType) noexcept {
  if (fromType == toType) {
    return true;
  }
  return is_numeric_type(fromType) && is_numeric_type(toType);
}

[[nodiscard]] std::string coerce_msl_expr(const std::string& expr,
                                          PinType fromType,
                                          PinType toType) {
  if (fromType == toType) {
    return expr;
  }

  switch (toType) {
    case PinType::Float:
      if (fromType == PinType::Float2 ||
          fromType == PinType::Float3 ||
          fromType == PinType::Float4) {
        return std::format("({}).x", expr);
      }
      break;
    case PinType::Float2:
      if (fromType == PinType::Float) {
        return std::format("float2({})", expr);
      }
      return std::format("({}).xy", expr);
    case PinType::Float3:
      if (fromType == PinType::Float) {
        return std::format("float3({})", expr);
      }
      if (fromType == PinType::Float2) {
        return std::format("float3({}, 0.0)", expr);
      }
      if (fromType == PinType::Float4) {
        return std::format("({}).xyz", expr);
      }
      break;
    case PinType::Float4:
      if (fromType == PinType::Float) {
        return std::format("float4({})", expr);
      }
      if (fromType == PinType::Float2) {
        return std::format("float4({}, 0.0, 1.0)", expr);
      }
      if (fromType == PinType::Float3) {
        return std::format("float4({}, 1.0)", expr);
      }
      break;
    case PinType::Texture2D:
      break;
  }

  return expr;
}

[[nodiscard]] const MaterialPin* find_input_pin_by_name(
  const MaterialNode& node,
  std::string_view name) noexcept {
  for (const auto& pin : node.inputs) {
    if (pin.name == name) {
      return &pin;
    }
  }
  return nullptr;
}

[[nodiscard]] PinType output_pin_type_or_default(const MaterialPin* pin,
                                                 PinType fallback) noexcept {
  return (pin != nullptr) ? pin->type : fallback;
}

[[nodiscard]] std::string resolve_input_expr(
  const MaterialGraph& graph,
  const MaterialNode& node,
  std::string_view pinName,
  std::size_t fallbackIndex,
  PinType expectedType,
  const std::string& defaultLiteral,
  const std::unordered_map<std::uint64_t, std::string>& pinExprs,
  const std::unordered_map<std::uint64_t, PinType>& pinTypes) {
  const MaterialPin* pin = find_input_pin_by_name(node, pinName);
  if (pin == nullptr && fallbackIndex < node.inputs.size()) {
    pin = &node.inputs[fallbackIndex];
  }
  if (pin == nullptr) {
    return defaultLiteral;
  }

  const MaterialLink* link = graph.find_incoming_link(pin->id);
  if (link == nullptr) {
    return defaultLiteral;
  }

  const auto exprIt = pinExprs.find(link->fromPinId);
  const auto typeIt = pinTypes.find(link->fromPinId);
  if (exprIt == pinExprs.end() || typeIt == pinTypes.end()) {
    return defaultLiteral;
  }

  return coerce_msl_expr(exprIt->second, typeIt->second, expectedType);
}

[[nodiscard]] std::string format_float(float v) {
  std::ostringstream oss;
  oss << v;
  std::string s = oss.str();
  if (s.find('.') == std::string::npos &&
      s.find('e') == std::string::npos &&
      s.find('E') == std::string::npos) {
    s += ".0";
  }
  return s;
}

} // namespace

std::string MaterialCompiler::sanitize_shader_name(std::string_view name) {
  std::string out;
  out.reserve(name.size());
  for (char ch : name) {
    const auto uc = static_cast<unsigned char>(ch);
    if (std::isalnum(uc) != 0 || ch == '_') {
      out.push_back(ch);
    } else if (ch == ' ' || ch == '-' || ch == '.') {
      out.push_back('_');
    }
  }
  if (out.empty()) {
    return "GeneratedMaterial";
  }
  if (std::isdigit(static_cast<unsigned char>(out.front())) != 0) {
    out.insert(out.begin(), '_');
  }
  return out;
}

MaterialCompileResult MaterialCompiler::compile(
  const MaterialGraph& graph,
  const std::filesystem::path& outputDir) {
  MaterialCompileResult result{};

  std::size_t masterCount{0U};
  const MaterialNode* masterNode{nullptr};
  for (const auto& node : graph.nodes) {
    if (node.type == NodeType::PBRMasterNode) {
      ++masterCount;
      masterNode = &node;
    }
  }

  if (masterNode == nullptr) {
    result.errors.push_back("MaterialGraph is missing a PBRMasterNode.");
    return result;
  }
  if (masterCount > 1U) {
    result.errors.push_back("MaterialGraph contains multiple PBRMasterNode instances.");
    return result;
  }

  // 1. Prune dead nodes by walking backwards from PBRMasterNode.
  std::unordered_set<std::uint64_t> reachable;
  std::queue<std::uint64_t> bfs;
  reachable.insert(masterNode->id);
  bfs.push(masterNode->id);

  while (!bfs.empty()) {
    const std::uint64_t currId = bfs.front();
    bfs.pop();

    const MaterialNode* currNode = graph.find_node(currId);
    if (currNode == nullptr) {
      continue;
    }

    for (const auto& inputPin : currNode->inputs) {
      const MaterialLink* link = graph.find_incoming_link(inputPin.id);
      if (link == nullptr) {
        continue;
      }

      const MaterialPin* fromPin = graph.find_pin(link->fromPinId);
      if (fromPin == nullptr) {
        result.errors.push_back(std::format(
          "Link {} references missing source pin {}.", link->id, link->fromPinId));
        continue;
      }

      if (!can_coerce_pin(fromPin->type, inputPin.type)) {
        result.errors.push_back(std::format(
          "Invalid link {} from node {} ({}) to node {} ({}): cannot coerce {} to {}.",
          link->id,
          link->fromNodeId,
          msl_type_name(fromPin->type),
          link->toNodeId,
          msl_type_name(inputPin.type),
          msl_type_name(fromPin->type),
          msl_type_name(inputPin.type)));
        continue;
      }

      if (reachable.insert(link->fromNodeId).second) {
        bfs.push(link->fromNodeId);
      }
    }
  }

  if (!result.errors.empty()) {
    return result;
  }

  // 2. Kahn's topological sort over reachable nodes.
  std::unordered_map<std::uint64_t, std::size_t> inDegree;
  std::unordered_map<std::uint64_t, std::vector<std::uint64_t>> adjacency;
  for (const std::uint64_t id : reachable) {
    inDegree[id] = 0U;
  }

  for (const auto& link : graph.links) {
    if (!reachable.contains(link.fromNodeId) || !reachable.contains(link.toNodeId)) {
      continue;
    }
    adjacency[link.fromNodeId].push_back(link.toNodeId);
    ++inDegree[link.toNodeId];
  }

  std::vector<std::uint64_t> ready;
  for (const auto& [id, deg] : inDegree) {
    if (deg == 0U) {
      ready.push_back(id);
    }
  }
  std::sort(ready.begin(), ready.end());

  std::queue<std::uint64_t> topoQueue;
  for (const std::uint64_t id : ready) {
    topoQueue.push(id);
  }

  while (!topoQueue.empty()) {
    const std::uint64_t curr = topoQueue.front();
    topoQueue.pop();
    result.sortedNodeIds.push_back(curr);

    auto adjIt = adjacency.find(curr);
    if (adjIt == adjacency.end()) {
      continue;
    }
    std::vector<std::uint64_t> newlyReady;
    for (const std::uint64_t next : adjIt->second) {
      if (--inDegree[next] == 0U) {
        newlyReady.push_back(next);
      }
    }
    std::sort(newlyReady.begin(), newlyReady.end());
    for (const std::uint64_t next : newlyReady) {
      topoQueue.push(next);
    }
  }

  if (result.sortedNodeIds.size() != reachable.size()) {
    std::string cycleIds;
    for (const auto& [id, deg] : inDegree) {
      if (deg > 0U) {
        if (!cycleIds.empty()) {
          cycleIds += ", ";
        }
        cycleIds += std::to_string(id);
      }
    }
    result.errors.push_back(std::format(
      "Cycle detected in MaterialGraph involving node IDs: [{}].", cycleIds));
    return result;
  }

  // 3. Assign sequential texture slots for reachable TextureSample nodes.
  std::unordered_map<std::uint64_t, std::size_t> textureSlots;
  for (const std::uint64_t nodeId : result.sortedNodeIds) {
    const MaterialNode* node = graph.find_node(nodeId);
    if (node != nullptr && node->type == NodeType::TextureSample) {
      const std::size_t slot = result.boundTextures.size();
      textureSlots[nodeId] = slot;
      result.boundTextures.push_back(node->textureHandle);
    }
  }

  // 4. Emit MSL fragment shader body in topological order.
  std::ostringstream body;
  std::unordered_map<std::uint64_t, std::string> pinExprs;
  std::unordered_map<std::uint64_t, PinType> pinTypes;

  for (const std::uint64_t nodeId : result.sortedNodeIds) {
    const MaterialNode* node = graph.find_node(nodeId);
    if (node == nullptr) {
      continue;
    }

    const std::string varName = std::format("node_{}_out", node->id);

    switch (node->type) {
      case NodeType::Constant: {
        const PinType outType = node->constantType;
        if (outType == PinType::Float) {
          body << "  const float " << varName << " = "
               << format_float(node->constantValue[0]) << ";\n";
        } else if (outType == PinType::Float2) {
          body << "  const float2 " << varName << " = float2("
               << format_float(node->constantValue[0]) << ", "
               << format_float(node->constantValue[1]) << ");\n";
        } else if (outType == PinType::Float3) {
          body << "  const float3 " << varName << " = float3("
               << format_float(node->constantValue[0]) << ", "
               << format_float(node->constantValue[1]) << ", "
               << format_float(node->constantValue[2]) << ");\n";
        } else {
          body << "  const float4 " << varName << " = float4("
               << format_float(node->constantValue[0]) << ", "
               << format_float(node->constantValue[1]) << ", "
               << format_float(node->constantValue[2]) << ", "
               << format_float(node->constantValue[3]) << ");\n";
        }
        for (const auto& outPin : node->outputs) {
          pinExprs[outPin.id] = varName;
          pinTypes[outPin.id] = outType;
        }
        break;
      }

      case NodeType::UV: {
        body << "  const float2 " << varName << " = in.uv * float2("
             << format_float(node->uvTiling[0]) << ", "
             << format_float(node->uvTiling[1]) << ") + float2("
             << format_float(node->uvOffset[0]) << ", "
             << format_float(node->uvOffset[1]) << ");\n";
        for (const auto& outPin : node->outputs) {
          pinExprs[outPin.id] = varName;
          pinTypes[outPin.id] = PinType::Float2;
        }
        break;
      }

      case NodeType::TextureSample: {
        const std::size_t slot = textureSlots[node->id];
        const std::string uvExpr = resolve_input_expr(
          graph, *node, "UV", 0U, PinType::Float2, "in.uv", pinExprs, pinTypes);
        body << "  const float4 " << varName << " = tex_" << slot
             << ".sample(samp_" << slot << ", " << uvExpr << ");\n";
        for (const auto& outPin : node->outputs) {
          if (outPin.name == "RGB") {
            pinExprs[outPin.id] = varName + ".rgb";
            pinTypes[outPin.id] = PinType::Float3;
          } else if (outPin.name == "R") {
            pinExprs[outPin.id] = varName + ".r";
            pinTypes[outPin.id] = PinType::Float;
          } else if (outPin.name == "G") {
            pinExprs[outPin.id] = varName + ".g";
            pinTypes[outPin.id] = PinType::Float;
          } else if (outPin.name == "B") {
            pinExprs[outPin.id] = varName + ".b";
            pinTypes[outPin.id] = PinType::Float;
          } else if (outPin.name == "A") {
            pinExprs[outPin.id] = varName + ".a";
            pinTypes[outPin.id] = PinType::Float;
          } else {
            pinExprs[outPin.id] = varName;
            pinTypes[outPin.id] = PinType::Float4;
          }
        }
        break;
      }

      case NodeType::Math: {
        const PinType outType = output_pin_type_or_default(
          node->outputs.empty() ? nullptr : &node->outputs[0], PinType::Float3);
        const std::string aExpr = resolve_input_expr(
          graph, *node, "A", 0U, outType,
          coerce_msl_expr("0.0", PinType::Float, outType), pinExprs, pinTypes);
        const std::string bExpr = resolve_input_expr(
          graph, *node, "B", 1U, outType,
          coerce_msl_expr("0.0", PinType::Float, outType), pinExprs, pinTypes);
        const std::string tExpr = resolve_input_expr(
          graph, *node, "Alpha", 2U, PinType::Float, "0.5", pinExprs, pinTypes);

        const char* outTypeName = msl_type_name(outType);
        switch (node->mathOp) {
          case MathOp::Add:
            body << "  const " << outTypeName << " " << varName << " = (" << aExpr << " + " << bExpr << ");\n";
            break;
          case MathOp::Subtract:
            body << "  const " << outTypeName << " " << varName << " = (" << aExpr << " - " << bExpr << ");\n";
            break;
          case MathOp::Multiply:
            body << "  const " << outTypeName << " " << varName << " = (" << aExpr << " * " << bExpr << ");\n";
            break;
          case MathOp::Divide:
            body << "  const " << outTypeName << " " << varName << " = (" << aExpr << " / max(" << bExpr << ", 1e-5));\n";
            break;
          case MathOp::Power:
            body << "  const " << outTypeName << " " << varName << " = pow(max(" << aExpr << ", 0.0), " << bExpr << ");\n";
            break;
          case MathOp::Lerp:
            body << "  const " << outTypeName << " " << varName << " = mix(" << aExpr << ", " << bExpr << ", " << tExpr << ");\n";
            break;
          case MathOp::Normalize:
            body << "  const " << outTypeName << " " << varName << " = normalize(" << aExpr << ");\n";
            break;
          case MathOp::Dot:
            body << "  const float " << varName << " = dot(" << aExpr << ", " << bExpr << ");\n";
            break;
          case MathOp::Clamp:
            body << "  const " << outTypeName << " " << varName << " = clamp(" << aExpr << ", 0.0, 1.0);\n";
            break;
          case MathOp::OneMinus:
            body << "  const " << outTypeName << " " << varName << " = (1.0 - " << aExpr << ");\n";
            break;
        }

        const PinType actualOut =
          (node->mathOp == MathOp::Dot) ? PinType::Float : outType;
        for (const auto& outPin : node->outputs) {
          pinExprs[outPin.id] = varName;
          pinTypes[outPin.id] = actualOut;
        }
        break;
      }

      case NodeType::Fresnel: {
        const std::string normalExpr = resolve_input_expr(
          graph, *node, "Normal", 0U, PinType::Float3, "normalize(in.world_normal)",
          pinExprs, pinTypes);
        const std::string viewExpr = resolve_input_expr(
          graph, *node, "ViewDir", 1U, PinType::Float3,
          "normalize(lighting.camera_position.xyz - in.world_pos)",
          pinExprs, pinTypes);
        const std::string powerExpr = resolve_input_expr(
          graph, *node, "Power", 2U, PinType::Float,
          format_float(node->fresnelPower), pinExprs, pinTypes);

        body << "  const float " << varName
             << " = pow(1.0 - saturate(dot(normalize(" << normalExpr
             << "), normalize(" << viewExpr << "))), max(" << powerExpr << ", 0.001));\n";
        for (const auto& outPin : node->outputs) {
          pinExprs[outPin.id] = varName;
          pinTypes[outPin.id] = PinType::Float;
        }
        break;
      }

      case NodeType::PBRMasterNode: {
        const std::string albedo = resolve_input_expr(
          graph, *node, "Albedo", 0U, PinType::Float3, "float3(0.5)", pinExprs, pinTypes);
        const std::string normal = resolve_input_expr(
          graph, *node, "Normal", 1U, PinType::Float3, "normalize(in.world_normal)", pinExprs, pinTypes);
        const std::string metallic = resolve_input_expr(
          graph, *node, "Metallic", 2U, PinType::Float, "0.0", pinExprs, pinTypes);
        const std::string roughness = resolve_input_expr(
          graph, *node, "Roughness", 3U, PinType::Float, "0.5", pinExprs, pinTypes);
        const std::string ao = resolve_input_expr(
          graph, *node, "AO", 4U, PinType::Float, "1.0", pinExprs, pinTypes);
        const std::string emissive = resolve_input_expr(
          graph, *node, "Emissive", 5U, PinType::Float3, "float3(0.0)", pinExprs, pinTypes);
        const std::string alpha = resolve_input_expr(
          graph, *node, "Alpha", 6U, PinType::Float, "1.0", pinExprs, pinTypes);

        body << "  const float3 pbr_albedo = " << albedo << ";\n"
             << "  const float3 pbr_normal = normalize(" << normal << ");\n"
             << "  const float pbr_metallic = saturate(" << metallic << ");\n"
             << "  const float pbr_roughness = clamp(" << roughness << ", 0.04, 1.0);\n"
             << "  const float pbr_ao = saturate(" << ao << ");\n"
             << "  const float3 pbr_emissive = " << emissive << ";\n"
             << "  const float pbr_alpha = saturate(" << alpha << ");\n\n"
             << "  const float3 view_dir = normalize(lighting.camera_position.xyz - in.world_pos);\n"
             << "  const float3 light_dir = normalize(-lighting.dir_light.direction.xyz);\n"
             << "  const float3 half_vec = normalize(view_dir + light_dir);\n"
             << "  const float ndotl = max(dot(pbr_normal, light_dir), 0.0);\n"
             << "  const float3 f0 = mix(float3(0.04), pbr_albedo, pbr_metallic);\n"
             << "  const float3 fresnel = f0 + (1.0 - f0) * pow(1.0 - max(dot(half_vec, view_dir), 0.0), 5.0);\n"
             << "  const float spec_pow = mix(256.0, 8.0, pbr_roughness);\n"
             << "  const float spec = pow(max(dot(pbr_normal, half_vec), 0.0), spec_pow);\n"
             << "  const float3 kd = (1.0 - fresnel) * (1.0 - pbr_metallic);\n"
             << "  const float3 light_rad = lighting.dir_light.color.rgb * lighting.dir_light.intensity;\n"
             << "  const float3 direct = (kd * pbr_albedo / 3.14159265 + fresnel * spec) * light_rad * ndotl;\n"
             << "  const float3 ambient = float3(0.08) * pbr_albedo * pbr_ao;\n"
             << "  return float4(ambient + direct + pbr_emissive, pbr_alpha);\n";
        break;
      }
    }
  }

  // 5. Assemble complete .metal source matching KanVerse_Renderer RasterizerData.
  std::ostringstream msl;
  msl << "// Auto-generated by KanVerse MaterialCompiler (Material: "
      << graph.name << ")\n"
      << "#include <metal_stdlib>\n"
      << "using namespace metal;\n\n"
      << "struct DirectionalLightData {\n"
      << "  float4 direction;\n"
      << "  float4 color;\n"
      << "  float intensity;\n"
      << "  float padding_[3];\n"
      << "};\n\n"
      << "struct PointLightData {\n"
      << "  float4 position;\n"
      << "  float4 color;\n"
      << "  float intensity;\n"
      << "  float radius;\n"
      << "  float falloff;\n"
      << "  float padding_;\n"
      << "};\n\n"
      << "struct LightingUniforms {\n"
      << "  DirectionalLightData dir_light;\n"
      << "  PointLightData point_lights[32];\n"
      << "  float4x4 light_view_proj;\n"
      << "  float4 camera_position;\n"
      << "  uint point_light_count;\n"
      << "  uint debug_mode;\n"
      << "  float padding_[2];\n"
      << "};\n\n"
      << "struct RasterizerData {\n"
      << "  float4 position [[position]];\n"
      << "  float3 world_pos;\n"
      << "  float3 world_normal;\n"
      << "  float2 uv;\n"
      << "  float4 color;\n"
      << "};\n\n"
      << "fragment float4 material_fragment_main(\n"
      << "  RasterizerData in [[stage_in]],\n"
      << "  constant LightingUniforms& lighting [[buffer(2)]]";

  for (std::size_t i = 0U; i < result.boundTextures.size(); ++i) {
    msl << ",\n  texture2d<float> tex_" << i << " [[texture(" << i << ")]]"
        << ",\n  sampler samp_" << i << " [[sampler(" << i << ")]]";
  }

  msl << ") {\n" << body.str() << "}\n";

  result.generatedMsl = msl.str();

  // 6. Write .metal output file for ShaderWatcher / MetalPipeline hot-reload.
  const std::string safeName = sanitize_shader_name(graph.name);
  std::error_code ec;
  std::filesystem::create_directories(outputDir, ec);
  result.outputPath = outputDir / (safeName + ".metal");

  std::ofstream ofs(result.outputPath, std::ios::out | std::ios::binary | std::ios::trunc);
  if (!ofs.is_open()) {
    result.errors.push_back(std::format(
      "Failed to open output MSL path '{}' for writing.",
      result.outputPath.string()));
    return result;
  }

  ofs.write(result.generatedMsl.data(),
            static_cast<std::streamsize>(result.generatedMsl.size()));
  if (!ofs.good()) {
    result.errors.push_back(std::format(
      "Write failed for generated MSL file '{}'.",
      result.outputPath.string()));
    return result;
  }

  KV_LOG_INFO("MaterialCompiler transpiled '{}' ({} nodes, {} textures) -> '{}'.",
              graph.name,
              result.sortedNodeIds.size(),
              result.boundTextures.size(),
              result.outputPath.string());

  result.success = true;
  return result;
}

} // namespace KanVerse::Asset::Graph
