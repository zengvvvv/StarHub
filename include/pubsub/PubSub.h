#pragma once
#include <string>
#include <memory>
#include <functional>
#include <vector>
#include "IData.h"

namespace Utils {

enum class PublishMode {
    ZmqInproc,
    ZmqTcp,
    Shm,
    Sync
};

struct Observer {
    long id;
    std::string topic;
    std::string owner;
    std::function<void(const std::string&, std::shared_ptr<Utils::IData>)> callback;
};

class PubSub {
public:
    static PubSub& instance();

    void publishInit(const std::string& topic, PublishMode mode, const std::string& owner);

    void publish(const std::string& topic, std::shared_ptr<Utils::IData> data);

    long subscribe(const std::string& topic, const std::string& owner, std::function<void(const std::string&, std::shared_ptr<Utils::IData>)> callback);

    void unsubscribe(long id, const std::string& topic);

private:
    PubSub();
    ~PubSub();
    PubSub(const PubSub&) = delete;
    PubSub& operator=(const PubSub&) = delete;

    class Impl;
    std::unique_ptr<Impl> m_impl;
};

}
