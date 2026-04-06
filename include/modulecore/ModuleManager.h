#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "modulecore/IModule.h"
#include "baseutil/ErrorCode.h"

namespace Module {

class ModuleManager {
public:
    static ModuleManager& instance();
    int scanModules(const std::string& path);
    bool loadModule(const std::string& name, const ModuleConfig& config);
    bool loadModule(const std::string& name); // Overload for default config
    bool startModule(const std::string& name);
    void stopModule(const std::string& name);
    void unloadModule(const std::string& name);
    void startAll(); // Start all loaded modules
    void executeAll(); // Execute all loaded modules
    void stopAll(); // Stop all loaded modules

    std::shared_ptr<IModule> getModule(const std::string& name);
    std::vector<std::string> getAvailableModules() const;
    void setModuleDir(const std::string& dir);

private:
    using DestroyFn = void (*)(IModule*);

    ModuleManager();
    ~ModuleManager();
    ModuleManager(const ModuleManager&) = delete;
    ModuleManager& operator=(const ModuleManager&) = delete;

    std::map<std::string, std::shared_ptr<IModule>> m_modules;
    std::map<std::string, void*> m_handles; // dlopen handles
    std::map<std::string, DestroyFn> m_destroyFns;
    std::vector<std::string> m_available;
    std::string m_moduleDir;
};

}
