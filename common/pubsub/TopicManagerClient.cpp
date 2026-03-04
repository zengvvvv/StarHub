#include "pubsub/TopicManagerClient.h"
#include "baseutil/Logger.h"
#include "zmq.hpp"
#include <chrono>

namespace Utils {

// 辅助函数：获取当前毫秒时间戳
static uint64_t getCurrentTimeMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

TopicManagerClient& TopicManagerClient::instance() {
    static TopicManagerClient inst;
    return inst;
}

TopicManagerClient::TopicManagerClient() {
    // 初始化 ZMQ 上下文 (Deleter 自动管理资源)
    auto ctx = new zmq::context_t(1);
    m_ctx = std::unique_ptr<void, std::function<void(void*)>>(
        ctx, [](void* p) { delete static_cast<zmq::context_t*>(p); });
        
    // 初始化 DEALER socket 用于发送心跳
    auto sock = new zmq::socket_t(*ctx, zmq::socket_type::dealer);
    sock->set(zmq::sockopt::linger, 0); // 立即丢弃未发送消息，避免阻塞
    m_sock = std::unique_ptr<void, std::function<void(void*)>>(
        sock, [](void* p) { delete static_cast<zmq::socket_t*>(p); });
}

TopicManagerClient::~TopicManagerClient() {
    // unique_ptr 自动清理
}

void TopicManagerClient::setServiceAddress(const std::string& addr) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_serverAddr = addr;
    // 假设 15001 -> 15002 规则 (或者这里不做自动推导，仅更新 server)
    // 简单起见，这里仅更新 server，discovery 地址可通过另一接口设置
}

std::string TopicManagerClient::getDiscoveryAddress() const {
    // 简单假设：discovery 端口是 server 端口 + 1
    // 实际应用中可以解析 URI
    return m_discoveryAddr;
}

void TopicManagerClient::registerTopic(const std::string& topic, const std::string& addr) {
    std::lock_guard<std::mutex> lock(m_mutex);
    // 检查是否已存在，若存在则更新地址
    for (auto& t : m_topics) {
        if (t.topic == topic) {
            t.addr = addr;
            return;
        }
    }
    m_topics.push_back({topic, addr});
    LOGS_INFO("TopicManagerClient: Registered local topic {} at {}", topic, addr);
}

void TopicManagerClient::tick() {
    uint64_t now = getCurrentTimeMs();
    
    // 每 5000ms 发送一次心跳
    if (now - m_lastHeartbeatTime < 5000) {
        return;
    }
    m_lastHeartbeatTime = now;

    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_topics.empty()) return;

    auto sock = static_cast<zmq::socket_t*>(m_sock.get());
    
    // 连接 (幂等操作，ZMQ 内部处理)
    try {
        sock->connect(m_serverAddr);
    } catch (const zmq::error_t& e) {
        LOGS_ERROR("TopicManagerClient: Connect failed: {}", e.what());
        return;
    }

    // 批量发送心跳
    // 格式: {"cmd": "heartbeat", "topics": [{"topic": "A", "addr": "..."}]}
    sonic_json::Document doc;
    auto& alloc = doc.GetAllocator();
    doc.SetObject();
    doc.AddMember("cmd", "heartbeat", alloc);
    
    sonic_json::Node topicsArr(sonic_json::kArray);
    for (const auto& t : m_topics) {
        sonic_json::Node topicObj(sonic_json::kObject);
        topicObj.AddMember("topic", sonic_json::Node(t.topic, alloc), alloc);
        topicObj.AddMember("addr", sonic_json::Node(t.addr, alloc), alloc);
        topicsArr.PushBack(topicObj, alloc);
    }
    doc.AddMember("topics", topicsArr, alloc);

    sonic_json::WriteBuffer buffer;
    doc.Serialize(buffer);
    std::string msgStr = buffer.ToString();

    zmq::message_t msg(msgStr.data(), msgStr.size());
    try {
        sock->send(msg, zmq::send_flags::dontwait); // 非阻塞发送
        // LOGS_DEBUG("TopicManagerClient: Sent heartbeat for {} topics", m_topics.size());
    } catch (const zmq::error_t& e) {
        LOGS_ERROR("TopicManagerClient: Send heartbeat failed: {}", e.what());
    }
}

}
