#pragma once
#include "modulecore/IModule.h"
#include <thread>
#include <atomic>
#include <string>

namespace Module {

class ThreadPublisherModule : public IModule {
public:
    // 加载模块配置
    bool load(const ModuleConfig& config) override;
    // 初始化资源
    void init() override;
    // 启动模块
    bool start() override;
    // 停止模块
    void stop() override;
    // 卸载资源
    void unload() override;
    
    // N+0 Mode
    virtual bool execute() override;

private:
    std::string m_name;
    // std::thread m_th; // N+0 Mode
    std::atomic<bool> m_run{false};
    std::chrono::steady_clock::time_point m_lastExecTime;
};

}
MODULE_EXPORT Module::IModule* create_module();
MODULE_EXPORT void destroy_module(Module::IModule* module);
