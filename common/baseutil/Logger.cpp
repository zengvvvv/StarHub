#include "baseutil/Logger.h"
#include <mutex>
#include <fstream>
#include <iostream>

namespace Utils {

static std::mutex g_logMutex;
static std::string g_logPath;
static LogLevel g_logLevel = LogLevel::INFO;

void Logger::init(const std::string& logPath, LogLevel level) {
    std::lock_guard<std::mutex> lock(g_logMutex);
    g_logPath = logPath;
    g_logLevel = level;
}

static bool levelEnabled(LogLevel level) {
    return static_cast<int>(level) >= static_cast<int>(g_logLevel);
}

void Logger::log(LogLevel level, const std::string& message) {
    if (!levelEnabled(level)) return;
    std::lock_guard<std::mutex> lock(g_logMutex);
    if (!g_logPath.empty()) {
        std::ofstream ofs(g_logPath, std::ios::app);
        if (ofs.is_open()) {
            ofs << message << std::endl;
        } else {
            std::cout << message << std::endl;
        }
    } else {
        std::cout << message << std::endl;
    }
}

}
