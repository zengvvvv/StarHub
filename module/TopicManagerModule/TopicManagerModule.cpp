#include "modulecore/IModule.h"
#include "baseutil/Logger.h"
#include "pubsub/PublishMode.h"
#include "pubsub/TopicInfo.h"
#ifdef PUBSUB_WITH_ZMQ
#include "zmq.hpp"
#endif
#include <atomic>
#include <thread>
#include <map>
#include <vector>
#include <sstream>
#include <algorithm>
#include "sonic/sonic.h"
using namespace Module;
using namespace Utils;

class TopicManagerModuleImpl : public IModule {
public:
    bool load(const ModuleConfig& config) override {
        m_name = config.name.empty() ? "TopicManagerModule" : config.name;
        return true;
    }
    void init() override {
        Logger::init("", LogLevel::DEBUG);
    }
    bool start() override {
#ifdef PUBSUB_WITH_ZMQ
        m_run = true;
        m_th = std::thread([this](){ this->serve(); });
        Logger::log(LogLevel::INFO, "[TopicManager] REP server starting on tcp://*:15500");
        return true;
#else
        return true;
#endif
    }
    void stop() override {
        m_run = false;
        if (m_th.joinable()) m_th.join();
    }
    void unload() override {
        m_topicTable.clear();
        m_portBitmap.clear();
    }
private:
    std::string m_name;
    std::atomic<bool> m_run{false};
    std::thread m_th;
    std::map<std::string, TopicInfo> m_topicTable;
    std::vector<bool> m_portBitmap; // [startPort..endPort]
    uint16_t m_startPort = 17000;
    uint16_t m_endPort = 17999;

#ifdef PUBSUB_WITH_ZMQ
    void serve() {
        zmq::context_t ctx(1);
        zmq::socket_t rep(ctx, zmq::socket_type::rep);
        rep.bind("tcp://*:15500");
        while (m_run.load()) {
            zmq::message_t req;
            if (!rep.recv(req, zmq::recv_flags::dontwait)) {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
                continue;
            }
            std::string payload(static_cast<const char*>(req.data()), req.size());
            Logger::log(LogLevel::DEBUG, "[TopicManager][REQ] " + payload);
            std::string rsp = handleRequest(payload);
            zmq::message_t msg(rsp.data(), rsp.size());
            rep.send(msg, zmq::send_flags::none);
            Logger::log(LogLevel::DEBUG, "[TopicManager][REP] " + rsp);
        }
        rep.close();
    }
#endif

    std::string handleRequest(const std::string& s) {
        sonic_json::Document doc;
        doc.Parse(s);
        if (!doc.HasParseError() && doc.IsObject()) {
            auto mt = doc.FindMember("type");
            auto tt = doc.FindMember("topic");
            auto ow = doc.FindMember("owner");
            std::string type = (mt != doc.MemberEnd() && mt->value.IsString()) ? mt->value.GetString() : "";
            std::string topic = (tt != doc.MemberEnd() && tt->value.IsString()) ? tt->value.GetString() : "";
            std::string owner = (ow != doc.MemberEnd() && ow->value.IsString()) ? ow->value.GetString() : "";
            bool preferTcpFirst = false;
            auto pr = doc.FindMember("prefer");
            if (pr != doc.MemberEnd() && pr->value.IsArray() && pr->value.Size() > 0 && pr->value[0].IsString()) {
                std::string first = pr->value[0].GetString();
                preferTcpFirst = (first == "tcp");
            }
            if (type == "PUBLISH_INIT") {
                return replyPublishInit(topic, owner, preferTcpFirst ? "[\"tcp\",\"inproc\"]" : "[\"inproc\",\"tcp\"]");
            } else if (type == "SUBSCRIBE_QUERY") {
                return replySubscribeQuery(topic);
            } else if (type == "UNREGISTER") {
                return replyUnregister(topic, owner);
            } else if (type == "PING") {
                sonic_json::Document rd;
                rd.SetObject();
                auto& alloc = rd.GetAllocator();
                rd.AddMember("ok", sonic_json::Node("true"), alloc);
                sonic_json::WriteBuffer wb;
                rd.Serialize(wb);
                return wb.ToString();
            }
        } else {
            // 兼容旧文本协议
            if (s.rfind("REGISTER ", 0) == 0) {
                auto sp1 = s.find(' ');
                auto sp2 = s.find(' ', sp1 + 1);
                auto sp3 = s.find(' ', sp2 + 1);
                std::string topic = s.substr(sp1 + 1, sp2 - sp1 - 1);
                std::string owner = (sp3 != std::string::npos) ? s.substr(sp3 + 1) : "publisher";
                return replyPublishInit(topic, owner, "[\"tcp\",\"inproc\"]");
            } else if (s.rfind("QUERY ", 0) == 0) {
                auto sp1 = s.find(' ');
                auto sp2 = s.find(' ', sp1 + 1);
                std::string topic = s.substr(sp1 + 1, (sp2==std::string::npos? s.size(): sp2) - sp1 - 1);
                return replySubscribeQuery(topic);
            } else if (s.rfind("UNREGISTER ", 0) == 0) {
                auto sp1 = s.find(' ');
                auto sp2 = s.find(' ', sp1 + 1);
                std::string topic = s.substr(sp1 + 1, sp2 - sp1 - 1);
                return replyUnregister(topic, "publisher");
            }
        }
        sonic_json::Document rd;
        rd.SetObject();
        auto& alloc = rd.GetAllocator();
        rd.AddMember("ok", sonic_json::Node("false"), alloc);
        rd.AddMember("error", sonic_json::Node("INVALID_REQUEST"), alloc);
        sonic_json::WriteBuffer wb;
        rd.Serialize(wb);
        return wb.ToString();
    }

    uint16_t allocatePort() {
        if (m_portBitmap.empty()) m_portBitmap.assign(m_endPort - m_startPort + 1, false);
        for (size_t i = 0; i < m_portBitmap.size(); ++i) {
            if (!m_portBitmap[i]) { m_portBitmap[i] = true; return static_cast<uint16_t>(m_startPort + i); }
        }
        return 0;
    }
    void releasePort(uint16_t port) {
        if (port < m_startPort || port > m_endPort) return;
        size_t idx = port - m_startPort;
        if (idx < m_portBitmap.size()) m_portBitmap[idx] = false;
    }
    std::string replyPublishInit(const std::string& topic, const std::string& owner, const std::string& preferRaw) {
        if (topic.empty()) {
            sonic_json::Document rd; rd.SetObject(); auto& alloc=rd.GetAllocator();
            rd.AddMember("ok", sonic_json::Node("false"), alloc);
            rd.AddMember("error", sonic_json::Node("INVALID_REQUEST"), alloc);
            sonic_json::WriteBuffer wb; rd.Serialize(wb); return wb.ToString();
        }
        // 重复检测：同 topic 已存在发布者
        auto it = m_topicTable.find(topic);
        if (it != m_topicTable.end() && !it->second.owner.empty() && it->second.owner != owner) {
            Logger::log(LogLevel::WARN, "[TopicManager] conflict topic=" + topic + " owner=" + it->second.owner);
            sonic_json::Document rd; rd.SetObject(); auto& alloc=rd.GetAllocator();
            rd.AddMember("ok", sonic_json::Node("false"), alloc);
            rd.AddMember("error", sonic_json::Node("TOPIC_CONFLICT"), alloc);
            rd.AddMember("detail", sonic_json::Node("publisher exists"), alloc);
            sonic_json::WriteBuffer wb; rd.Serialize(wb); return wb.ToString();
        }
        // 解析 prefer 顺序
        bool preferInproc = preferRaw.find("inproc") != std::string::npos && preferRaw.find("tcp") > preferRaw.find("inproc");
        bool preferTcp = preferRaw.find("tcp") != std::string::npos && (!preferInproc);
        TopicInfo info{PublishMode::ZmqInproc, "", owner, 0};
        if (preferInproc) {
            info.mode = PublishMode::ZmqInproc;
            info.address = "inproc://" + topic;
        } else if (preferTcp) {
            info.mode = PublishMode::ZmqTcp;
            uint16_t port = allocatePort();
            if (port == 0) return "{\"ok\":false,\"error\":\"PORT_EXHAUSTED\"}";
            info.port = port;
            info.address = "tcp://localhost:" + std::to_string(port);
        } else {
            // 默认选择 inproc
            info.mode = PublishMode::ZmqInproc;
            info.address = "inproc://" + topic;
        }
        m_topicTable[topic] = info;
        sonic_json::Document rd; rd.SetObject(); auto& alloc=rd.GetAllocator();
        rd.AddMember("ok", sonic_json::Node("true"), alloc);
        rd.AddMember("channelType", sonic_json::Node(info.mode==PublishMode::ZmqTcp?"tcp":"inproc"), alloc);
        rd.AddMember("endpoint", sonic_json::Node(info.address.c_str(), info.address.size()), alloc);
        rd.AddMember("topic", sonic_json::Node(topic.c_str(), topic.size()), alloc);
        sonic_json::WriteBuffer wb; rd.Serialize(wb); return wb.ToString();
    }
    std::string replySubscribeQuery(const std::string& topic) {
        auto it = m_topicTable.find(topic);
        if (it == m_topicTable.end()) {
            sonic_json::Document rd; rd.SetObject(); auto& alloc=rd.GetAllocator();
            rd.AddMember("ok", sonic_json::Node("false"), alloc);
            rd.AddMember("error", sonic_json::Node("NOT_FOUND"), alloc);
            sonic_json::WriteBuffer wb; rd.Serialize(wb); return wb.ToString();
        }
        sonic_json::Document rd; rd.SetObject(); auto& alloc=rd.GetAllocator();
        rd.AddMember("ok", sonic_json::Node("true"), alloc);
        rd.AddMember("channelType", sonic_json::Node(it->second.mode==PublishMode::ZmqTcp?"tcp":"inproc"), alloc);
        rd.AddMember("endpoint", sonic_json::Node(it->second.address.c_str(), it->second.address.size()), alloc);
        rd.AddMember("topic", sonic_json::Node(topic.c_str(), topic.size()), alloc);
        sonic_json::WriteBuffer wb; rd.Serialize(wb); return wb.ToString();
    }
    std::string replyUnregister(const std::string& topic, const std::string& owner) {
        auto it = m_topicTable.find(topic);
        if (it != m_topicTable.end()) {
            if (it->second.mode == PublishMode::ZmqTcp && it->second.port) releasePort(it->second.port);
            m_topicTable.erase(it);
        }
        sonic_json::Document rd; rd.SetObject(); auto& alloc=rd.GetAllocator();
        rd.AddMember("ok", sonic_json::Node("true"), alloc);
        sonic_json::WriteBuffer wb; rd.Serialize(wb); return wb.ToString();
    }
};

extern "C" __declspec(dllexport) IModule* CreateModule() {
    return new TopicManagerModuleImpl();
}
