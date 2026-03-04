#include "LogManagerModule.h"
#include "baseutil/Logger.h"
#include "baseutil/Config.h"
#include "pubsub/TopicManagerClient.h"
#include "spdlog/sinks/basic_file_sink.h"
#include <iostream>
#include <filesystem>

namespace Module {

LogManagerModule::LogManagerModule() : m_running(false) {}

LogManagerModule::~LogManagerModule() {
    stop();
}

bool LogManagerModule::load(const ModuleConfig& config) {
    if (!IModule::load(config)) return false;
    return true;
}

void LogManagerModule::init() {
    if (!std::filesystem::exists("logs")) {
        std::filesystem::create_directory("logs");
    }
}
*/

bool LogManagerModule::start() {
    if (m_running) return true;
    m_running = true;
    
    m_context = std::make_shared<zmq::context_t>(1);
    m_socket = std::make_unique<zmq::socket_t>(*m_context, zmq::socket_type::pull);
    m_socket->set(zmq::sockopt::rcvtimeo, 500); // Set timeout to avoid blocking forever
    
    // Bind to a local address for log collection
    // In a real scenario, this might be dynamic or configured
    auto& cfg = Utils::Config::instance();
    std::string bindAddr = cfg.getConfig("LogManager", "bind_address", std::string("tcp://*:15554"));
    
    try {
        m_socket->bind(bindAddr);
        BaseUtil::Logger::getInstance(m_moduleName)->info("LogManager bound to " + bindAddr);
    } catch (const zmq::error_t& e) {
        BaseUtil::Logger::getInstance(m_moduleName)->error("LogManager bind error: " + std::string(e.what()));
        BaseUtil::Logger::getInstance(m_moduleName)->error("LogManager bind error: " + std::string(e.what()) + " Addr: " + bindAddr);
        return false;
    }

    m_thread = std::make_unique<std::thread>(&LogManagerModule::run, this);
    // m_discoveryThread = std::make_unique<std::thread>(&LogManagerModule::discoveryLoop, this);
    
    // N+0 Mode: Threads are replaced by execute()
    // m_thread.reset(); 
    // m_discoveryThread.reset();
    
    return true;
}

void LogManagerModule::stop() {
    m_running = false;
    if (m_context) {
        m_context->shutdown();
        m_context->close();
    }
    // N+0 Mode: No threads to join
    // if (m_thread && m_thread->joinable()) m_thread->join();
    // if (m_discoveryThread && m_discoveryThread->joinable()) m_discoveryThread->join();
}

void LogManagerModule::unload() {
    stop();
}

// N+0 Mode: Deprecated
/*
void LogManagerModule::run() {
    while (m_running) {
        try {
            zmq::message_t msg;
            auto res = m_socket->recv(msg, zmq::recv_flags::none);
            if (!res || msg.empty()) continue;
            
            std::string logMsg(static_cast<const char*>(msg.data()), msg.size());
            
            // Format: [ModuleName] Level: Message
            // Simple parsing
            size_t bracketEnd = logMsg.find(']');
            if (bracketEnd != std::string::npos && logMsg.front() == '[') {
                std::string moduleName = logMsg.substr(1, bracketEnd - 1);
                auto logger = getFileLogger(moduleName);
                if (logger) {
                    logger->info(logMsg); 
                    logger->flush();
                }
            } else {
                 // Fallback
                 auto logger = getFileLogger("Unknown");
                 logger->info(logMsg);
                 logger->flush();
            }
            
        } catch (const zmq::error_t& e) {
            if (e.num() == ETERM) break;
        }
    }
}
*/

std::shared_ptr<spdlog::logger> LogManagerModule::getFileLogger(const std::string& moduleName) {
    std::lock_guard<std::mutex> lock(m_loggersMutex);
    if (m_fileLoggers.find(moduleName) == m_fileLoggers.end()) {
        std::string path = "logs/" + moduleName + ".log";
        auto logger = spdlog::basic_logger_mt(moduleName + "_file", path);
        m_fileLoggers[moduleName] = logger;
    }
    return m_fileLoggers[moduleName];
}

// N+0 Mode: Deprecated
/*
void LogManagerModule::discoveryLoop() {
    while (m_running) {
        // Query TopicManager for all log topics
        auto resp = Utils::TopicManagerClient::instance().queryTopic("sys.log.*");
        if (resp.success) {
            // ... (omitted logic)
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}
*/
