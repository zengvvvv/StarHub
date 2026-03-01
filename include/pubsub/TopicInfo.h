#pragma once
#include <string>
#include <cstdint>
#include "pubsub/PublishMode.h"

namespace Utils {

struct TopicInfo {
    std::string topic;
    std::string owner;
    PublishMode mode;
    std::string address;
    uint16_t port;
};

}
