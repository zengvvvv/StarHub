#pragma once
#include <string>
#include <cstdint>
#include "pubsub/PublishMode.h"

namespace Utils {

struct TopicInfo {
    PublishMode mode;
    std::string address;
    std::string owner;
    uint16_t port;
};

}
