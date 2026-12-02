#include "doomlike/Logger.h"
#include <fmt/base.h>
#include <vector>

using namespace DoomlikeCore;

void Logger::AddMessageToBuffer(LogMessage message) {
    if (instance().mBuffer.capacity() >= MAX_LOG_MESSAGE_COUNT) {
        instance().mBuffer.clear();
    }
    instance().mBuffer.emplace_back(message);
}

const std::vector<LogMessage>& Logger::GetBuffer() { return instance().mBuffer; }
