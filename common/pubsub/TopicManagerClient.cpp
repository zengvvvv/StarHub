#include "pubsub/TopicManagerClient.h"
#include "baseutil/Logger.h"
#include "zmq.hpp"
#include <mutex>

namespace Utils {

static std::unique_ptr<zmq::context_t> g_tmCtx;
static std::unique_ptr<zmq::socket_t> g_tmSocket;
static std::mutex g_tmMutex;
static std::string g_tmAddress = "tcp://localhost:15001";

TopicManagerClient& TopicManagerClient::instance() {
    static TopicManagerClient inst;
    return inst;
}

void TopicManagerClient::setServiceAddress(const std::string& addr) {
    std::lock_guard<std::mutex> lock(g_tmMutex);
    g_tmAddress = addr;
    // 重置连接以使用新地址
    g_tmSocket.reset();
    g_tmCtx.reset();
}

Utils::TopicResponse TopicManagerClient::registerTopic(const std::string& topic, const std::string& owner, const std::vector<std::string>& prefer) {
    std::lock_guard<std::mutex> lock(g_tmMutex);
    if (!g_tmCtx) {
        g_tmCtx.reset(new zmq::context_t(1));
        g_tmSocket.reset(new zmq::socket_t(*g_tmCtx, zmq::socket_type::req));
        g_tmSocket->connect(g_tmAddress);
    }

    Utils::TopicRequest req("PUBLISH_INIT", topic, owner, prefer);
    std::string payload = req.encode();
    zmq::message_t msg(payload.data(), payload.size());
    g_tmSocket->send(msg, zmq::send_flags::none);

    zmq::message_t respMsg;
    auto res = g_tmSocket->recv(respMsg, zmq::recv_flags::none);
    if (!res) {
        return Utils::TopicResponse(false, "", "Timeout or error");
    }

    std::string respStr(static_cast<const char*>(respMsg.data()), respMsg.size());
    Utils::TopicResponse resp(false, "", "");
    resp.decode(respStr);
    return resp;
}

TopicInfo TopicManagerClient::getTopicInfo(const std::string& topic, const std::string& owner) {
    std::lock_guard<std::mutex> lock(g_tmMutex);
    if (!g_tmCtx) {
        g_tmCtx.reset(new zmq::context_t(1));
        g_tmSocket.reset(new zmq::socket_t(*g_tmCtx, zmq::socket_type::req));
        g_tmSocket->connect(g_tmAddress);
    }

    Utils::TopicRequest req("SUBSCRIBE_QUERY", topic, owner, {});
    std::string payload = req.encode();
    zmq::message_t msg(payload.data(), payload.size());
    g_tmSocket->send(msg, zmq::send_flags::none);

    zmq::message_t respMsg;
    auto res = g_tmSocket->recv(respMsg, zmq::recv_flags::none);
    if (!res) {
        return {topic, owner, Utils::PublishMode::Sync, ""};
    }

    std::string respStr(static_cast<const char*>(respMsg.data()), respMsg.size());
    Utils::TopicResponse resp(false, "", "");
    resp.decode(respStr);
    
    TopicInfo info;
    info.topic = topic;
    info.owner = owner;
    if (resp.success) {
        info.address = resp.endpoint;
        // 简单判断: 如果地址包含 inproc 则为 ZmqInproc，否则 ZmqTcp
        if (info.address.find("inproc") != std::string::npos) {
            info.mode = Utils::PublishMode::ZmqInproc;
        } else {
            info.mode = Utils::PublishMode::ZmqTcp;
        }
    } else {
        info.mode = Utils::PublishMode::Sync;
    }
    return info;
}

}
