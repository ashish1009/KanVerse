/**
 * @file Assert.hpp
 * @brief Debug-only runtime assertion macros with fatal diagnostic logging.
 *
 * Provides KV_CORE_ASSERT and KV_ASSERT macros that format assertion context
 * (expression, file, line, function, and optional message) through
 * KV_LOG_FATAL before triggering a hardware debug trap on Apple Silicon.
 * Compiles away to zero-overhead no-ops in Release builds (NDEBUG).
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Logger.hpp>

#if !defined(NDEBUG)

#if defined(__clang__)
#define KV_DEBUG_BREAK() __builtin_debugtrap()
#else
#define KV_DEBUG_BREAK() __builtin_trap()
#endif

/**
 * @brief Internal assertion helper logging failure location and breaking.
 */
#define KV_INTERNAL_ASSERT_IMPL(tag, condition, ...)                             \
  do {                                                                           \
    if (!(condition)) [[unlikely]] {                                             \
      KV_LOG_FATAL("{} Assertion Failed: ({}) at {}:{} in {}",                   \
                   tag, #condition, __FILE__, __LINE__, __func__);               \
      __VA_OPT__(KV_LOG_FATAL("  Details: " __VA_ARGS__);)                       \
      KV_DEBUG_BREAK();                                                          \
    }                                                                            \
  } while (false)

/// Core engine assertion macro active in Debug builds.
#define KV_CORE_ASSERT(condition, ...) \
  KV_INTERNAL_ASSERT_IMPL("Core", condition __VA_OPT__(,) __VA_ARGS__)

/// Client / gameplay assertion macro active in Debug builds.
#define KV_ASSERT(condition, ...) \
  KV_INTERNAL_ASSERT_IMPL("Client", condition __VA_OPT__(,) __VA_ARGS__)

#else

/// Core engine assertion macro (no-op in Release builds).
#define KV_CORE_ASSERT(condition, ...) ((void)0)

/// Client / gameplay assertion macro (no-op in Release builds).
#define KV_ASSERT(condition, ...) ((void)0)

#endif
