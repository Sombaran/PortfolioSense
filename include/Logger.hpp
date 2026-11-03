#pragma once

#include <string_view>

namespace folio {

enum class LogLevel {
    debug,
    info,
    warning,
    error
};

class Logger {
public:
    static void setLevel(LogLevel level) noexcept;
    static LogLevel level() noexcept;
    static bool setLevelFromString(std::string_view value) noexcept;
    static bool enabled(LogLevel level) noexcept;
    static void log(LogLevel level, std::string_view message,
                    const char* file, int line);
};

} // namespace folio

#define FOLIO_LOG_DEBUG(message) do { \
    if (::folio::Logger::enabled(::folio::LogLevel::debug)) \
        ::folio::Logger::log(::folio::LogLevel::debug, (message), __FILE__, __LINE__); \
} while (false)
#define FOLIO_LOG_INFO(message) do { \
    if (::folio::Logger::enabled(::folio::LogLevel::info)) \
        ::folio::Logger::log(::folio::LogLevel::info, (message), __FILE__, __LINE__); \
} while (false)
#define FOLIO_LOG_WARNING(message) do { \
    if (::folio::Logger::enabled(::folio::LogLevel::warning)) \
        ::folio::Logger::log(::folio::LogLevel::warning, (message), __FILE__, __LINE__); \
} while (false)
#define FOLIO_LOG_ERROR(message) do { \
    if (::folio::Logger::enabled(::folio::LogLevel::error)) \
        ::folio::Logger::log(::folio::LogLevel::error, (message), __FILE__, __LINE__); \
} while (false)
