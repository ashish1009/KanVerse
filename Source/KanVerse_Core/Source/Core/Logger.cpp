/**
 * @file Logger.cpp
 * @brief Thread-safe, zero-allocation log sink implementation.
 *
 * Implements KanVerse::Core::Logger::write_log using a global mutex,
 * local wall-clock timestamp formatting, ANSI escape color codes, and
 * unbuffered C stream writes to stdout/stderr.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>

#include <chrono>
#include <cstdio>
#include <ctime>
#include <mutex>

namespace KanVerse::Core {

namespace {

/// Global mutex serializing terminal log output across threads.
std::mutex g_log_mutex;

/**
 * @brief Maps a LogLevel to its short uppercase tag string.
 *
 * @param level Severity level to convert.
 * @return Null-terminated static tag string.
 */
[[nodiscard]] constexpr const char* level_to_tag(LogLevel level) noexcept {
    switch (level) {
        case LogLevel::Trace: return "TRACE";
        case LogLevel::Info:  return "INFO ";
        case LogLevel::Warn:  return "WARN ";
        case LogLevel::Error: return "ERROR";
        case LogLevel::Fatal: return "FATAL";
    }
    return "UNKNOWN";
}

/**
 * @brief Maps a LogLevel to its ANSI foreground color escape sequence.
 *
 * @param level Severity level to colorize.
 * @return Null-terminated ANSI escape sequence string.
 */
[[nodiscard]] constexpr const char* level_to_ansi_color(LogLevel level) noexcept {
    switch (level) {
        case LogLevel::Trace: return "\033[90m";
        case LogLevel::Info:  return "\033[32m";
        case LogLevel::Warn:  return "\033[33m";
        case LogLevel::Error: return "\033[31m";
        case LogLevel::Fatal: return "\033[1;31m";
    }
    return "\033[0m";
}

} // namespace

void Logger::write_log(LogLevel level, std::string_view message) noexcept {
    const auto now = std::chrono::system_clock::now();
    const auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch());
    const std::time_t now_seconds = std::chrono::system_clock::to_time_t(now);
    const long long millis = now_ms.count() % 1000;

    std::tm local_tm{};
    localtime_r(&now_seconds, &local_tm);

    std::array<char, 32> timestamp{};
    std::snprintf(
        timestamp.data(),
        timestamp.size(),
        "%02d:%02d:%02d.%03lld",
        local_tm.tm_hour,
        local_tm.tm_min,
        local_tm.tm_sec,
        millis);

    std::FILE* stream = (level >= LogLevel::Error) ? stderr : stdout;
    const char* color = level_to_ansi_color(level);
    const char* tag = level_to_tag(level);

    std::lock_guard<std::mutex> lock(g_log_mutex);
    std::fprintf(
        stream,
        "%s[%s] [%s] %.*s\033[0m\n",
        color,
        timestamp.data(),
        tag,
        static_cast<int>(message.size()),
        message.data());
    std::fflush(stream);
}

} // namespace KanVerse::Core
