#include "modulecore/ModuleManager.h"
#include "baseutil/Logger.h" // Use LOGS_* macros
#include <dlfcn.h>
#include <dirent.h>
#include <cstring>
#include <unistd.h>
#include <array>
#include <exception>

namespace Module {

using namespace BaseUtil; // For Logger macros

ModuleManager& ModuleManager::instance() {
    static ModuleManager inst;
    return inst;
}

ModuleManager::ModuleManager() {
    // Default module dir: current executable dir / modules or just ./modules
    // For now, let's assume LD_LIBRARY_PATH or relative path
    m_moduleDir = "./";
}

ModuleManager::~ModuleManager() {
    stopAll();
    // unloadAll();
}

void ModuleManager::setModuleDir(const std::string& dir) {
    m_moduleDir = dir;
}

int ModuleManager::scanModules(const std::string& path) {
    // Simple scan logic, for now assume we know names
    return 0;
}

bool ModuleManager::loadModule(const std::string& name) {
    ModuleConfig config;
    config.name = name;
    return loadModule(name, config);
}

bool ModuleManager::loadModule(const std::string& name, const ModuleConfig& config) {
    if (m_modules.find(name) != m_modules.end()) return true;

    std::string libName = "lib" + name + ".so";
    // Try multiple paths
    std::vector<std::string> paths = {
        m_moduleDir + "/" + libName,
        "./" + libName,
        "../lib/" + libName,
        "/usr/local/lib/" + libName
    };

    void* handle = nullptr;
    for (const auto& p : paths) {
        handle = dlopen(p.c_str(), RTLD_NOW | RTLD_GLOBAL);
        if (handle) {
            LOGS_INFO("ModuleManager: Loaded {}", p);
            break;
        }
    }

    if (!handle) {
        LOGS_ERROR("ModuleManager: dlopen failed for {}: {}", name, dlerror());
        return false;
    }

    // Resolve canonical symbol first, keep old symbol names as fallback.
    using CreateFn = IModule* (*)();
    CreateFn createFn = nullptr;
    const std::array<const char*, 3> createSymbols = {kCreateModuleSymbol, "create", "CreateModule"};
    for (const auto* symbol : createSymbols) {
        createFn = reinterpret_cast<CreateFn>(dlsym(handle, symbol));
        if (createFn) {
            LOGS_INFO("ModuleManager: Using symbol '{}' for {}", symbol, name);
            break;
        }
    }
    if (!createFn) {
        LOGS_ERROR("ModuleManager: dlsym failed for create symbol in {}: {}", name, dlerror());
        dlclose(handle);
        return false;
    }

    IModule* module = createFn();
    if (!module) {
        LOGS_ERROR("ModuleManager: create returned null for {}", name);
        dlclose(handle);
        return false;
    }

    if (!module->load(config)) {
        LOGS_ERROR("ModuleManager: Module {} failed to load()", name);
        delete module;
        dlclose(handle);
        return false;
    }

    // Resolve optional destroy symbol (fallback to delete if absent).
    using DestroyFn = void (*)(IModule*);
    DestroyFn destroyFn = reinterpret_cast<DestroyFn>(dlsym(handle, kDestroyModuleSymbol));

    module->init();

    m_handles[name] = handle;
    m_destroyFns[name] = destroyFn;
    // Ownership is managed explicitly in unloadModule() via destroy symbol or delete.
    m_modules[name] = std::shared_ptr<IModule>(module, [](IModule*) {});

    return true;
}

bool ModuleManager::startModule(const std::string& name) {
    if (m_modules.find(name) == m_modules.end()) return false;
    return m_modules[name]->start();
}

void ModuleManager::stopModule(const std::string& name) {
    if (m_modules.find(name) != m_modules.end()) {
        m_modules[name]->stop();
    }
}

void ModuleManager::unloadModule(const std::string& name) {
    auto moduleIt = m_modules.find(name);
    if (moduleIt == m_modules.end()) return;

    IModule* raw = moduleIt->second.get();
    moduleIt->second->unload();
    moduleIt->second.reset();
    m_modules.erase(moduleIt);

    auto destroyIt = m_destroyFns.find(name);
    if (destroyIt != m_destroyFns.end() && destroyIt->second && raw) {
        destroyIt->second(raw);
    } else if (raw) {
        delete raw;
    }
    m_destroyFns.erase(name);

    auto handleIt = m_handles.find(name);
    if (handleIt != m_handles.end()) {
        dlclose(handleIt->second);
        m_handles.erase(handleIt);
    }
}

void ModuleManager::startAll() {
    for (auto& pair : m_modules) {
        if (!pair.second->start()) {
            LOGS_ERROR("ModuleManager: Failed to start module: {}", pair.first);
        }
    }
}

void ModuleManager::executeAll() {
    for (auto& pair : m_modules) {
        try {
            if (!pair.second->execute()) {
                LOGS_WARN("ModuleManager: Module {} execute() returned false", pair.first);
            }
        } catch (const std::exception& e) {
            LOGS_ERROR("ModuleManager: Module {} execute() threw exception: {}", pair.first, e.what());
        } catch (...) {
            LOGS_ERROR("ModuleManager: Module {} execute() threw unknown exception", pair.first);
        }
    }
}

void ModuleManager::stopAll() {
    for (auto& pair : m_modules) {
        pair.second->stop();
    }
}

std::shared_ptr<IModule> ModuleManager::getModule(const std::string& name) {
    if (m_modules.find(name) != m_modules.end()) return m_modules[name];
    return nullptr;
}

std::vector<std::string> ModuleManager::getAvailableModules() const {
    return m_available;
}

}
