#ifndef IMODULE_H
#define IMODULE_H

#include <string>
#include <vector>

namespace Module {

struct ModuleConfig {
    std::string name;
    std::string configPath;
    // Add other config fields if necessary
};

class IModule {
protected:
    std::string m_moduleName;

public:
    virtual ~IModule() {}

    virtual bool load(const ModuleConfig& config) {
        m_moduleName = config.name;
        return true;
    }

    virtual const std::string& GetModuleName() const {
        return m_moduleName;
    }

    virtual void init() = 0;
    virtual bool start() = 0;
    virtual void stop() = 0;
    virtual void unload() = 0;
    
    // N+0 模式支持：由主循环调用的周期性任务接口
    // 返回值: true 表示继续运行，false 表示请求退出或出错
    virtual bool execute() { return true; }

    static 
};

} // namespace Module

#endif // IMODULE_H
