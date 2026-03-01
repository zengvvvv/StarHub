#include "modulecore/ModuleManager.h"
#include <iostream>
#include <dlfcn.h>
#include <dirent.h>
#include <cstring>
#include <unistd.h>

namespace Module {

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
            std::cout << "Loaded " << p << std::endl;
            break;
        }
    }

    if (!handle) {
        std::cerr << "dlopen failed for " << name << ": " << dlerror() << std::endl;
        return false;
    }

    // Load create symbol
    // Expected symbol: extern "C" IModule* create()
    typedef IModule* (*CreateFn)();
    CreateFn createFn = (CreateFn)dlsym(handle, "create");
    if (!createFn) {
        std::cerr << "dlsym failed for create in " << name << ": " << dlerror() << std::endl;
        dlclose(handle);
        return false;
    }

    IModule* module = createFn();
    if (!module) {
        std::cerr << "create returned null for " << name << std::endl;
        dlclose(handle);
        return false;
    }

    if (!module->load(config)) {
        std::cerr << "Module " << name << " failed to load()" << std::endl;
        delete module;
        dlclose(handle);
        return false;
    }

    module->init();

    m_handles[name] = handle;
    m_modules[name] = std::shared_ptr<IModule>(module); // Note: custom deleter needed if we want to call unload/delete manually, but shared_ptr default delete is fine for now as we manage handles separately.
    // Ideally we should wrap handle in shared_ptr deleter.
    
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
    if (m_modules.find(name) != m_modules.end()) {
        m_modules[name]->unload();
        m_modules.erase(name);
        if (m_handles.find(name) != m_handles.end()) {
            dlclose(m_handles[name]);
            m_handles.erase(name);
        }
    }
}

void ModuleManager::startAll() {
    for (auto& pair : m_modules) {
        if (!pair.second->start()) {
            std::cerr << "Failed to start module: " << pair.first << std::endl;
        }
    }
}

void ModuleManager::stopAll() {
    for (auto& pair : m_modules) {
        pair.second->stop();
    }
}

void ModuleManager::executeAll() {
    for (auto& pair : m_modules) {
        pair.second->execute();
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
