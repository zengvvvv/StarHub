#pragma once
#include "modulecore/IModule.h"
#include <string>
#include <atomic>
#include <thread>
#include <memory>
#include "zmq.hpp"

namespace Module {

class VersionUpdateModule : public IModule {
public:
    bool load(const ModuleConfig& config) override;
    void init() override;
    bool start() override;
    void stop() override;
    void unload() override;
    bool execute() override;

private:
    std::string m_name;
    std::unique_ptr<zmq::context_t> m_ctx;
    std::unique_ptr<zmq::socket_t> m_sock;
    std::string m_bindAddress = "tcp://*:15003";

    std::string handleRequest(const std::string& reqStr);
    int sshExec(const std::string& ip, const std::string& cmd, std::string& output);
    int scpSend(const std::string& ip, const std::string& localPath, const std::string& remotePath);
};

}
