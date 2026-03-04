#pragma once
#include "modulecore/IModule.h"
#include "pubsub/TopicInfo.h"
#include <atomic>
#include <thread>
#include <map>
#include <vector>
#include <string>

namespace Module {

class TopicManagerModule : public IModule {
public:
    virtual ~TopicManagerModule() = default;

    bool load(const ModuleConfig& config) override;
    void init() override;
    bool start() override;
    void stop() override;
    void unload() override;

private:
    std::string m_name;
    std::atomic<bool> m_run{false};
    // N+0 Mode: No internal thread needed
    // std::thread m_th;
    std::map<std::string, Utils::TopicInfo> m_topicTable;
    std::vector<bool> m_portBitmap;
    uint16_t m_startPort = 15100;
    uint16_t m_endPort = 15999;
    std::string m_bindAddress = "tcp://*:15001";

#ifdef PUBSUB_WITH_ZMQ
    // N+0 Mode: Driven by Main Loop
    // void serve();
    std::unique_ptr<zmq::context_t> m_context;
    std::unique_ptr<zmq::socket_t> m_socket;
#endif
    std::string handleRequest(const std::string& s);
    uint16_t allocatePort();
    void releasePort(uint16_t port);
    std::string replyPublishInit(const std::string& topic, const std::string& owner, const std::vector<std::string>& prefer);
    std::string replySubscribeQuery(const std::string& topic);
    std::string replyUnregister(const std::string& topic, const std::string& owner);
    
    // N+0 Mode
    virtual bool execute() override;
};

}
