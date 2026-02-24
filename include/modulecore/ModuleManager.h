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
    Utils::ErrorCode loadModule(const std::string& name, const ModuleConfig& config);
    Utils::ErrorCode startModule(const std::string& name);
    Utils::ErrorCode stopModule(const std::string& name);
    Utils::ErrorCode unloadModule(const std::string& name);
    IModulePtr getModule(const std::string& name);
    std::vector<std::string> getAvailableModules() const;
private:
    ModuleManager() = default;
    ~ModuleManager() = default;
    ModuleManager(const ModuleManager&) = delete;
    ModuleManager& operator=(const ModuleManager&) = delete;
    std::map<std::string, IModulePtr> m_modules;
    std::map<std::string, void*> m_handles;
    std::vector<std::string> m_available;
};

}
