#ifndef BASEUTIL_LOGGER_H
#define BASEUTIL_LOGGER_H

#include <string>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <spdlog/fmt/fmt.h>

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

// ============================================================================
// Logging Macros
// ============================================================================

// System Log (LOGS_*): Writes to "System" module log
// Used in App, Thread Monitor, Config changes, etc.
// EFFICIENCY NOTE: These macros use function-scope static variables (Magic Statics).
// The Logger::getInstance() call only happens ONCE per macro call site.
// Subsequent calls bypass the mutex/map lookup, ensuring minimal overhead for high-frequency logging.
#define LOGS_INFO(...) \
    do { \
        static std::shared_ptr<BaseUtil::Logger> s_sysLogger = BaseUtil::Logger::getInstance("System"); \
        s_sysLogger->info(fmt::format(__VA_ARGS__)); \
    } while(0)

#define LOGS_WARN(...) \
    do { \
        static std::shared_ptr<BaseUtil::Logger> s_sysLogger = BaseUtil::Logger::getInstance("System"); \
        s_sysLogger->warn(fmt::format(__VA_ARGS__)); \
    } while(0)

#define LOGS_ERROR(...) \
    do { \
        static std::shared_ptr<BaseUtil::Logger> s_sysLogger = BaseUtil::Logger::getInstance("System"); \
        s_sysLogger->error(fmt::format(__VA_ARGS__)); \
    } while(0)

#define LOGS_DEBUG(...) \
    do { \
        static std::shared_ptr<BaseUtil::Logger> s_sysLogger = BaseUtil::Logger::getInstance("System"); \
        s_sysLogger->debug(fmt::format(__VA_ARGS__)); \
    } while(0)

// Module Log (LOGM_*): Writes to specified module log
// Usage: LOGM_INFO("MyModule", "Message with param: {}", param)
#define LOGM_INFO(module, ...) \
    do { \
        static std::shared_ptr<BaseUtil::Logger> s_modLogger = BaseUtil::Logger::getInstance(module); \
        s_modLogger->info(fmt::format(__VA_ARGS__)); \
    } while(0)

#define LOGM_WARN(module, ...) \
    do { \
        static std::shared_ptr<BaseUtil::Logger> s_modLogger = BaseUtil::Logger::getInstance(module); \
        s_modLogger->warn(fmt::format(__VA_ARGS__)); \
    } while(0)

#define LOGM_ERROR(module, ...) \
    do { \
        static std::shared_ptr<BaseUtil::Logger> s_modLogger = BaseUtil::Logger::getInstance(module); \
        s_modLogger->error(fmt::format(__VA_ARGS__)); \
    } while(0)

#define LOGM_DEBUG(module, ...) \
    do { \
        static std::shared_ptr<BaseUtil::Logger> s_modLogger = BaseUtil::Logger::getInstance(module); \
        s_modLogger->debug(fmt::format(__VA_ARGS__)); \
    } while(0)

} // namespace BaseUtil

#endif // BASEUTIL_LOGGER_H
