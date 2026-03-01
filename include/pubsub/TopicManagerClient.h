#pragma once
#include <string>
#include <vector>
#include "datatypes/DataTypes.h"
#include "pubsub/TopicInfo.h"

namespace Utils {

class TopicManagerClient {
public:
    static TopicManagerClient& instance();
    
    // Set TopicManager service address
    void setServiceAddress(const std::string& addr);

    // Register topic
    Utils::TopicResponse registerTopic(const std::string& topic, const std::string& owner, const std::vector<std::string>& prefer);

    // Query topic info
    TopicInfo getTopicInfo(const std::string& topic, const std::string& owner);

private:
    TopicManagerClient() = default;
    ~TopicManagerClient() = default;
    TopicManagerClient(const TopicManagerClient&) = delete;
    TopicManagerClient& operator=(const TopicManagerClient&) = delete;
};

}
