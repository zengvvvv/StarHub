#include "baseutil/Logger.h"
#include <spdlog/spdlog.h>
#include <spdlog/sinks/base_sink.h>
#include <zeromq/zmq.hpp>
#include <mutex>
#include <iostream>

namespace BaseUtil {

// Static members
std::mutex Logger::s_mutex;
std::unordered_map<std::string, std::shared_ptr<Logger>> Logger::s_instances;
std::string Logger::s_zmqAddress;

// ZmqSink Implementation
template<typename Mutex>
class ZmqSink : public spdlog::sinks::base_sink<Mutex> {
public:
    explicit ZmqSink(const std::string& address, const std::string& moduleName, bool bindMode = false) 
        : m_moduleName(moduleName) {
        try {
            m_context = std::make_shared<zmq::context_t>(1);
            m_socket = std::make_unique<zmq::socket_t>(*m_context, ZMQ_PUSH);
            // Set SNDTIMEO to prevent blocking if receiver is down
            int timeout = 100; // 100ms
            m_socket->set(zmq::sockopt::sndtimeo, timeout);
            
            if (bindMode) {
                m_socket->bind(address);
            } else {
                m_socket->connect(address);
            }
        } catch (const zmq::error_t& e) {
            std::cerr << "ZmqSink Init Error: " << e.what() << std::endl;
        }
    }

protected:
    void sink_it_(const spdlog::details::log_msg& msg) override {
        if (!m_socket) return;

        try {
            spdlog::memory_buf_t formatted;
            spdlog::sinks::base_sink<Mutex>::formatter_->format(msg, formatted);
            
            // Format: [ModuleName] [Level] Payload
            // Note: spdlog formatter already formats the payload, we just need to add module info if not present
            // But the design says "Receive message and parse [ModuleName]".
            // So we prepend ModuleName.
            
            std::string payload = fmt::to_string(formatted);
            std::string finalMsg = "[" + m_moduleName + "] " + payload;

            zmq::message_t message(finalMsg.size());
            memcpy(message.data(), finalMsg.data(), finalMsg.size());
            
            // Send with DONTWAIT to avoid blocking
            m_socket->send(message, zmq::send_flags::dontwait);
        } catch (const zmq::error_t& e) {
            // Silently fail or print to stderr? Stderr is safer to avoid recursive logging loop
            // std::cerr << "ZmqSink Send Error: " << e.what() << std::endl;
        }
    }

    void flush_() override {
        // ZMQ handles its own flushing usually, but we can't force flush a PUSH socket easily
    }

private:
    std::string m_moduleName;
    std::shared_ptr<zmq::context_t> m_context;
    std::unique_ptr<zmq::socket_t> m_socket;
};

// Logger Implementation

std::shared_ptr<Logger> Logger::getInstance(const std::string& moduleName) {
    std::lock_guard<std::mutex> lock(s_mutex);
    auto it = s_instances.find(moduleName);
    if (it != s_instances.end()) {
        return it->second;
    }

    // Create new instance using private constructor via helper or friend? 
    // std::make_shared can't access private constructor.
    // Use a local struct or raw pointer.
    struct make_shared_enabler : public Logger {
        make_shared_enabler(const std::string& n) : Logger(n) {}
    };
    
    auto instance = std::make_shared<make_shared_enabler>(moduleName);
    instance->init(); // Initialize logger
    s_instances[moduleName] = instance;
    return instance;
}

void Logger::initGlobalConfig(const std::string& zmqAddress) {
    std::lock_guard<std::mutex> lock(s_mutex);
    s_zmqAddress = zmqAddress;
}

Logger::Logger(const std::string& moduleName) 
    : m_moduleName(moduleName) {
}

void Logger::init() {
    // If no ZMQ address set, default to localhost:15004 (LogManager default)
    std::string addr = s_zmqAddress.empty() ? "tcp://localhost:15004" : s_zmqAddress;
    
    // Create sink
    auto sink = std::make_shared<ZmqSink<std::mutex>>(addr, m_moduleName);
    
    // Create spdlog logger
    m_logger = std::make_shared<spdlog::logger>(m_moduleName, sink);
    
    // Set default pattern and level
    // Pattern: [%H:%M:%S.%e] [%l] %v (We rely on sink to add ModuleName)
    m_logger->set_pattern("[%H:%M:%S.%e] [%l] %v");
    m_logger->set_level(spdlog::level::trace);
    m_logger->flush_on(spdlog::level::err);
}

void Logger::setZmqSink(const std::string& address, bool bindMode) {
    if (!m_logger) return;
    auto sink = std::make_shared<ZmqSink<std::mutex>>(address, m_moduleName, bindMode);
    m_logger->sinks() = { sink };
}

void Logger::info(const std::string& msg) {
    if (m_logger) m_logger->info(msg);
}

void Logger::error(const std::string& msg) {
    if (m_logger) m_logger->error(msg);
}

void Logger::warn(const std::string& msg) {
    if (m_logger) m_logger->warn(msg);
}

void Logger::debug(const std::string& msg) {
    if (m_logger) m_logger->debug(msg);
}

} // namespace BaseUtil
