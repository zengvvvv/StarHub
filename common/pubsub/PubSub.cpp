#include "pubsub/PubSub.h"
#include "pubsub/TopicManagerClient.h"
#include "baseutil/Logger.h"
#include "baseutil/Thread.h"
#include "zmq.hpp"
#include "sonic/sonic.h"

#include <iostream>
#include <map>
#include <mutex>
#include <thread>
#include <vector>

namespace Utils {

PubSub& PubSub::instance() {
    static PubSub inst;
    return inst;
}

PubSub::PubSub() {
    m_zctx = std::make_shared<zmq::context_t>(1);
    m_running = true;
    m_thread = std::thread(&PubSub::run, this);
}

PubSub::~PubSub() {
    m_running = false;
    if (m_thread.joinable()) m_thread.join();
}

void PubSub::publishInit(const std::string& topic, PublishMode mode, const std::string& owner) {
    std::string addr = "";

#ifdef PUBSUB_WITH_ZMQ
    if (mode == PublishMode::ZmqInproc || mode == PublishMode::ZmqTcp) {
        std::lock_guard<std::mutex> lock(m_zmqMutex);
        if (m_pubSockets.find(topic) == m_pubSockets.end()) {
            try {
                auto sock = std::make_shared<zmq::socket_t>(*m_zctx, zmq::socket_type::pub);
                // 绑定到随机端口 (或者固定端口范围)
                // 这里为了演示简单，绑定到随机端口
                sock->bind("tcp://*:*");
                
                char endpoint[256];
                size_t size = sizeof(endpoint);
                sock->getsockopt(zmq::sockopt::last_endpoint, endpoint, &size);
                addr = std::string(endpoint);
                
                m_pubSockets[topic] = sock;
                LOGS_INFO("PubSub: Bound topic {} to {}", topic, addr);
            } catch (const zmq::error_t& e) {
                LOGS_ERROR("PubSub: ZMQ Bind Error: {}", e.what());
                return;
            }
        }
    }
#endif

    // 关键点：仅注册到本地，由 TopicManagerClient::tick() 统一发送心跳
    TopicManagerClient::instance().registerTopic(topic, addr);
}

void PubSub::publish(const std::string& topic, std::shared_ptr<IData> data) {
    // ... (保持原有的发布逻辑)
    // 简略实现：
    std::lock_guard<std::mutex> lock(m_zmqMutex);
    auto it = m_pubSockets.find(topic);
    if (it != m_pubSockets.end()) {
        std::string payload = data->toString(); // 假设有序列化方法
        zmq::message_t msg(payload.data(), payload.size());
        it->second->send(msg, zmq::send_flags::none);
    }
}

long PubSub::subscribe(const std::string& topic, const std::string& owner, Callback cb) {
    std::lock_guard<std::mutex> lock(m_cbMutex);
    m_callbacks[topic].push_back(cb);
    
    // 订阅逻辑现在是被动的：
    // 1. 记录我们对该 topic 感兴趣 (通过 m_callbacks)
    // 2. run() 中监听 15002 广播
    // 3. 收到广播 -> 检查是否有人订阅 -> 建立连接
    
    return 0; // 简化返回 handle
}

void PubSub::unsubscribe(long handle) {
    // ...
}

void PubSub::handleDiscoveryMsg(std::shared_ptr<zmq::socket_t> sock) {
    zmq::message_t msg;
    if (!sock->recv(msg, zmq::recv_flags::none)) return;
    
    std::string str(static_cast<char*>(msg.data()), msg.size());
    // LOGS_DEBUG("PubSub: Discovery msg: {}", str);
    
    sonic_json::Document doc;
    doc.Parse(str);
    if (doc.HasParseError()) return;
    
    // 解析广播: {"cmd": "online", "topic": "A", "addr": "..."}
    if (doc.HasMember("cmd") && std::string(doc["cmd"].GetString()) == "online") {
        std::string topic = doc["topic"].GetString();
        std::string addr = doc["addr"].GetString();
        
        std::lock_guard<std::mutex> lock(m_cbMutex);
        if (m_callbacks.find(topic) != m_callbacks.end()) {
            // 我们订阅了这个 topic，尝试连接
            std::lock_guard<std::mutex> zLock(m_zmqMutex);
            if (m_subSockets.find(topic) == m_subSockets.end()) {
                auto subSock = std::make_shared<zmq::socket_t>(*m_zctx, zmq::socket_type::sub);
                try {
                    subSock->connect(addr);
                    subSock->set(zmq::sockopt::subscribe, "");
                    m_subSockets[topic] = subSock;
                    LOGS_INFO("PubSub: Auto-connected topic {} to {}", topic, addr);
                } catch (const zmq::error_t& e) {
                    LOGS_ERROR("PubSub: Connect failed: {}", e.what());
                }
            }
        }
    }
}

void PubSub::handleDataMsg(std::shared_ptr<zmq::socket_t> sock, const std::string& topic) {
    zmq::message_t msg;
    if (sock->recv(msg, zmq::recv_flags::none)) {
        std::string payload(static_cast<char*>(msg.data()), msg.size());
        auto data = std::make_shared<StringData>(payload); // 简单封装
        
        std::lock_guard<std::mutex> lock(m_cbMutex);
        if (m_callbacks.count(topic)) {
            for (auto& cb : m_callbacks[topic]) {
                cb(topic, data);
            }
        }
    }
}

void PubSub::run() {
    Utils::Thread::setThreadName("PubSub");
    
#ifdef PUBSUB_WITH_ZMQ
    // 1. 建立 Discovery 监听 socket (15002)
    std::shared_ptr<zmq::socket_t> discSock;
    try {
        discSock = std::make_shared<zmq::socket_t>(*m_zctx, zmq::socket_type::sub);
        discSock->connect(TopicManagerClient::instance().getDiscoveryAddress());
        discSock->set(zmq::sockopt::subscribe, ""); // 订阅所有
        LOGS_INFO("PubSub: Listening on discovery channel {}", TopicManagerClient::instance().getDiscoveryAddress());
    } catch (const zmq::error_t& e) {
         LOGS_ERROR("PubSub: Failed to connect to discovery: {}", e.what());
    }

    while (isRunning()) {
        std::vector<zmq::pollitem_t> items;
        std::vector<std::string> topics;
        std::vector<std::shared_ptr<zmq::socket_t>> sockets;

        // A. 添加 Discovery Socket
        if (discSock) {
            items.push_back({ discSock->handle(), 0, ZMQ_POLLIN, 0 });
            topics.push_back("__discovery__");
            sockets.push_back(discSock);
        }

        // B. 添加所有业务数据 Sockets
        {
            std::lock_guard<std::mutex> lock(m_zmqMutex);
            for (auto& pair : m_subSockets) {
                items.push_back({ pair.second->handle(), 0, ZMQ_POLLIN, 0 });
                topics.push_back(pair.first);
                sockets.push_back(pair.second);
            }
        }

        if (items.empty()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        // C. Poll
        int rc = zmq::poll(items.data(), items.size(), std::chrono::milliseconds(100));
        
        if (rc > 0) {
            for (size_t i = 0; i < items.size(); ++i) {
                if (items[i].revents & ZMQ_POLLIN) {
                    if (topics[i] == "__discovery__") {
                        handleDiscoveryMsg(sockets[i]);
                    } else {
                        handleDataMsg(sockets[i], topics[i]);
                    }
                }
            }
        }
    }
#endif
}

}
