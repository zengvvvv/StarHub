#pragma once

#include "modulecore/IModule.h"
#include <string>
#include <memory>
#include <mutex>
#include <thread>
#include "sonic/sonic.h"
#include <zmq.hpp>

namespace Module {

class VersionUpdateModule : public Module::IModule {
public:
    VersionUpdateModule();
    virtual ~VersionUpdateModule();

    bool load(const Module::ModuleConfig& config) override;
    void init() override;
    bool start() override;
    void stop() override;
    void unload() override;
    bool execute() override;

private:
    void handleRequest();
    std::string processRequest(const std::string& reqStr);

private:
    std::string m_version = "1.0.0";
    bool m_running = false;
    // N+0 Mode: No internal thread needed
    // std::unique_ptr<std::thread> m_thread;
    
    // ZMQ for external communication
    std::unique_ptr<zmq::context_t> m_ctx;
    std::unique_ptr<zmq::socket_t> m_sock;
    std::string m_bindAddress = "tcp://*:15004"; // Different port from ConfigManager

    std::mutex m_mutex;
};

} // namespace Module
