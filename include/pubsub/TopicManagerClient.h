#pragma once

#include <string>
#include <vector>
#include <functional>
#include <memory>
#include <mutex>
#include "sonic/sonic.h"

namespace Utils {

// 简化响应结构，仅保留基础信息
struct TopicResponse {
    bool success;
    std::string endpoint;
    std::string error;
    
    TopicResponse(bool s = false, const std::string& ep = "", const std::string& err = "")
        : success(s), endpoint(ep), error(err) {}
};

class TopicManagerClient {
public:
    static TopicManagerClient& instance();

    // 设置服务地址 (默认 tcp://localhost:15001)
    void setServiceAddress(const std::string& addr);
    
    // 获取广播订阅地址 (默认 tcp://localhost:15002)
    std::string getDiscoveryAddress() const;

    // 注册主题 (仅更新本地状态，由 tick() 驱动心跳)
    void registerTopic(const std::string& topic, const std::string& addr);

    // 主循环驱动：检查时间并发送心跳
    void tick();

private:
    TopicManagerClient();
    ~TopicManagerClient();
    
    struct TopicInfo {
        std::string topic;
        std::string addr;
    };

    std::mutex m_mutex;
    std::vector<TopicInfo> m_topics;
    std::string m_serverAddr = "tcp://localhost:15001";
    std::string m_discoveryAddr = "tcp://localhost:15002";
    
    std::unique_ptr<void, std::function<void(void*)>> m_ctx; // 使用 void* 避免头文件依赖 zmq
    std::unique_ptr<void, std::function<void(void*)>> m_sock;
    
    uint64_t m_lastHeartbeatTime = 0;
};

}
