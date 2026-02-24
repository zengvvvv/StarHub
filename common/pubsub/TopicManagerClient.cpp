#include "pubsub/TopicManagerClient.h"
#ifdef PUBSUB_WITH_ZMQ
#include "zmq.hpp"
#endif
#include "sonic/sonic.h"
#include <sstream>
#include <regex>
#include <thread>
#include <chrono>

namespace Utils {

TopicManagerClient::TopicManagerClient() {}
TopicManagerClient& TopicManagerClient::instance() {
    static TopicManagerClient inst;
    return inst;
}
TopicManagerClient::~TopicManagerClient() {}

void TopicManagerClient::setServiceAddress(const std::string& address) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_serviceAddress = address;
}

bool TopicManagerClient::sendRequest(const std::string& payload, std::string& resp, int timeoutMs, int retries) {
#ifdef PUBSUB_WITH_ZMQ
    for (int i = 0; i < retries; ++i) {
        zmq::context_t ctx(1);
        zmq::socket_t req(ctx, zmq::socket_type::req);
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            req.connect(m_serviceAddress);
        }
        req.set(zmq::sockopt::rcvtimeo, timeoutMs);
        req.set(zmq::sockopt::sndtimeo, timeoutMs);
        zmq::message_t msg(payload.data(), payload.size());
        auto s = req.send(msg, zmq::send_flags::none);
        if (!s) continue;
        zmq::message_t r;
        if (req.recv(r, zmq::recv_flags::none)) {
            resp.assign(static_cast<const char*>(r.data()), r.size());
            return true;
        }
    }
#endif
    return false;
}

std::string TopicManagerClient::registerTopic(const std::string& topic, PublishMode mode, const std::string& owner) {
    sonic_json::Document doc;
    doc.SetObject();
    auto& alloc = doc.GetAllocator();
    doc.AddMember("type", sonic_json::Node("PUBLISH_INIT"), alloc);
    doc.AddMember("topic", sonic_json::Node(topic.c_str(), topic.size()), alloc);
    doc.AddMember("owner", sonic_json::Node(owner.c_str(), owner.size()), alloc);
    sonic_json::Node arr;
    arr.SetArray();
    if (mode == PublishMode::ZmqInproc) {
        arr.PushBack(sonic_json::Node("inproc"), alloc);
        arr.PushBack(sonic_json::Node("tcp"), alloc);
    } else {
        arr.PushBack(sonic_json::Node("tcp"), alloc);
        arr.PushBack(sonic_json::Node("inproc"), alloc);
    }
    doc.AddMember("prefer", std::move(arr), alloc);
    sonic_json::WriteBuffer wb;
    doc.Serialize(wb);
    std::string payload = wb.ToString();
    std::string reply;
    if (sendRequest(payload, reply)) {
        sonic_json::Document r;
        r.Parse(reply);
        if (!r.HasParseError() && r.IsObject()) {
            auto m = r.FindMember("endpoint");
            if (m != r.MemberEnd() && m->value.IsString()) return m->value.GetString();
        }
    }
    return std::string();
}

TopicInfo TopicManagerClient::getTopicInfo(const std::string& topic, const std::string& owner) {
    TopicInfo info{PublishMode::ZmqTcp, "", "", 0};
    std::string reply;
    {
        sonic_json::Document doc;
        doc.SetObject();
        auto& alloc = doc.GetAllocator();
        doc.AddMember("type", sonic_json::Node("SUBSCRIBE_QUERY"), alloc);
        doc.AddMember("topic", sonic_json::Node(topic.c_str(), topic.size()), alloc);
        doc.AddMember("owner", sonic_json::Node(owner.c_str(), owner.size()), alloc);
        sonic_json::WriteBuffer wb;
        doc.Serialize(wb);
        if (sendRequest(wb.ToString(), reply)) {
            sonic_json::Document r;
            r.Parse(reply);
            if (!r.HasParseError() && r.IsObject()) {
                auto m = r.FindMember("endpoint");
                if (m != r.MemberEnd() && m->value.IsString()) {
                    info.address = m->value.GetString();
                    std::regex re("tcp://localhost:(\\d+)");
                    std::smatch sm;
                    if (std::regex_match(info.address, sm, re) && sm.size() == 2) {
                        info.port = static_cast<uint16_t>(std::stoi(sm[1].str()));
                    }
                }
            }
        }
    }
    return info;
}

void TopicManagerClient::unregisterTopic(const std::string& topic, const std::string& owner) {
    std::string reply;
    sonic_json::Document doc;
    doc.SetObject();
    auto& alloc = doc.GetAllocator();
    doc.AddMember("type", sonic_json::Node("UNREGISTER"), alloc);
    doc.AddMember("topic", sonic_json::Node(topic.c_str(), topic.size()), alloc);
    doc.AddMember("owner", sonic_json::Node(owner.c_str(), owner.size()), alloc);
    sonic_json::WriteBuffer wb;
    doc.Serialize(wb);
    sendRequest(wb.ToString(), reply);
}

bool TopicManagerClient::waitReady(int retries, int timeoutMs) {
#ifdef PUBSUB_WITH_ZMQ
    for (int i = 0; i < retries; ++i) {
        std::string reply;
        if (sendRequest("{\"type\":\"PING\"}", reply, timeoutMs, 1)) {
            if (!reply.empty() && reply.find("\"ok\":true") != std::string::npos) return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(timeoutMs));
    }
#endif
    return false;
}

}
