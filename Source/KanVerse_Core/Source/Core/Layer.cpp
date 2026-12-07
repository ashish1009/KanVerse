/**
 * @file Layer.cpp
 * @brief Implementation of KanVerse::Core::Layer.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Layer.hpp>

namespace KanVerse::Core {

Layer::Layer(std::string_view name) noexcept
  : m_debug_name(name) {}

} // namespace KanVerse::Core
