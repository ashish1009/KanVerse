/**
 * @file MaterialGraph.hpp
 * @brief Visual Material Graph AST data model for Metal transpilation.
 *
 * Defines PinType, NodeType, MathOp, MaterialPin, MaterialNode, MaterialLink,
 * and MaterialGraph under KanVerse::Asset::Graph.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Asset/AssetTypes.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace KanVerse::Asset::Graph {

/**
 * @enum PinType
 * @brief Value types carried across MaterialGraph links.
 */
enum class PinType : std::uint8_t {
  Float = 0,
  Float2,
  Float3,
  Float4,
  Texture2D
};

/**
 * @enum NodeType
 * @brief Supported shader AST node classifications.
 */
enum class NodeType : std::uint8_t {
  Constant = 0,
  UV,
  TextureSample,
  Math,
  Fresnel,
  PBRMasterNode
};

/**
 * @enum MathOp
 * @brief Arithmetic and vector operations supported by NodeType::Math.
 */
enum class MathOp : std::uint8_t {
  Add = 0,
  Subtract,
  Multiply,
  Divide,
  Power,
  Lerp,
  Normalize,
  Dot,
  Clamp,
  OneMinus
};

/**
 * @struct MaterialPin
 * @brief Input or output socket owned by a MaterialNode.
 */
struct MaterialPin {
  /// Unique pin identifier within the MaterialGraph.
  std::uint64_t id{0ULL};

  /// Owning MaterialNode identifier.
  std::uint64_t nodeId{0ULL};

  /// Pin name (e.g. "Albedo", "RGB", "A", "B", "Alpha").
  std::string name{};

  /// Data type carried by this pin.
  PinType type{PinType::Float};

  /// True for output pins, false for input pins.
  bool isOutput{false};
};

/**
 * @struct MaterialNode
 * @brief Single shader AST node with typed pins and node-specific parameters.
 */
struct MaterialNode {
  /// Unique node identifier within the MaterialGraph.
  std::uint64_t id{0ULL};

  /// Node classification.
  NodeType type{NodeType::Constant};

  /// Display label for diagnostics and editor UI.
  std::string name{};

  /// Ordered input pins.
  std::vector<MaterialPin> inputs{};

  /// Ordered output pins.
  std::vector<MaterialPin> outputs{};

  /// Literal value for NodeType::Constant (x, y, z, w).
  float constantValue[4]{0.0f, 0.0f, 0.0f, 1.0f};

  /// Output dimensionality for NodeType::Constant.
  PinType constantType{PinType::Float};

  /// UV scale multiplier for NodeType::UV.
  float uvTiling[2]{1.0f, 1.0f};

  /// UV translation offset for NodeType::UV.
  float uvOffset[2]{0.0f, 0.0f};

  /// Texture AssetHandle bound to NodeType::TextureSample.
  AssetHandle textureHandle{kInvalidAssetHandle};

  /// Operation selector for NodeType::Math.
  MathOp mathOp{MathOp::Add};

  /// Default exponent for NodeType::Fresnel when Power pin is unconnected.
  float fresnelPower{5.0f};
};

/**
 * @struct MaterialLink
 * @brief Directed edge connecting an output pin to an input pin.
 */
struct MaterialLink {
  /// Unique link identifier.
  std::uint64_t id{0ULL};

  /// Producer node ID.
  std::uint64_t fromNodeId{0ULL};

  /// Producer output pin ID.
  std::uint64_t fromPinId{0ULL};

  /// Consumer node ID.
  std::uint64_t toNodeId{0ULL};

  /// Consumer input pin ID.
  std::uint64_t toPinId{0ULL};
};

/**
 * @struct MaterialGraph
 * @brief Complete visual material shader AST with lookup helpers.
 */
struct MaterialGraph {
  /// AssetHandle of this material asset.
  AssetHandle handle{kInvalidAssetHandle};

  /// Material asset name (used to derive output `.metal` filename).
  std::string name{"DefaultMaterial"};

  /// All nodes present in the graph.
  std::vector<MaterialNode> nodes{};

  /// All directed pin-to-pin links.
  std::vector<MaterialLink> links{};

  /**
   * @brief Looks up a node by ID.
   *
   * @param nodeId Target node ID.
   * @return Non-owning pointer to MaterialNode, or nullptr if not found.
   */
  [[nodiscard]] const MaterialNode* find_node(std::uint64_t nodeId) const noexcept {
    for (const auto& node : nodes) {
      if (node.id == nodeId) {
        return &node;
      }
    }
    return nullptr;
  }

  /**
   * @brief Looks up a pin across all nodes by pin ID.
   *
   * @param pinId Target pin ID.
   * @return Non-owning pointer to MaterialPin, or nullptr if not found.
   */
  [[nodiscard]] const MaterialPin* find_pin(std::uint64_t pinId) const noexcept {
    for (const auto& node : nodes) {
      for (const auto& pin : node.inputs) {
        if (pin.id == pinId) {
          return &pin;
        }
      }
      for (const auto& pin : node.outputs) {
        if (pin.id == pinId) {
          return &pin;
        }
      }
    }
    return nullptr;
  }

  /**
   * @brief Finds the unique PBRMasterNode in the graph.
   *
   * @return Non-owning pointer to PBRMasterNode, or nullptr if absent.
   */
  [[nodiscard]] const MaterialNode* find_master_node() const noexcept {
    for (const auto& node : nodes) {
      if (node.type == NodeType::PBRMasterNode) {
        return &node;
      }
    }
    return nullptr;
  }

  /**
   * @brief Finds the incoming link connected to an input pin, if any.
   *
   * @param toPinId Destination input pin ID.
   * @return Non-owning pointer to MaterialLink, or nullptr if unconnected.
   */
  [[nodiscard]] const MaterialLink* find_incoming_link(std::uint64_t toPinId) const noexcept {
    for (const auto& link : links) {
      if (link.toPinId == toPinId) {
        return &link;
      }
    }
    return nullptr;
  }
};

} // namespace KanVerse::Asset::Graph
