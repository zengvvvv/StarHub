#pragma once
#include "modulecore/IModule.h"
#include <string>
#include <atomic>
#include <thread>
#include <mutex>
#include "sonic/sonic.h"
#include "zmq.hpp"

namespace Module {

class ConfigManagerModule : public IModule {
public:
    bool load(const ModuleConfig& config) override;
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
    
    void loadConfigFromFile();
    bool saveConfigToFile();
    std::string handleRequest(const std::string& reqStr);
};

}
