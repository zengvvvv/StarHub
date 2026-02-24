#pragma once
#include <string>

namespace Utils {

enum class LogLevel { DEBUG, INFO, WARN, ERROR, FATAL };

class Logger {
public:
    static void init(const std::string& logPath, LogLevel level);
    static void log(LogLevel level, const std::string& message);
};

}
