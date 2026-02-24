#pragma once
#include <functional>
#include <memory>
#include <string>
#include "IData.h"
#include "baseutil/ErrorCode.h"
#include "pubsub/PublishMode.h"

namespace Utils {

class TopicManagerClient;

class PubSub {
public:
    static PubSub& instance();
    ErrorCode publishInit(const std::string& topic, PublishMode mode, const std::string& owner);
    ErrorCode publish(const std::string& topic, std::shared_ptr<IData> data);
    int64_t subscribe(const std::string& topic, const std::string& owner, 
                      std::function<void(const std::string&, std::shared_ptr<IData>)> callback);
    ErrorCode unsubscribe(int64_t observerId, const std::string& topic);
private:
    PubSub();
    ~PubSub();
    PubSub(const PubSub&) = delete;
    PubSub& operator=(const PubSub&) = delete;
};

}
