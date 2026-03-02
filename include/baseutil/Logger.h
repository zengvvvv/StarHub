#ifndef BASEUTIL_LOGGER_H
#define BASEUTIL_LOGGER_H

#include <string>
#include <memory>
#include <mutex>
#include <unordered_map>

// Forward declaration to avoid exposing spdlog headers in public interface
namespace spdlog {
    class logger;
}

namespace BaseUtil {

class Logger {
public:
    // Delete copy constructor and assignment operator
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    // Get Logger instance for a specific module
    static std::shared_ptr<Logger> getInstance(const std::string& moduleName);

    // Initialize global ZMQ configuration (call once at startup)
    static void initGlobalConfig(const std::string& zmqAddress);

    // Update ZMQ Sink (e.g. after TopicManager registration)
    void setZmqSink(const std::string& address, bool bindMode);

    // Logging methods
    void info(const std::string& msg);
    void error(const std::string& msg);
    void warn(const std::string& msg);
    void debug(const std::string& msg);

private:
    // Private constructor
    explicit Logger(const std::string& moduleName);

    // Internal initialization
    void init();

    std::string m_moduleName;
    std::shared_ptr<spdlog::logger> m_logger;

    // Static members for singleton management
    static std::mutex s_mutex;
    static std::unordered_map<std::string, std::shared_ptr<Logger>> s_instances;
    static std::string s_zmqAddress;
};

} // namespace BaseUtil

#endif // BASEUTIL_LOGGER_H
