#include "pubsub/PubSub.h"
#include "pubsub/TopicManagerClient.h"
#include "datatypes/DataTypes.h"
#include "baseutil/Logger.h"
#include <map>
#include <mutex>
#include <thread>
#include <atomic>
#include <iostream>
#include <algorithm>

#ifdef PUBSUB_WITH_ZMQ
#include "zmq.hpp"
#endif

namespace Utils {

class PubSub::Impl {
public:
    Impl() {
#ifdef PUBSUB_WITH_ZMQ
        m_zctx = std::make_shared<zmq::context_t>(1);
        m_zthread = std::thread(&Impl::zmqLoopSafe, this);
#endif
    }

    ~Impl() {
        m_run = false;
        if (m_zthread.joinable()) m_zthread.join();
    }

    void publishInit(const std::string& topic, PublishMode mode, const std::string& owner) {
        std::vector<std::string> pref;
        if (mode == PublishMode::ZmqInproc) pref.push_back("inproc");
        else if (mode == PublishMode::ZmqTcp) pref.push_back("tcp");
        
        auto resp = TopicManagerClient::instance().registerTopic(topic, owner, pref);
        
        // 如果是 ZMQ 模式，根据返回的地址创建 socket
#ifdef PUBSUB_WITH_ZMQ
        if (resp.success && (mode == PublishMode::ZmqInproc || mode == PublishMode::ZmqTcp)) {
            std::lock_guard<std::mutex> lock(m_zmqMutex);
            if (m_pubSockets.find(topic) == m_pubSockets.end()) {
                try {
                    auto sock = std::make_shared<zmq::socket_t>(*m_zctx, zmq::socket_type::pub);
                    sock->bind(resp.endpoint);
                    m_pubSockets[topic] = sock;
                } catch (const zmq::error_t& e) {
                    std::cerr << "ZMQ Bind Error: " << e.what() << std::endl;
                }
            }
        }
#endif
    }

    void publish(const std::string& topic, std::shared_ptr<Utils::IData> data) {
        if (!data) return;
        std::string payload = data->encode();

        // 1. 本地回调
        {
            std::lock_guard<std::mutex> lock(m_subMutex);
            if (m_subscribers.find(topic) != m_subscribers.end()) {
                for (auto& obs : m_subscribers[topic]) {
                    if (obs.callback) {
                        obs.callback(topic, data);
                    }
                }
            }
        }

        // 2. ZMQ 发布
#ifdef PUBSUB_WITH_ZMQ
        std::lock_guard<std::mutex> lock(m_zmqMutex);
        auto it = m_pubSockets.find(topic);
        if (it != m_pubSockets.end()) {
            zmq::message_t msg(payload.data(), payload.size());
            it->second->send(msg, zmq::send_flags::none);
        }
#endif
    }

    long subscribe(const std::string& topic, const std::string& owner, std::function<void(const std::string&, std::shared_ptr<Utils::IData>)> callback) {
        long id = m_nextId++;
        {
            std::lock_guard<std::mutex> lock(m_subMutex);
            m_subscribers[topic].push_back({id, topic, owner, callback});
        }

        // 尝试连接 ZMQ
        auto resp = TopicManagerClient::instance().queryTopic(topic);
        if (resp.success && !resp.endpoints.empty()) {
#ifdef PUBSUB_WITH_ZMQ
            std::lock_guard<std::mutex> zlock(m_zmqMutex);
            if (m_subSockets.find(topic) == m_subSockets.end()) {
                try {
                    auto sock = std::make_shared<zmq::socket_t>(*m_zctx, zmq::socket_type::sub);
                    for (const auto& ep : resp.endpoints) {
                        sock->connect(ep);
                    }
                    sock->set(zmq::sockopt::subscribe, "");
                    m_subSockets[topic] = sock;
                } catch (const zmq::error_t& e) {
                     std::cerr << "ZMQ Connect Error: " << e.what() << std::endl;
                }
            }
#endif
        }
        return id;
    }

    void unsubscribe(long id, const std::string& topic) {
        std::lock_guard<std::mutex> lock(m_subMutex);
        auto it = m_subscribers.find(topic);
        if (it != m_subscribers.end()) {
            auto& vec = it->second;
            vec.erase(std::remove_if(vec.begin(), vec.end(),
                [id](const Observer& obs){ return obs.id == id; }), vec.end());
            if (vec.empty()) {
                m_subscribers.erase(it);
            }
        }
    }

    void zmqLoopSafe() {
#ifdef PUBSUB_WITH_ZMQ
        while (m_run) {
            std::vector<zmq::pollitem_t> items;
            std::vector<std::string> topics;
            std::vector<std::shared_ptr<zmq::socket_t>> sockets;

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

            // Poll 不持有锁
            int rc = zmq::poll(items.data(), items.size(), std::chrono::milliseconds(100));
            if (rc > 0) {
                for (size_t i = 0; i < items.size(); ++i) {
                    if (items[i].revents & ZMQ_POLLIN) {
                        zmq::message_t msg;
                        auto res = sockets[i]->recv(msg, zmq::recv_flags::none);
                        if (res) {
                            std::string dataStr(static_cast<char*>(msg.data()), msg.size());
                            auto dataObj = std::make_shared<Utils::StringData>(dataStr);
                            std::string topic = topics[i];
                            
                            // 分发
                            std::lock_guard<std::mutex> lock(m_subMutex);
                            if (m_subscribers.find(topic) != m_subscribers.end()) {
                                for (auto& obs : m_subscribers[topic]) {
                                    if (obs.callback) {
                                        obs.callback(topic, dataObj);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
#endif
    }

    std::atomic<bool> m_run{true};
    std::atomic<long> m_nextId{1};
    std::mutex m_subMutex;
    std::map<std::string, std::vector<Observer>> m_subscribers;

#ifdef PUBSUB_WITH_ZMQ
    std::shared_ptr<zmq::context_t> m_zctx;
    std::mutex m_zmqMutex;
    std::map<std::string, std::shared_ptr<zmq::socket_t>> m_pubSockets;
    std::map<std::string, std::shared_ptr<zmq::socket_t>> m_subSockets;
    std::thread m_zthread;
#endif
};

PubSub& PubSub::instance() {
    static PubSub inst;
    return inst;
}

PubSub::PubSub() : m_impl(new Impl()) {
}

PubSub::~PubSub() = default;

void PubSub::publishInit(const std::string& topic, PublishMode mode, const std::string& owner) {
    m_impl->publishInit(topic, mode, owner);
}

void PubSub::publish(const std::string& topic, std::shared_ptr<Utils::IData> data) {
    m_impl->publish(topic, data);
}

long PubSub::subscribe(const std::string& topic, const std::string& owner, std::function<void(const std::string&, std::shared_ptr<Utils::IData>)> callback) {
    return m_impl->subscribe(topic, owner, callback);
}

void PubSub::unsubscribe(long id, const std::string& topic) {
    m_impl->unsubscribe(id, topic);
}

}
