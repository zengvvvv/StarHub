#include "TopicManagerModule.h"
#include "baseutil/Logger.h"
#include "baseutil/Config.h"
#include "datatypes/DataTypes.h"
#include "sonic/sonic.h"

#ifdef PUBSUB_WITH_ZMQ
#include "zeromq/zmq.hpp"
#endif

namespace Module {

bool TopicManagerModule::load(const ModuleConfig& config) {
    if (!IModule::load(config)) return false;
    m_name = config.name;
    auto& cfg = Utils::Config::instance();
    m_bindAddress = cfg.getConfig("TopicManager", "bind_address", std::string("tcp://*:15001"));
    m_startPort = static_cast<uint16_t>(cfg.getConfig("TopicManager", "start_port", 15100));
    m_endPort = static_cast<uint16_t>(cfg.getConfig("TopicManager", "end_port", 15999));
    
    size_t count = m_endPort >= m_startPort ? (m_endPort - m_startPort + 1) : 0;
    if (count > 0) m_portBitmap.assign(count, false);
    else return false;
    
    BaseUtil::Logger::getInstance(m_name)->info("TopicManagerModule loaded. Bind: " + m_bindAddress);
    return true;
}

void TopicManagerModule::init() {
#ifdef PUBSUB_WITH_ZMQ
    try {
        m_context = std::make_unique<zmq::context_t>(1);
        m_socket = std::make_unique<zmq::socket_t>(*m_context, zmq::socket_type::rep);
        m_socket->set(zmq::sockopt::linger, 0);
        m_socket->bind(m_bindAddress);
        BaseUtil::Logger::getInstance(m_name)->info("TopicManager serving at " + m_bindAddress);
    } catch (const std::exception& e) {
        BaseUtil::Logger::getInstance(m_name)->error("Init failed: " + std::string(e.what()));
    }
#endif
}

bool TopicManagerModule::start() {
    if (m_run) return true;
    m_run = true;
    // N+0 Mode: Driven by Main Loop via execute()
    return true;
}

void TopicManagerModule::stop() {
    m_run = false;
    // N+0 Mode: No thread to join
}

void TopicManagerModule::unload() { stop(); }

bool TopicManagerModule::execute() {
    if (!m_run) return false;
#ifdef PUBSUB_WITH_ZMQ
    if (!m_socket) return false;
    zmq::message_t msg;
    try {
        if (m_socket->recv(msg, zmq::recv_flags::dontwait)) {
            std::string reqStr(static_cast<const char*>(msg.data()), msg.size());
            std::string respStr = handleRequest(reqStr);
            zmq::message_t resp(respStr.data(), respStr.size());
            m_socket->send(resp, zmq::send_flags::none);
        }
    } catch (const zmq::error_t& e) {
        if (e.num() != EAGAIN) {
             BaseUtil::Logger::getInstance(m_name)->error("ZMQ Recv error: " + std::string(e.what()));
        }
    }
#endif
    return true;
}

#ifdef PUBSUB_WITH_ZMQ
// void TopicManagerModule::serve() { ... } // Deprecated in N+0 mode
#endif

std::string TopicManagerModule::handleRequest(const std::string& s) {
    sonic_json::Document doc;
    doc.Parse(s);
    if (doc.HasParseError()) return "{\"error\":\"parse error\"}";

    if (!doc.HasMember("cmd")) return "{\"error\":\"missing cmd\"}";
    std::string cmd = doc["cmd"].GetString();
    
    if (cmd == "register") {
        std::vector<std::string> prefer;
        if (doc.HasMember("prefer") && doc["prefer"].IsArray()) {
            auto& arr = doc["prefer"];
            for (size_t i = 0; i < arr.Size(); ++i) prefer.push_back(arr[i].GetString());
        }
        if (doc.HasMember("topic") && doc.HasMember("owner")) {
            return replyPublishInit(doc["topic"].GetString(), doc["owner"].GetString(), prefer);
        }
    } else if (cmd == "subscribe" || cmd == "query") {
        if (doc.HasMember("topic")) {
            return replySubscribeQuery(doc["topic"].GetString());
        }
    } else if (cmd == "unregister") {
        if (doc.HasMember("topic") && doc.HasMember("owner")) {
            return replyUnregister(doc["topic"].GetString(), doc["owner"].GetString());
        }
    }
    return "{\"error\":\"unknown cmd or missing args\"}";
}

uint16_t TopicManagerModule::allocatePort() {
    for (size_t i = 0; i < m_portBitmap.size(); ++i) {
        if (!m_portBitmap[i]) {
            m_portBitmap[i] = true;
            return m_startPort + i;
        }
    }
    return 0;
}

void TopicManagerModule::releasePort(uint16_t port) {
    if (port >= m_startPort && port <= m_endPort) {
        size_t idx = port - m_startPort;
        if (idx < m_portBitmap.size()) m_portBitmap[idx] = false;
    }
}

std::string TopicManagerModule::replyPublishInit(const std::string& topic, const std::string& owner, const std::vector<std::string>& prefer) {
    if (m_topicTable.find(topic) != m_topicTable.end()) {
        auto& info = m_topicTable[topic];
        if (info.owner == owner) {
            sonic_json::Document resp;
            auto& alloc = resp.GetAllocator();
            resp.SetObject();
            resp.AddMember("success", sonic_json::Node(true), alloc);
            // Construct string first to ensure lifetime or copy
            std::string ep = "tcp://*:" + std::to_string(info.port);
            resp.AddMember("endpoint", sonic_json::Node(ep, alloc), alloc);
            
            sonic_json::WriteBuffer buffer;
            resp.Serialize(buffer);
            return buffer.ToString();
        }
        return "{\"success\":false,\"error\":\"Topic exists\"}";
    }
    
    uint16_t port = allocatePort();
    if (port == 0) return "{\"success\":false,\"error\":\"No ports\"}";
    
    Utils::TopicInfo info;
    info.topic = topic;
    info.owner = owner;
    info.port = port;
    info.address = "tcp://127.0.0.1:" + std::to_string(port);
    m_topicTable[topic] = info;
    
    sonic_json::Document resp;
    auto& alloc = resp.GetAllocator();
    resp.SetObject();
    resp.AddMember("success", sonic_json::Node(true), alloc);
    std::string endpoint = "tcp://*:" + std::to_string(port);
    resp.AddMember("endpoint", sonic_json::Node(endpoint, alloc), alloc);
    
    sonic_json::WriteBuffer buffer;
    resp.Serialize(buffer);
    return buffer.ToString();
}

std::string TopicManagerModule::replySubscribeQuery(const std::string& topic) {
    std::string endpoints;
    bool first = true;
    for (const auto& pair : m_topicTable) {
        bool match = false;
        if (topic.back() == '*') {
             std::string prefix = topic.substr(0, topic.size() - 1);
             if (pair.first.rfind(prefix, 0) == 0) match = true;
        } else {
             if (pair.first == topic) match = true;
        }

        if (match) {
            if (!first) endpoints += ";";
            endpoints += pair.second.address;
            first = false;
        }
    }
    
    sonic_json::Document resp;
    auto& alloc = resp.GetAllocator();
    resp.SetObject();
    resp.AddMember("success", sonic_json::Node(true), alloc);
    resp.AddMember("endpoint", sonic_json::Node(endpoints, alloc), alloc);
    
    sonic_json::WriteBuffer buffer;
    resp.Serialize(buffer);
    return buffer.ToString();
}

std::string TopicManagerModule::replyUnregister(const std::string& topic, const std::string& owner) {
    auto it = m_topicTable.find(topic);
    if (it != m_topicTable.end() && it->second.owner == owner) {
        releasePort(it->second.port);
        m_topicTable.erase(it);
        return "{\"success\":true}";
    }
    return "{\"success\":false}";
}

}
