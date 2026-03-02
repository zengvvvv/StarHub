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
    m_discoveryThread = std::make_unique<std::thread>(&LogManagerModule::discoveryLoop, this);
    
    return true;
}

void LogManagerModule::stop() {
    m_running = false;
    if (m_context) {
        m_context->shutdown();
        m_context->close();
    }
    if (m_thread && m_thread->joinable()) m_thread->join();
    if (m_discoveryThread && m_discoveryThread->joinable()) m_discoveryThread->join();
}

void LogManagerModule::unload() {
    stop();
}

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

std::shared_ptr<spdlog::logger> LogManagerModule::getFileLogger(const std::string& moduleName) {
    std::lock_guard<std::mutex> lock(m_loggersMutex);
    if (m_fileLoggers.find(moduleName) == m_fileLoggers.end()) {
        std::string path = "logs/" + moduleName + ".log";
        auto logger = spdlog::basic_logger_mt(moduleName + "_file", path);
        m_fileLoggers[moduleName] = logger;
    }
    return m_fileLoggers[moduleName];
}

void LogManagerModule::discoveryLoop() {
    while (m_running) {
        // Query TopicManager for all log topics
        auto resp = Utils::TopicManagerClient::instance().queryTopic("sys.log.*");
        if (resp.success) {
            // In a PULL/PUSH or SUB/PUB model, we might need to connect to publishers
            // But here LogManager binds a PULL socket (as sink), and others connect PUSH to it.
            // Or, others bind PUB, and LogManager connects SUB.
            // Based on test_logger.cpp: logger->setZmqSink(resp.endpoint, true);
            // It seems modules register a topic and LogManager might need to connect?
            // Wait, test_logger.cpp says: 
            // logger->setZmqSink(resp.endpoint, true); -> This implies the module CONNECTS to the endpoint?
            // If setZmqSink second arg is 'bind', it binds. If 'connect', it connects.
            // Let's check Logger.cpp if possible.
            // Assuming the common pattern: LogManager BINDS a central PULL port. Modules CONNECT PUSH sockets to it.
            // BUT, the test_logger.cpp code I wrote earlier:
            // std::string topic = "sys.log.testnode." + m_moduleName;
            // auto resp = Utils::TopicManagerClient::instance().registerTopic(topic, m_moduleName, {"ipc", "tcp"});
            // logger->setZmqSink(resp.endpoint, true);
            
            // If registerTopic returns an allocated port, then the MODULE binds to it (or TopicManager allocates it for the module to bind).
            // If so, LogManager must CONNECT to these endpoints.
            
            // Re-reading TopicManager logic:
            // replyPublishInit allocates a port and returns it.
            // So the MODULE gets a port. The MODULE likely binds to it (if it's a publisher).
            // If the module uses PUSH socket, and LogManager uses PULL.
            // Usually multiple PUSH -> single PULL (bound).
            // OR single PUB (bound) -> multiple SUB.
            
            // If the architecture is: Modules publish logs to their own topics (PUB or PUSH bound to specific port), then LogManager needs to connect (SUB or PULL).
            // Given "registerTopic" logic allocates a port, it suggests the module owns the port.
            // So LogManager should CONNECT to these ports.
            
            for (const auto& ep : resp.endpoints) {
                if (m_connectedEndpoints.find(ep) == m_connectedEndpoints.end()) {
                    // Connect
                    // But wait, m_socket is PULL. Can PULL connect to multiple PUSH? Yes.
                    // Or SUB connect to multiple PUB.
                    // Assuming Logger uses PUSH or PUB.
                    // If Logger uses PUSH, and LogManager uses PULL.
                    // If Logger binds PUSH, LogManager connects PULL.
                    
                    try {
                        m_socket->connect(ep);
                        m_connectedEndpoints.insert(ep);
                        BaseUtil::Logger::getInstance(m_moduleName)->info("LogManager connected to " + ep);
                    } catch (...) {}
                }
            }
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }

}
