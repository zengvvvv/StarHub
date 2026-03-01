#pragma once
#include <string>
#include <vector>
#include "datatypes/DataTypes.h"
#include "pubsub/PubSub.h"

namespace Utils {

struct TopicInfo {
    std::string topic;
    std::string owner;
    Utils::PublishMode mode;
    std::string address;
};

class TopicManagerClient {
public:
    static TopicManagerClient& instance();
    
    // 设置 TopicManager 服务地址
    void setServiceAddress(const std::string& addr);

    // 向 TopicManager 注册主题
    Utils::TopicResponse registerTopic(const std::string& topic, const std::string& owner, const std::vector<std::string>& prefer);

    // 查询主题信息
    TopicInfo getTopicInfo(const std::string& topic, const std::string& owner);

private:
    TopicManagerClient() = default;
    ~TopicManagerClient() = default;
    TopicManagerClient(const TopicManagerClient&) = delete;
    TopicManagerClient& operator=(const TopicManagerClient&) = delete;
};

}
