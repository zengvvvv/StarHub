#pragma once

#include "modulecore/IModule.h"
#include "baseutil/JsonWrapper.h"
#include <map>
#include <string>
#include <atomic>
#include <mutex>
#include <sys/types.h>

class WatchdogModule : public Module::IModule {
public:
    WatchdogModule();
    virtual ~WatchdogModule();

    virtual bool load(const Module::ModuleConfig& config) override;
    virtual void init() override;
    virtual bool start() override;
    virtual void stop() override;
    virtual void unload() override;
    virtual bool execute() override;

private:
    void checkProcesses(); // Replaces monitorTask loop
    void startProcess(const std::string& name, const std::string& executable, const Utils::JsonNode& node);
    std::string getExecutablePath();
    void ensureConfigLoaded();

    std::atomic<bool> m_running{false};
    std::map<std::string, pid_t> m_pids;
    std::mutex m_mutex;
    
    // State for non-blocking execution
    Utils::JsonWrapper m_json;
    bool m_configLoaded{false};
    std::string m_hwID;
};

MODULE_EXPORT Module::IModule* create_module();
MODULE_EXPORT void destroy_module(Module::IModule* module);
