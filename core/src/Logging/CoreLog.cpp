#include "CoreLog.h"
#include "doomlike/Logger.h"
#include <format>
#include <spdlog/spdlog.h>
#include <string>
using namespace DoomlikeCore;

void Log::Info(const char* msg) {
#ifdef DOOMLIKE_DEBUG
    Logger::AddMessageToBuffer(
        LogMessage{.msg = msg, .level = LogLevel::Info, .src = LogSource::Core}
    );
    spdlog::info(std::format("[CORE] -> {}", msg));
#endif
}
void Log::Info(std::string msg) {
#ifdef DOOMLIKE_DEBUG
    Logger::AddMessageToBuffer(
        LogMessage{.msg = msg, .level = LogLevel::Info, .src = LogSource::Core}
    );
    spdlog::info(std::format("[CORE] -> {}", msg));
#endif
}

void Log::Warn(const char* msg) {
#ifdef DOOMLIKE_DEBUG
    Logger::AddMessageToBuffer(
        LogMessage{.msg = msg, .level = LogLevel::Warning, .src = LogSource::Core}
    );
    spdlog::warn(std::format("[CORE] -> {}", msg));
#endif
}

void Log::Warn(std::string msg) {
#ifdef DOOMLIKE_DEBUG
    Logger::AddMessageToBuffer(
        LogMessage{.msg = msg, .level = LogLevel::Warning, .src = LogSource::Core}
    );
    spdlog::warn(std::format("[CORE] -> {}", msg));
#endif
}

void Log::Error(const char* msg) {
#ifdef DOOMLIKE_DEBUG
    Logger::AddMessageToBuffer(
        LogMessage{.msg = msg, .level = LogLevel::Error, .src = LogSource::Core}
    );
    spdlog::error(std::format("[CORE] -> {}", msg));
#endif
}
void Log::Error(std::string msg) {
#ifdef DOOMLIKE_DEBUG
    Logger::AddMessageToBuffer(
        LogMessage{.msg = msg, .level = LogLevel::Error, .src = LogSource::Core}
    );
    spdlog::error(std::format("[CORE] -> {}", msg));
#endif
}
