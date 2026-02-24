#pragma once
#include <string>
#include <mutex>
#include "pubsub/TopicInfo.h"

namespace Utils {

class TopicManagerClient {
public:
    static TopicManagerClient& instance();
    TopicManagerClient();
    ~TopicManagerClient();
    void setServiceAddress(const std::string& address);
    std::string registerTopic(const std::string& topic, PublishMode mode, const std::string& owner);
    TopicInfo getTopicInfo(const std::string& topic, const std::string& owner);
    void unregisterTopic(const std::string& topic, const std::string& owner);
    bool waitReady(int retries = 20, int timeoutMs = 100);
private:
    std::string m_serviceAddress = "tcp://localhost:15500";
    std::mutex m_mutex;
    bool sendRequest(const std::string& payload, std::string& resp, int timeoutMs = 150, int retries = 1);
};

}
