#include "zmq.hpp"
#include "sonic/sonic.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <map>
#include <mutex>
#include <vector>

// 简单的 TopicManager 服务端实现
// 实际项目中应作为独立进程运行
class SimpleTopicManager {
public:
    SimpleTopicManager() {
        m_ctx = std::make_unique<zmq::context_t>(1);
        m_repSock = std::make_unique<zmq::socket_t>(*m_ctx, zmq::socket_type::rep);
        m_pubSock = std::make_unique<zmq::socket_t>(*m_ctx, zmq::socket_type::pub);
    }

    void start() {
        try {
            m_repSock->bind("tcp://*:15001");
            m_pubSock->bind("tcp://*:15002");
            std::cout << "TopicManager: Started on 15001 (REP) and 15002 (PUB)" << std::endl;
        } catch (const zmq::error_t& e) {
            std::cerr << "TopicManager: Bind failed: " << e.what() << std::endl;
            return;
        }

        m_running = true;
        m_thread = std::thread([this]() {
            while (m_running) {
                zmq::message_t request;
                // 阻塞接收心跳 (实际应使用 poll 以便退出)
                auto res = m_repSock->recv(request, zmq::recv_flags::none);
                if (!res) continue;

                std::string reqStr(static_cast<char*>(request.data()), request.size());
                
                // 简单解析
                sonic_json::Document doc;
                doc.Parse(reqStr);
                
                if (!doc.HasParseError() && doc.HasMember("cmd") && 
                    std::string(doc["cmd"].GetString()) == "heartbeat" && 
                    doc.HasMember("topics")) {
                    
                    auto topics = doc["topics"].GetArray();
                    for (size_t i = 0; i < topics.Size(); ++i) {
                        auto t = topics[i].GetObject();
                        std::string topic = t["topic"].GetString();
                        std::string addr = t["addr"].GetString();
                        
                        // 广播在线通知 (无条件广播，或者仅当变更时广播)
                        // 为了确保客户端能收到，每次心跳都广播是安全的 (幂等)
                        broadcastOnline(topic, addr);
                    }
                }

                // 回复 OK
                zmq::message_t reply(2);
                memcpy(reply.data(), "OK", 2);
                m_repSock->send(reply, zmq::send_flags::none);
            }
        });
    }

    void stop() {
        m_running = false;
        // 关闭 socket 触发退出 (略)
        if (m_thread.joinable()) m_thread.join();
    }

private:
    void broadcastOnline(const std::string& topic, const std::string& addr) {
        sonic_json::Document doc;
        auto& alloc = doc.GetAllocator();
        doc.SetObject();
        doc.AddMember("cmd", "online", alloc);
        doc.AddMember("topic", sonic_json::Node(topic, alloc), alloc);
        doc.AddMember("addr", sonic_json::Node(addr, alloc), alloc);

        sonic_json::WriteBuffer buffer;
        doc.Serialize(buffer);
        std::string msgStr = buffer.ToString();

        zmq::message_t msg(msgStr.data(), msgStr.size());
        m_pubSock->send(msg, zmq::send_flags::none);
    }

    std::unique_ptr<zmq::context_t> m_ctx;
    std::unique_ptr<zmq::socket_t> m_repSock;
    std::unique_ptr<zmq::socket_t> m_pubSock;
    std::thread m_thread;
    bool m_running = false;
};
