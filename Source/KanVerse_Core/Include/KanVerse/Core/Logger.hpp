/**
 * @file Logger.hpp
 * @brief Zero-allocation, thread-safe diagnostic logger for KanVerse.
 *
 * Provides compile-time checked string formatting into stack-allocated buffers
 * (4096 bytes) using C++23 std::format_to_n, ANSI color-coded terminal output,
 * and logging macros (KV_LOG_TRACE, KV_LOG_INFO, KV_LOG_WARN, KV_LOG_ERROR,
 * KV_LOG_FATAL).
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <string_view>
#include <utility>

namespace KanVerse::Core {

/**
 * @enum LogLevel
 * @brief Severity classification for engine diagnostic log messages.
 */
enum class LogLevel : std::uint8_t {
    /// Verbose tracing information for fine-grained debugging.
    Trace = 0,
    /// General operational milestones and startup diagnostics.
    Info,
    /// Recoverable anomalies or suboptimal runtime states.
    Warn,
    /// Serious runtime errors that impair subsystem behavior.
    Error,
    /// Unrecoverable failures requiring immediate attention or shutdown.
    Fatal
};

/**
 * @class Logger
 * @brief Static, thread-safe logging sink with zero dynamic heap allocations.
 *
 * Formats log payloads into a fixed 4096-byte stack scratch buffer and
 * delegates synchronized, timestamped, ANSI-colored output to stdout/stderr.
 */
class Logger final {
public:
    /// Fixed stack scratch buffer capacity in bytes per log invocation.
    static constexpr std::size_t LOG_BUFFER_SIZE{4096};

    /**
     * @brief Formats and emits a diagnostic message at the specified severity.
     *
     * Uses C++23 std::format_to_n to format arguments into a stack-allocated
     * buffer with zero heap allocations.
     *
     * @tparam TArgs Variadic format argument types.
     * @param level Severity level of the log entry.
     * @param fmt Compile-time validated C++23 format string.
     * @param args Arguments substituted into the format string.
     */
    template <typename... TArgs>
    static void log(LogLevel level,
                    std::format_string<TArgs...> fmt,
                    TArgs&&... args) noexcept {
        std::array<char, LOG_BUFFER_SIZE> buffer{};
        const auto result = std::format_to_n(
            buffer.data(),
            buffer.size() - 1,
            fmt,
            std::forward<TArgs>(args)...);

        const std::ptrdiff_t max_len = static_cast<std::ptrdiff_t>(buffer.size() - 1);
        const std::size_t length = static_cast<std::size_t>(
            std::clamp<std::ptrdiff_t>(result.size, 0, max_len));
        buffer[length] = '\0';

        write_log(level, std::string_view{buffer.data(), length});
    }

private:
    /**
     * @brief Writes a pre-formatted message to the synchronized output stream.
     *
     * @param level Severity level controlling ANSI color and target stream.
     * @param message Non-owning view of the formatted log payload.
     */
    static void write_log(LogLevel level, std::string_view message) noexcept;
};

} // namespace KanVerse::Core

/// Logs a Trace-level diagnostic message with zero heap allocation.
#define KV_LOG_TRACE(fmt, ...) \
    ::KanVerse::Core::Logger::log(::KanVerse::Core::LogLevel::Trace, fmt __VA_OPT__(,) __VA_ARGS__)

/// Logs an Info-level diagnostic message with zero heap allocation.
#define KV_LOG_INFO(fmt, ...) \
    ::KanVerse::Core::Logger::log(::KanVerse::Core::LogLevel::Info, fmt __VA_OPT__(,) __VA_ARGS__)

/// Logs a Warn-level diagnostic message with zero heap allocation.
#define KV_LOG_WARN(fmt, ...) \
    ::KanVerse::Core::Logger::log(::KanVerse::Core::LogLevel::Warn, fmt __VA_OPT__(,) __VA_ARGS__)

/// Logs an Error-level diagnostic message with zero heap allocation.
#define KV_LOG_ERROR(fmt, ...) \
    ::KanVerse::Core::Logger::log(::KanVerse::Core::LogLevel::Error, fmt __VA_OPT__(,) __VA_ARGS__)

/// Logs a Fatal-level diagnostic message with zero heap allocation.
#define KV_LOG_FATAL(fmt, ...) \
    ::KanVerse::Core::Logger::log(::KanVerse::Core::LogLevel::Fatal, fmt __VA_OPT__(,) __VA_ARGS__)
