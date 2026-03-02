#pragma once
#include <string>
#include <vector>
#include "datatypes/DataTypes.h"
#include "pubsub/TopicInfo.h"

namespace Utils {

struct TopicDiscoveryResponse {
    bool success;
    std::vector<std::string> endpoints;
};

class TopicManagerClient {
public:
    static TopicManagerClient& instance();
    
    // Set TopicManager service address
    void setServiceAddress(const std::string& addr);

    // Register topic
    Utils::TopicResponse registerTopic(const std::string& topic, const std::string& owner, const std::vector<std::string>& prefer);

    // Query topic info
    TopicDiscoveryResponse queryTopic(const std::string& topic);

private:
    TopicManagerClient();
    ~TopicManagerClient();
    TopicManagerClient(const TopicManagerClient&) = delete;
    TopicManagerClient& operator=(const TopicManagerClient&) = delete;
};

}
