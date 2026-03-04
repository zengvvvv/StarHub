#ifndef LOG_MANAGER_MODULE_H
#define LOG_MANAGER_MODULE_H

#include "modulecore/IModule.h"
#include <string>
#include <memory>
#include <map>
#include <atomic>
#include <mutex>
#include <zmq.hpp>
#include <set>
#include <spdlog/spdlog.h>
#include <thread>

namespace Module {

class LogManagerModule : public IModule {
public:
    LogManagerModule();
    virtual ~LogManagerModule();

    bool load(const ModuleConfig& config) override;
    void init() override;
    bool start() override;
    void stop() override;
    void unload() override;

private:
    // N+0 Mode: Driven by Main Loop
    // void run();
    virtual bool execute() override;
    std::shared_ptr<spdlog::logger> getFileLogger(const std::string& moduleName);

    std::shared_ptr<zmq::context_t> m_context;
    std::unique_ptr<zmq::socket_t> m_socket;
    
    std::atomic<bool> m_running;
    // N+0 Mode: No internal threads
    // std::unique_ptr<std::thread> m_thread;

    std::mutex m_loggersMutex;
    std::map<std::string, std::shared_ptr<spdlog::logger>> m_fileLoggers;
    std::set<std::string> m_connectedEndpoints;
    // std::unique_ptr<std::thread> m_discoveryThread;
    // void discoveryLoop();
};

} // namespace Module

#endif // LOG_MANAGER_MODULE_H
