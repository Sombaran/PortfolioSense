#include "Logger.hpp"

#include <atomic>
#include <chrono>
#include <cctype>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>

namespace folio {
namespace {

std::atomic<LogLevel> g_level{LogLevel::info};
std::mutex g_outputMutex;

const char* levelName(LogLevel level) {
    switch (level) {
    case LogLevel::debug: return "DEBUG";
    case LogLevel::info: return "INFO";
    case LogLevel::warning: return "WARNING";
    case LogLevel::error: return "ERROR";
    }
    return "UNKNOWN";
}

std::string safeMessage(std::string_view message) {
    constexpr std::size_t maxMessageLength = 4096;
    const std::size_t length = message.size() > maxMessageLength
        ? maxMessageLength : message.size();
    std::string result;
    result.reserve(length);
    for (std::size_t index = 0; index < length; ++index) {
        const auto character = static_cast<unsigned char>(message[index]);
        result.push_back(std::iscntrl(character) ? ' ' : static_cast<char>(character));
    }
    if (message.size() > maxMessageLength) result += "...";
    return result;
}

std::string timestamp() {
    const auto now = std::chrono::system_clock::now();
    const auto time = std::chrono::system_clock::to_time_t(now);
    std::tm localTime{};
#ifdef _WIN32
    localtime_s(&localTime, &time);
#else
    localtime_r(&time, &localTime);
#endif
    const auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count() % 1000;
    std::ostringstream result;
    result << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S")
           << '.' << std::setw(3) << std::setfill('0') << milliseconds;
    return result.str();
}

} // namespace

void Logger::setLevel(LogLevel level) noexcept {
    g_level.store(level, std::memory_order_relaxed);
}

LogLevel Logger::level() noexcept {
    return g_level.load(std::memory_order_relaxed);
}

bool Logger::setLevelFromString(std::string_view value) noexcept {
    if (value == "debug") setLevel(LogLevel::debug);
    else if (value == "info") setLevel(LogLevel::info);
    else if (value == "warning") setLevel(LogLevel::warning);
    else if (value == "error") setLevel(LogLevel::error);
    else return false;
    return true;
}

bool Logger::enabled(LogLevel level) noexcept {
    return static_cast<int>(level) >= static_cast<int>(Logger::level());
}

void Logger::log(LogLevel level, std::string_view message,
                 const char* file, int line) {
    if (!enabled(level)) return;
    const char* source = file ? file : "";
    const char* basename = source;
    for (const char* character = source; *character; ++character) {
        if (*character == '/' || *character == '\\') basename = character + 1;
    }

    std::lock_guard<std::mutex> lock(g_outputMutex);
    std::clog << '[' << timestamp() << "] [" << levelName(level) << "] ["
              << basename << ':' << line << "] " << safeMessage(message) << '\n';
    std::clog.flush();
}

} // namespace folio
