/**
 * @file SerializationCommon.hpp
 * @brief Shared serialization helpers, NaN/Inf sanitizers, virtual paths, and JSON AST.
 *
 * Defines SerializationResult, sanitize_float(), sanitize_vec3(),
 * sanitize_quat(), to_virtual_path(), resolve_virtual_path(), and a
 * zero-dependency JSON value/parser/writer under KanVerse::Serialization.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Math/Quat.hpp>
#include <KanVerse/Math/Vec3.hpp>

#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace KanVerse::Serialization {

/**
 * @struct SerializationResult
 * @brief Status object returned by project, scene, and prefab save/load calls.
 */
struct SerializationResult {
  /// True if serialization or deserialization completed without fatal error.
  bool success{false};

  /// Diagnostic error description when `success` is false.
  std::string error_message{};

  /**
   * @brief Constructs a successful SerializationResult.
   */
  [[nodiscard]] static SerializationResult ok() noexcept {
    return SerializationResult{true, {}};
  }

  /**
   * @brief Constructs a failed SerializationResult with an error message.
   *
   * @param message Human-readable error description.
   */
  [[nodiscard]] static SerializationResult fail(std::string message) {
    return SerializationResult{false, std::move(message)};
  }
};

/**
 * @brief Sanitizes a scalar float, replacing NaN or Inf with `fallback`.
 *
 * @param v Input scalar float.
 * @param fallback Finite fallback value (default 0.0f).
 * @return `v` if finite, otherwise `fallback`.
 */
[[nodiscard]] inline float sanitize_float(float v, float fallback = 0.0f) noexcept {
  return std::isfinite(v) ? v : fallback;
}

/**
 * @brief Sanitizes a 3D vector component-wise against NaN and Inf.
 *
 * @param v Input Vec3.
 * @param fallback Component-wise fallback vector (default zero).
 * @return Finite Vec3.
 */
[[nodiscard]] inline Math::Vec3 sanitize_vec3(
  const Math::Vec3& v,
  const Math::Vec3& fallback = Math::Vec3::zero()) noexcept {
  return Math::Vec3{
    sanitize_float(v.x, fallback.x),
    sanitize_float(v.y, fallback.y),
    sanitize_float(v.z, fallback.z)
  };
}

/**
 * @brief Sanitizes and normalizes a quaternion, falling back to identity if degenerate.
 *
 * @param q Input Quat.
 * @return Finite unit Quat.
 */
[[nodiscard]] inline Math::Quat sanitize_quat(const Math::Quat& q) noexcept {
  const Math::Quat finite_q{
    sanitize_float(q.x, 0.0f),
    sanitize_float(q.y, 0.0f),
    sanitize_float(q.z, 0.0f),
    sanitize_float(q.w, 1.0f)
  };
  const float len_sq = finite_q.length_squared();
  if (!std::isfinite(len_sq) || len_sq <= Math::EPSILON) {
    return Math::Quat::identity();
  }
  return finite_q.normalized();
}

/**
 * @brief Converts a disk path under `<project_root>/Assets/` into an `assets://` URI.
 *
 * @param absolute_path Source file path on disk.
 * @param project_root Root directory of the active project.
 * @return Virtual `assets://...` string if inside `Assets/`, else generic string path.
 */
[[nodiscard]] inline std::string to_virtual_path(
  const std::filesystem::path& absolute_path,
  const std::filesystem::path& project_root) {
  if (absolute_path.empty()) {
    return {};
  }

  std::error_code ec;
  const std::filesystem::path norm_abs =
    std::filesystem::weakly_canonical(absolute_path, ec);
  const std::filesystem::path& target = ec ? absolute_path : norm_abs;

  if (!project_root.empty()) {
    const std::filesystem::path assets_dir =
      std::filesystem::weakly_canonical(project_root / "Assets", ec);
    const std::filesystem::path& base = ec ? (project_root / "Assets") : assets_dir;
    const std::filesystem::path rel = target.lexically_relative(base);
    if (!rel.empty() && !rel.native().starts_with("..")) {
      return std::string{"assets://"} + rel.generic_string();
    }
  }

  return target.generic_string();
}

/**
 * @brief Resolves an `assets://...` virtual URI back to an on-disk path.
 *
 * @param virtual_path Input URI or filesystem path string.
 * @param project_root Root directory of the active project.
 * @return Resolved filesystem path.
 */
[[nodiscard]] inline std::filesystem::path resolve_virtual_path(
  const std::string& virtual_path,
  const std::filesystem::path& project_root) {
  constexpr std::string_view k_prefix{"assets://"};
  if (virtual_path.starts_with(k_prefix)) {
    const std::string_view rel{virtual_path.data() + k_prefix.size(),
                               virtual_path.size() - k_prefix.size()};
    if (!project_root.empty()) {
      return (project_root / "Assets" / std::filesystem::path{rel}).lexically_normal();
    }
    return (std::filesystem::path{"Assets"} / std::filesystem::path{rel}).lexically_normal();
  }
  return std::filesystem::path{virtual_path};
}

/**
 * @struct JsonValue
 * @brief Self-contained zero-dependency JSON AST node.
 */
struct JsonValue {
  using Array = std::vector<JsonValue>;
  using Object = std::map<std::string, JsonValue>;
  using Storage = std::variant<std::nullptr_t, bool, double, std::string, Array, Object>;

  /// Underlying variant storage.
  Storage data{nullptr};

  JsonValue() = default;
  explicit JsonValue(std::nullptr_t) : data(nullptr) {}
  explicit JsonValue(bool b) : data(b) {}
  explicit JsonValue(double n) : data(n) {}
  explicit JsonValue(int n) : data(static_cast<double>(n)) {}
  explicit JsonValue(std::uint32_t n) : data(static_cast<double>(n)) {}
  explicit JsonValue(std::uint64_t n) : data(static_cast<double>(n)) {}
  explicit JsonValue(float n) : data(static_cast<double>(sanitize_float(n))) {}
  explicit JsonValue(std::string s) : data(std::move(s)) {}
  explicit JsonValue(const char* s) : data(std::string{s ? s : ""}) {}
  explicit JsonValue(Array a) : data(std::move(a)) {}
  explicit JsonValue(Object o) : data(std::move(o)) {}

  [[nodiscard]] static JsonValue make_object() {
    return JsonValue{Object{}};
  }

  [[nodiscard]] static JsonValue make_array() {
    return JsonValue{Array{}};
  }

  [[nodiscard]] bool is_object() const noexcept {
    return std::holds_alternative<Object>(data);
  }

  [[nodiscard]] bool is_array() const noexcept {
    return std::holds_alternative<Array>(data);
  }

  [[nodiscard]] bool is_string() const noexcept {
    return std::holds_alternative<std::string>(data);
  }

  [[nodiscard]] bool is_number() const noexcept {
    return std::holds_alternative<double>(data);
  }

  [[nodiscard]] bool is_bool() const noexcept {
    return std::holds_alternative<bool>(data);
  }

  [[nodiscard]] const Object* as_object() const noexcept {
    return std::get_if<Object>(&data);
  }

  [[nodiscard]] Object* as_object() noexcept {
    return std::get_if<Object>(&data);
  }

  [[nodiscard]] const Array* as_array() const noexcept {
    return std::get_if<Array>(&data);
  }

  [[nodiscard]] Array* as_array() noexcept {
    return std::get_if<Array>(&data);
  }

  [[nodiscard]] std::string as_string(std::string fallback = {}) const {
    if (const auto* s = std::get_if<std::string>(&data)) {
      return *s;
    }
    return fallback;
  }

  [[nodiscard]] double as_double(double fallback = 0.0) const noexcept {
    if (const auto* d = std::get_if<double>(&data)) {
      return std::isfinite(*d) ? *d : fallback;
    }
    return fallback;
  }

  [[nodiscard]] float as_float(float fallback = 0.0f) const noexcept {
    return sanitize_float(static_cast<float>(as_double(fallback)), fallback);
  }

  [[nodiscard]] std::int64_t as_int(std::int64_t fallback = 0) const noexcept {
    if (const auto* d = std::get_if<double>(&data)) {
      return std::isfinite(*d) ? static_cast<std::int64_t>(*d) : fallback;
    }
    return fallback;
  }

  [[nodiscard]] std::uint64_t as_uint64(std::uint64_t fallback = 0ULL) const noexcept {
    if (const auto* s = std::get_if<std::string>(&data)) {
      if (!s->empty() && std::isdigit(static_cast<unsigned char>(s->front())) != 0) {
        errno = 0;
        char* end_ptr = nullptr;
        const unsigned long long parsed = std::strtoull(s->c_str(), &end_ptr, 10);
        if (errno != ERANGE && end_ptr == s->c_str() + s->size()) {
          return static_cast<std::uint64_t>(parsed);
        }
      }
    }
    if (const auto* d = std::get_if<double>(&data)) {
      return (std::isfinite(*d) && *d >= 0.0) ? static_cast<std::uint64_t>(*d) : fallback;
    }
    return fallback;
  }

  [[nodiscard]] bool as_bool(bool fallback = false) const noexcept {
    if (const auto* b = std::get_if<bool>(&data)) {
      return *b;
    }
    return fallback;
  }

  [[nodiscard]] const JsonValue* find(std::string_view key) const {
    const auto* obj = as_object();
    if (obj == nullptr) {
      return nullptr;
    }
    const auto it = obj->find(std::string{key});
    return (it != obj->end()) ? &it->second : nullptr;
  }
};

namespace Detail {

inline void escape_json_string(std::string_view s, std::string& out) {
  out.push_back('"');
  for (char ch : s) {
    switch (ch) {
      case '"':  out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\b': out += "\\b"; break;
      case '\f': out += "\\f"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:   out.push_back(ch); break;
    }
  }
  out.push_back('"');
}

inline void dump_json_impl(const JsonValue& val,
                           std::string& out,
                           int indent_step,
                           int depth) {
  if (std::holds_alternative<std::nullptr_t>(val.data)) {
    out += "null";
  } else if (const auto* b = std::get_if<bool>(&val.data)) {
    out += (*b ? "true" : "false");
  } else if (const auto* d = std::get_if<double>(&val.data)) {
    const double safe = std::isfinite(*d) ? *d : 0.0;
    std::ostringstream oss;
    oss << std::setprecision(9) << safe;
    out += oss.str();
  } else if (const auto* s = std::get_if<std::string>(&val.data)) {
    escape_json_string(*s, out);
  } else if (const auto* arr = std::get_if<JsonValue::Array>(&val.data)) {
    if (arr->empty()) {
      out += "[]";
      return;
    }
    const bool inline_nums =
      arr->size() <= 4U &&
      (*arr)[0].is_number();
    out.push_back('[');
    for (std::size_t i = 0; i < arr->size(); ++i) {
      if (!inline_nums) {
        out.push_back('\n');
        out.append(static_cast<std::size_t>((depth + 1) * indent_step), ' ');
      }
      dump_json_impl((*arr)[i], out, indent_step, depth + 1);
      if (i + 1U < arr->size()) {
        out.push_back(',');
        if (inline_nums) {
          out.push_back(' ');
        }
      }
    }
    if (!inline_nums) {
      out.push_back('\n');
      out.append(static_cast<std::size_t>(depth * indent_step), ' ');
    }
    out.push_back(']');
  } else if (const auto* obj = std::get_if<JsonValue::Object>(&val.data)) {
    if (obj->empty()) {
      out += "{}";
      return;
    }
    out.push_back('{');
    std::size_t idx = 0U;
    for (const auto& [k, v] : *obj) {
      out.push_back('\n');
      out.append(static_cast<std::size_t>((depth + 1) * indent_step), ' ');
      escape_json_string(k, out);
      out += ": ";
      dump_json_impl(v, out, indent_step, depth + 1);
      if (++idx < obj->size()) {
        out.push_back(',');
      }
    }
    out.push_back('\n');
    out.append(static_cast<std::size_t>(depth * indent_step), ' ');
    out.push_back('}');
  }
}

class JsonParser final {
public:
  explicit JsonParser(std::string_view input) noexcept
    : m_src(input) {}

  [[nodiscard]] bool parse(JsonValue& out_val, std::string& out_error) {
    skip_ws();
    if (!parse_value(out_val, out_error)) {
      return false;
    }
    skip_ws();
    if (m_pos != m_src.size()) {
      out_error = "Unexpected trailing characters in JSON input.";
      return false;
    }
    return true;
  }

private:
  void skip_ws() noexcept {
    while (m_pos < m_src.size() &&
           std::isspace(static_cast<unsigned char>(m_src[m_pos]))) {
      ++m_pos;
    }
  }

  [[nodiscard]] bool parse_value(JsonValue& out_val, std::string& out_error) {
    skip_ws();
    if (m_pos >= m_src.size()) {
      out_error = "Unexpected end of JSON input.";
      return false;
    }

    const char ch = m_src[m_pos];
    if (ch == '{') {
      return parse_object(out_val, out_error);
    }
    if (ch == '[') {
      return parse_array(out_val, out_error);
    }
    if (ch == '"') {
      std::string s;
      if (!parse_string(s, out_error)) {
        return false;
      }
      out_val = JsonValue{std::move(s)};
      return true;
    }
    if (ch == 't' && m_src.substr(m_pos).starts_with("true")) {
      m_pos += 4U;
      out_val = JsonValue{true};
      return true;
    }
    if (ch == 'f' && m_src.substr(m_pos).starts_with("false")) {
      m_pos += 5U;
      out_val = JsonValue{false};
      return true;
    }
    if (ch == 'n' && m_src.substr(m_pos).starts_with("null")) {
      m_pos += 4U;
      out_val = JsonValue{nullptr};
      return true;
    }
    if (ch == '-' || std::isdigit(static_cast<unsigned char>(ch))) {
      return parse_number(out_val, out_error);
    }

    out_error = "Invalid JSON token.";
    return false;
  }

  [[nodiscard]] bool parse_string(std::string& out_str, std::string& out_error) {
    if (m_pos >= m_src.size() || m_src[m_pos] != '"') {
      out_error = "Expected '\"'.";
      return false;
    }
    ++m_pos;
    out_str.clear();

    while (m_pos < m_src.size()) {
      const char ch = m_src[m_pos++];
      if (ch == '"') {
        return true;
      }
      if (ch == '\\') {
        if (m_pos >= m_src.size()) {
          out_error = "Unterminated escape sequence in JSON string.";
          return false;
        }
        const char esc = m_src[m_pos++];
        switch (esc) {
          case '"':  out_str.push_back('"'); break;
          case '\\': out_str.push_back('\\'); break;
          case '/':  out_str.push_back('/'); break;
          case 'b':  out_str.push_back('\b'); break;
          case 'f':  out_str.push_back('\f'); break;
          case 'n':  out_str.push_back('\n'); break;
          case 'r':  out_str.push_back('\r'); break;
          case 't':  out_str.push_back('\t'); break;
          default:   out_str.push_back(esc); break;
        }
      } else {
        out_str.push_back(ch);
      }
    }

    out_error = "Unterminated JSON string.";
    return false;
  }

  [[nodiscard]] bool parse_number(JsonValue& out_val, std::string& out_error) {
    const std::size_t start = m_pos;
    if (m_src[m_pos] == '-') {
      ++m_pos;
    }
    while (m_pos < m_src.size()) {
      const char c = m_src[m_pos];
      if (std::isdigit(static_cast<unsigned char>(c)) ||
          c == '.' || c == 'e' || c == 'E' || c == '+' || c == '-') {
        ++m_pos;
      } else {
        break;
      }
    }

    const std::string token{m_src.substr(start, m_pos - start)};
    if (token.empty()) {
      out_error = "Invalid empty JSON number.";
      return false;
    }
    errno = 0;
    char* end_ptr = nullptr;
    const double num = std::strtod(token.c_str(), &end_ptr);
    if (errno == ERANGE || end_ptr != token.c_str() + token.size()) {
      out_error = "Invalid JSON number: " + token;
      return false;
    }
    out_val = JsonValue{std::isfinite(num) ? num : 0.0};
    return true;
  }

  [[nodiscard]] bool parse_array(JsonValue& out_val, std::string& out_error) {
    ++m_pos;
    JsonValue::Array arr;
    skip_ws();
    if (m_pos < m_src.size() && m_src[m_pos] == ']') {
      ++m_pos;
      out_val = JsonValue{std::move(arr)};
      return true;
    }

    while (m_pos < m_src.size()) {
      JsonValue elem;
      if (!parse_value(elem, out_error)) {
        return false;
      }
      arr.push_back(std::move(elem));
      skip_ws();
      if (m_pos < m_src.size() && m_src[m_pos] == ',') {
        ++m_pos;
        continue;
      }
      if (m_pos < m_src.size() && m_src[m_pos] == ']') {
        ++m_pos;
        out_val = JsonValue{std::move(arr)};
        return true;
      }
      out_error = "Expected ',' or ']' in JSON array.";
      return false;
    }

    out_error = "Unterminated JSON array.";
    return false;
  }

  [[nodiscard]] bool parse_object(JsonValue& out_val, std::string& out_error) {
    ++m_pos;
    JsonValue::Object obj;
    skip_ws();
    if (m_pos < m_src.size() && m_src[m_pos] == '}') {
      ++m_pos;
      out_val = JsonValue{std::move(obj)};
      return true;
    }

    while (m_pos < m_src.size()) {
      skip_ws();
      std::string key;
      if (!parse_string(key, out_error)) {
        return false;
      }
      skip_ws();
      if (m_pos >= m_src.size() || m_src[m_pos] != ':') {
        out_error = "Expected ':' after JSON object key.";
        return false;
      }
      ++m_pos;

      JsonValue val;
      if (!parse_value(val, out_error)) {
        return false;
      }
      obj.emplace(std::move(key), std::move(val));
      skip_ws();
      if (m_pos < m_src.size() && m_src[m_pos] == ',') {
        ++m_pos;
        continue;
      }
      if (m_pos < m_src.size() && m_src[m_pos] == '}') {
        ++m_pos;
        out_val = JsonValue{std::move(obj)};
        return true;
      }
      out_error = "Expected ',' or '}' in JSON object.";
      return false;
    }

    out_error = "Unterminated JSON object.";
    return false;
  }

  std::string_view m_src;
  std::size_t m_pos{0U};
};

} // namespace Detail

/**
 * @brief Serializes a JsonValue AST into a formatted JSON string.
 */
[[nodiscard]] inline std::string dump_json(const JsonValue& val, int indent = 2) {
  std::string out;
  out.reserve(512U);
  Detail::dump_json_impl(val, out, indent, 0);
  out.push_back('\n');
  return out;
}

/**
 * @brief Parses a JSON string into a JsonValue AST.
 */
[[nodiscard]] inline bool parse_json(std::string_view json_text,
                                     JsonValue& out_val,
                                     std::string& out_error) {
  Detail::JsonParser parser{json_text};
  return parser.parse(out_val, out_error);
}

} // namespace KanVerse::Serialization
