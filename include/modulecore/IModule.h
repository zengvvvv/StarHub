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

    static 
};

} // namespace Module

#endif // IMODULE_H
