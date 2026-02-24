#include "pubsub/PubSub.h"
#include "pubsub/TopicManagerClient.h"
#include "baseutil/Logger.h"
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <string>
#include <chrono>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

#ifdef PUBSUB_WITH_ZMQ
#include "zmq.hpp"
#endif

namespace Utils {

class SimpleData : public IData {
public:
    explicit SimpleData(::std::string v) : m_v(::std::move(v)) {}
    ::std::string toString() const override { return m_v; }
private:
    ::std::string m_v;
};

struct Observer {
    int64_t id;
    ::std::function<void(const ::std::string&, ::std::shared_ptr<IData>)> cb;
};

static ::std::unordered_map<::std::string, ::std::vector<Observer>> g_subscribers;
static ::std::mutex g_subMutex;

static ::std::unordered_map<::std::string, PublishMode> g_topics;
static ::std::mutex g_topicMutex;

static ::std::unordered_map<::std::string, ::std::deque<::std::shared_ptr<IData>>> g_queues;
static ::std::mutex g_queueMutex;
static ::std::condition_variable g_queueCv;
static ::std::atomic<bool> g_workerRun{false};
static ::std::thread g_worker;

#ifdef PUBSUB_WITH_ZMQ
static ::std::unique_ptr<zmq::context_t> g_zctx;
static ::std::unordered_map<::std::string, ::std::unique_ptr<zmq::socket_t>> g_pullSockets;
static ::std::unordered_map<::std::string, ::std::unique_ptr<zmq::socket_t>> g_pubSockets;
static ::std::unordered_map<::std::string, ::std::unique_ptr<zmq::socket_t>> g_subSockets;
static ::std::mutex g_zmqMutex;
#endif

static int64_t g_nextObserverId = 1;

PubSub& PubSub::instance() {
    static PubSub inst;
    return inst;
}

static void deliver(const ::std::string& topic, const ::std::shared_ptr<IData>& data) {
    ::std::vector<Observer> subs;
    {
        ::std::lock_guard<::std::mutex> lock(g_subMutex);
        auto it = g_subscribers.find(topic);
        if (it != g_subscribers.end()) subs = it->second;
    }
    for (auto& ob : subs) ob.cb(topic, data);
}

PubSub::PubSub() {
    g_workerRun = true;
    g_worker = ::std::thread([](){
        while (g_workerRun.load()) {
            ::std::shared_ptr<IData> data;
            ::std::string topic;
            {
                ::std::unique_lock<::std::mutex> lock(g_queueMutex);
                bool has = false;
                for (auto& kv : g_queues) {
                    if (!kv.second.empty()) { has = true; break; }
                }
                if (!has) g_queueCv.wait_for(lock, ::std::chrono::milliseconds(10));
                for (auto& kv : g_queues) {
                    if (!kv.second.empty()) {
                        topic = kv.first;
                        data = kv.second.front();
                        kv.second.pop_front();
                        break;
                    }
                }
            }
            if (data) deliver(topic, data);
#ifdef PUBSUB_WITH_ZMQ
            {
                // 处理 ZmqInproc 的 PULL 队列
                {
                    ::std::lock_guard<::std::mutex> zlock(g_zmqMutex);
                    for (auto& kv : g_pullSockets) {
                        zmq::message_t msg;
                        auto res = kv.second->recv(msg, zmq::recv_flags::dontwait);
                        if (res) {
                            Logger::log(LogLevel::DEBUG, "[ZMQ-INPROC-RECV] topic=" + kv.first + " bytes=" + ::std::to_string(msg.size()));
                            ::std::string payload(static_cast<const char*>(msg.data()), msg.size());
                            deliver(kv.first, ::std::make_shared<SimpleData>(payload));
                        }
                    }
                }
                ::std::vector<::std::pair<::std::string, zmq::socket_t*>> sockets;
                {
                    ::std::lock_guard<::std::mutex> zlock(g_zmqMutex);
                    for (auto& kv : g_subSockets) sockets.emplace_back(kv.first, kv.second.get());
                }
                if (!sockets.empty()) {
                    ::std::vector<zmq::pollitem_t> items;
                    items.reserve(sockets.size());
                    for (auto& it : sockets) {
                        zmq::pollitem_t pi{*it.second, 0, ZMQ_POLLIN, 0};
                        items.push_back(pi);
                    }
                    zmq::poll(items.data(), items.size(), 1);
                    for (size_t i = 0; i < items.size(); ++i) {
                        if (items[i].revents & ZMQ_POLLIN) {
                            zmq::message_t msg;
                            sockets[i].second->recv(msg, zmq::recv_flags::dontwait);
                            Logger::log(LogLevel::DEBUG, "[ZMQ-TCP-RECV] topic=" + sockets[i].first + " bytes=" + ::std::to_string(msg.size()));
                            ::std::string payload(static_cast<const char*>(msg.data()), msg.size());
                            auto sp = payload.find(' ');
                            ::std::string t = sp == ::std::string::npos ? ::std::string() : payload.substr(0, sp);
                            ::std::string body = sp == ::std::string::npos ? payload : payload.substr(sp + 1);
                            deliver(t.empty() ? sockets[i].first : t, ::std::make_shared<SimpleData>(body));
                        }
                    }
                }
            }
#endif
        }
    });
#ifdef PUBSUB_WITH_ZMQ
    g_zctx.reset(new zmq::context_t(1));
    Logger::log(LogLevel::INFO, "[ZMQ] context created");
#endif
}

PubSub::~PubSub() {
    g_workerRun = false;
    g_queueCv.notify_all();
    if (g_worker.joinable()) g_worker.join();
#ifdef PUBSUB_WITH_ZMQ
    ::std::lock_guard<::std::mutex> zlock(g_zmqMutex);
    for (auto& kv : g_pullSockets) {
        kv.second->close();
    }
    g_pullSockets.clear();
    for (auto& kv : g_subSockets) {
        kv.second->close();
    }
    g_subSockets.clear();
    g_zctx.reset();
#endif
}

ErrorCode PubSub::publishInit(const ::std::string& topic, PublishMode mode, const ::std::string& owner) {
#ifdef PUBSUB_WITH_ZMQ
    if (mode == PublishMode::ZmqInproc) {
        ::std::lock_guard<::std::mutex> zlock(g_zmqMutex);
        if (g_pullSockets.find(topic) == g_pullSockets.end() && g_zctx) {
            if (!TopicManagerClient::instance().waitReady(1, 50)) {
                ::std::string endpoint = "inproc://" + topic;
                auto sock = ::std::unique_ptr<zmq::socket_t>(new zmq::socket_t(*g_zctx, zmq::socket_type::pull));
                sock->bind(endpoint.c_str());
                g_pullSockets[topic] = std::move(sock);
                Logger::log(LogLevel::WARN, "[ZMQ-INPROC] service not ready, fallback endpoint=" + endpoint);
            } else {
                auto endpoint = TopicManagerClient::instance().registerTopic(topic, PublishMode::ZmqInproc, owner);
                if (endpoint.empty()) endpoint = "inproc://" + topic;
                auto sock = ::std::unique_ptr<zmq::socket_t>(new zmq::socket_t(*g_zctx, zmq::socket_type::pull));
                sock->bind(endpoint.c_str());
                g_pullSockets[topic] = std::move(sock);
                Logger::log(LogLevel::INFO, "[ZMQ-INPROC] bind pull endpoint=" + endpoint);
            }
        }
    } else if (mode == PublishMode::ZmqTcp) {
        ::std::lock_guard<::std::mutex> zlock(g_zmqMutex);
        if (g_pubSockets.find(topic) == g_pubSockets.end() && g_zctx) {
            if (!TopicManagerClient::instance().waitReady(1, 50)) {
                Logger::log(LogLevel::WARN, "[ZMQ-TCP] service not ready, skip pub bind for topic=" + topic);
            } else {
                auto addr = TopicManagerClient::instance().registerTopic(topic, PublishMode::ZmqTcp, owner);
                if (!addr.empty()) {
                    ::std::string bindAddr = addr;
                    auto pos = bindAddr.find("://localhost:");
                    if (pos != ::std::string::npos) bindAddr.replace(pos + 3, 9, "*:");
                    auto pub = ::std::unique_ptr<zmq::socket_t>(new zmq::socket_t(*g_zctx, zmq::socket_type::pub));
                    pub->bind(bindAddr.c_str());
                    g_pubSockets[topic] = std::move(pub);
                    Logger::log(LogLevel::INFO, "[ZMQ-TCP] pub bind address=" + bindAddr + " (topic=" + topic + ")");
                }
            }
        }
    }
#endif
    {
        ::std::lock_guard<::std::mutex> lock(g_topicMutex);
        g_topics[topic] = mode;
    }
    Logger::log(LogLevel::DEBUG, "[PUBSUB] publishInit topic=" + topic + " mode=" + ::std::to_string((int)mode));
    return ErrorCode::Ok;
}

ErrorCode PubSub::publish(const ::std::string& topic, ::std::shared_ptr<IData> data) {
    PublishMode mode;
    {
        ::std::lock_guard<::std::mutex> lock(g_topicMutex);
        auto it = g_topics.find(topic);
        if (it == g_topics.end()) return ErrorCode::PUBSUB_PUBLISH_FAILED;
        mode = it->second;
    }
    if (mode == PublishMode::AsyncQueue) {
        {
            ::std::lock_guard<::std::mutex> qlock(g_queueMutex);
            g_queues[topic].push_back(data);
        }
        g_queueCv.notify_one();
        return ErrorCode::Ok;
    }
#ifdef PUBSUB_WITH_ZMQ
    if (mode == PublishMode::ZmqInproc) {
        ::std::lock_guard<::std::mutex> zlock(g_zmqMutex);
        if (!g_zctx) return ErrorCode::PUBSUB_PUBLISH_FAILED;
        zmq::socket_t push(*g_zctx, zmq::socket_type::push);
        ::std::string endpoint = "inproc://" + topic;
        push.connect(endpoint.c_str());
        ::std::string payload = data ? data->toString() : ::std::string();
        zmq::message_t msg(payload.data(), payload.size());
        Logger::log(LogLevel::DEBUG, "[ZMQ-INPROC-SEND] topic=" + topic + " bytes=" + ::std::to_string(payload.size()));
        auto ok = push.send(msg, zmq::send_flags::dontwait);
        push.close();
        return ok ? ErrorCode::Ok : ErrorCode::PUBSUB_PUBLISH_FAILED;
    } else if (mode == PublishMode::ZmqTcp) {
        ::std::lock_guard<::std::mutex> zlock(g_zmqMutex);
        auto it = g_pubSockets.find(topic);
        if (it == g_pubSockets.end()) return ErrorCode::PUBSUB_PUBLISH_FAILED;
        ::std::string payload = topic + " " + (data ? data->toString() : ::std::string());
        zmq::message_t msg(payload.data(), payload.size());
        Logger::log(LogLevel::DEBUG, "[ZMQ-TCP-SEND] topic=" + topic + " bytes=" + ::std::to_string(payload.size()));
        auto ok = it->second->send(msg, zmq::send_flags::none);
        return ok ? ErrorCode::Ok : ErrorCode::PUBSUB_PUBLISH_FAILED;
    }
#endif
    deliver(topic, data);
    return ErrorCode::Ok;
}

int64_t PubSub::subscribe(const ::std::string& topic, const ::std::string& owner,
                          ::std::function<void(const ::std::string&, ::std::shared_ptr<IData>)> callback) {
    Observer ob{g_nextObserverId++, callback};
    {
        ::std::lock_guard<::std::mutex> lock(g_subMutex);
        g_subscribers[topic].push_back(ob);
    }
#ifdef PUBSUB_WITH_ZMQ
    // 如果该主题为 ZmqTcp，建立 SUB 连接并注册 poller
    PublishMode mode;
    {
        ::std::lock_guard<::std::mutex> tlock(g_topicMutex);
        auto it = g_topics.find(topic);
        mode = (it == g_topics.end()) ? PublishMode::Sync : it->second;
    }
    if (mode == PublishMode::ZmqTcp) {
        ::std::lock_guard<::std::mutex> zlock(g_zmqMutex);
        if (g_subSockets.find(topic) == g_subSockets.end() && g_zctx) {
            auto info = TopicManagerClient::instance().getTopicInfo(topic, owner);
            if (!info.address.empty()) {
                auto sub = ::std::unique_ptr<zmq::socket_t>(new zmq::socket_t(*g_zctx, zmq::socket_type::sub));
                sub->connect(info.address.c_str());
                sub->set(zmq::sockopt::subscribe, topic.c_str());
                g_subSockets[topic] = std::move(sub);
                Logger::log(LogLevel::INFO, "[ZMQ-TCP] sub connect=" + info.address + " subscribe=" + topic);
            }
        }
    }
#endif
    return ob.id;
}

ErrorCode PubSub::unsubscribe(int64_t observerId, const ::std::string& topic) {
    {
        ::std::lock_guard<::std::mutex> lock(g_subMutex);
        auto it = g_subscribers.find(topic);
        if (it == g_subscribers.end()) return ErrorCode::Ok;
        auto& vec = it->second;
        vec.erase(::std::remove_if(vec.begin(), vec.end(), [&](const Observer& o){ return o.id == observerId; }), vec.end());
    }
    return ErrorCode::Ok;
}

}
