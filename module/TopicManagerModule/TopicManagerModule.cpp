#include "TopicManagerModule.h"
#include "baseutil/Logger.h"
#include "baseutil/Config.h"
#include "datatypes/DataTypes.h"
#include <iostream>
#include <sstream>

#ifdef PUBSUB_WITH_ZMQ
#include "zmq.hpp"
#endif

namespace Module {

bool TopicManagerModule::load(const ModuleConfig& config) {
    m_name = config.name;
    auto& cfg = Utils::Config::instance();
    // Use module name "TopicManager" as section
    m_bindAddress = cfg.getConfig("TopicManager", "bind_address", std::string("tcp://*:15001"));
    m_startPort = static_cast<uint16_t>(cfg.getConfig("TopicManager", "start_port", 15100));
    m_endPort = static_cast<uint16_t>(cfg.getConfig("TopicManager", "end_port", 15999));
    
    size_t count = m_endPort >= m_startPort ? (m_endPort - m_startPort + 1) : 0;
    if (count > 0) {
        m_portBitmap.assign(count, false);
    } else {
        Utils::Logger::log(Utils::LogLevel::ERROR, "Invalid port range for TopicManagerModule");
        return false;
    }
    
    Utils::Logger::log(Utils::LogLevel::INFO, "TopicManagerModule loaded. Bind: " + m_bindAddress + 
        ", Ports: " + std::to_string(m_startPort) + "-" + std::to_string(m_endPort));
    return true;
}

void TopicManagerModule::init() {
    // Initialization logic if any
}

bool TopicManagerModule::start() {
    if (m_run) return true;
    m_run = true;
#ifdef PUBSUB_WITH_ZMQ
    m_th = std::thread(&TopicManagerModule::serve, this);
#endif
    return true;
}

void TopicManagerModule::stop() {
    m_run = false;
#ifdef PUBSUB_WITH_ZMQ
    // We need to break the zmq loop. Usually by connecting to it and sending a stop signal or using a poller with timeout.
    // For simplicity here, we just detach or let it run until process exit if it doesn't support clean shutdown easily without context termination.
    // But better to use context shutdown if we had shared context. Here we use local context in serve().
    // We will just join if possible.
#endif
    if (m_th.joinable()) m_th.join();
}

void TopicManagerModule::unload() {
    stop();
}

#ifdef PUBSUB_WITH_ZMQ
void TopicManagerModule::serve() {
    zmq::context_t ctx(1);
    zmq::socket_t sock(ctx, zmq::socket_type::rep);
    try {
        sock.bind(m_bindAddress);
    } catch (const zmq::error_t& e) {
        Utils::Logger::log(Utils::LogLevel::ERROR, "TopicManager failed to bind " + m_bindAddress + ": " + e.what());
        return;
    }
    
    while (m_run) {
        zmq::message_t msg;
        try {
            // Use a timeout to allow checking m_run
            sock.set(zmq::sockopt::rcvtimeo, 500); 
            auto res = sock.recv(msg, zmq::recv_flags::none);
            if (!res) continue; // Timeout
            
            std::string reqStr(static_cast<const char*>(msg.data()), msg.size());
            std::string respStr = handleRequest(reqStr);
            
            zmq::message_t resp(respStr.data(), respStr.size());
            sock.send(resp, zmq::send_flags::none);
        } catch (const zmq::error_t& e) {
            Utils::Logger::log(Utils::LogLevel::ERROR, "TopicManager serve error: " + std::string(e.what()));
            if (e.num() == ETERM) break;
        }
    }
}
#endif

std::string TopicManagerModule::handleRequest(const std::string& s) {
    Utils::TopicRequest req("", "", "", {});
    if (!req.decode(s)) {
        Utils::TopicResponse resp(false, "", "decode error");
        return resp.encode();
    }
    
    if (req.type == "PUBLISH_INIT") {
        return replyPublishInit(req.topic, req.owner, req.prefer);
    } else if (req.type == "SUBSCRIBE_QUERY") {
        return replySubscribeQuery(req.topic);
    } else if (req.type == "UNREGISTER") {
        return replyUnregister(req.topic, req.owner);
    } else if (req.type == "PING") {
        Utils::TopicResponse resp(true, "", "");
        return resp.encode();
    }
    
    Utils::TopicResponse resp(false, "", "unknown type");
    return resp.encode();
}

uint16_t TopicManagerModule::allocatePort() {
    for (size_t i = 0; i < m_portBitmap.size(); ++i) {
        if (!m_portBitmap[i]) {
            m_portBitmap[i] = true;
            return m_startPort + static_cast<uint16_t>(i);
        }
    }
    return 0;
}

void TopicManagerModule::releasePort(uint16_t port) {
    if (port >= m_startPort && port <= m_endPort) {
        size_t idx = port - m_startPort;
        if (idx < m_portBitmap.size()) {
            m_portBitmap[idx] = false;
        }
    }
}

std::string TopicManagerModule::replyPublishInit(const std::string& topic, const std::string& owner, const std::vector<std::string>& prefer) {
    // Check if exists
    if (m_topicTable.find(topic) != m_topicTable.end()) {
        // Already exists
        Utils::TopicResponse resp(true, m_topicTable[topic].address, "");
        return resp.encode();
    }
    
    // Allocate port
    uint16_t port = allocatePort();
    if (port == 0) {
        Utils::TopicResponse resp(false, "", "no ports");
        return resp.encode();
    }
    
    std::string endpoint = "tcp://*:" + std::to_string(port); // In reality should use host IP
    // But for now binding to * is fine for the publisher
    // Wait, the endpoint returned to publisher is what THEY bind to.
    // The endpoint returned to SUBSCRIBER is what they connect to.
    // Usually Pub/Sub in ZMQ: Publisher binds, Subscriber connects.
    // So we return "tcp://*:PORT" to publisher to bind.
    
    Utils::TopicInfo info;
    info.address = endpoint;
    info.port = port;
    info.mode = Utils::PublishMode::ZmqTcp;
    m_topicTable[topic] = info;
    
    Utils::TopicResponse resp(true, endpoint, "");
    return resp.encode();
}

std::string TopicManagerModule::replySubscribeQuery(const std::string& topic) {
    if (m_topicTable.find(topic) != m_topicTable.end()) {
        // We need to return the connect address.
        // If publisher bound to "tcp://*:PORT", subscriber needs "tcp://HOST:PORT".
        // For local dev, localhost is fine.
        std::string ep = m_topicTable[topic].address;
        // Replace * with localhost for simplicity in this env
        size_t pos = ep.find("*");
        if (pos != std::string::npos) {
            ep.replace(pos, 1, "localhost");
        }
        Utils::TopicResponse resp(true, ep, "");
        return resp.encode();
    }
    Utils::TopicResponse resp(false, "", "not found");
    return resp.encode();
}

std::string TopicManagerModule::replyUnregister(const std::string& topic, const std::string& owner) {
    auto it = m_topicTable.find(topic);
    if (it != m_topicTable.end()) {
        // Extract port and release
        // ... simple parsing ...
        // Remove
        m_topicTable.erase(it);
        Utils::TopicResponse resp(true, "", "");
        return resp.encode();
    }
    Utils::TopicResponse resp(false, "", "not found");
    return resp.encode();
}

}
