#pragma once
#include "modulecore/IModule.h"
#include "sonic/sonic.h"
#include "zmq.hpp"
#include <string>
#include <mutex>
#include <memory>
#include <thread>
#include <atomic>

namespace Module {

class ConfigManagerModule : public Module::IModule {
public:
    bool load(const Module::ModuleConfig& config) override;
    void init() override;
    bool start() override;
    void stop() override;
    void unload() override;
    bool execute() override;

private:
    std::string m_configPath;
    sonic_json::Document m_doc;
    std::mutex m_mutex;
    
    std::unique_ptr<zmq::context_t> m_ctx;
    std::unique_ptr<zmq::socket_t> m_sock;
    std::string m_bindAddress = "tcp://*:15002";

    std::atomic<bool> m_running{false};
    // N+0 Mode: No internal thread needed
    // std::unique_ptr<std::thread> m_thread;

    void loadConfigFromFile();
    bool saveConfigToFile();
    std::string handleRequest(const std::string& reqStr);
};

}
