#include "modulecore/ModuleManager.h"
#include "baseutil/Logger.h"
#include <algorithm>
#ifdef _WIN32
#include <Windows.h>
#include <vector>
#else
#include <dlfcn.h>
#include <dirent.h>
#include <vector>
#endif
#include <string>

namespace Module {

ModuleManager& ModuleManager::instance() {
    static ModuleManager inst;
    return inst;
}

int ModuleManager::scanModules(const std::string& path) {
    m_available.clear();
#ifdef _WIN32
    std::string patt = path + "\\*.dll";
    WIN32_FIND_DATAA ffd;
    HANDLE hFind = FindFirstFileA(patt.c_str(), &ffd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            std::string fname = ffd.cFileName;
            if (fname.size() > 4) {
                std::string base = fname.substr(0, fname.size() - 4);
                if (base.rfind("lib", 0) == 0) base = base.substr(3);
                m_available.push_back(base);
            }
        } while (FindNextFileA(hFind, &ffd) != 0);
        FindClose(hFind);
    }
#else
    DIR* dir = opendir(path.c_str());
    if (dir) {
        struct dirent* ent;
        while ((ent = readdir(dir)) != nullptr) {
            std::string fname = ent->d_name;
            if (fname.size() > 3 && fname.rfind(".so") == fname.size()-3) {
                std::string base = fname.substr(0, fname.size() - 3);
                if (base.rfind("lib", 0) == 0) base = base.substr(3);
                m_available.push_back(base);
            }
        }
        closedir(dir);
    }
#endif
    return (int)m_available.size();
}

Utils::ErrorCode ModuleManager::loadModule(const std::string& name, const ModuleConfig& config) {
    if (m_modules.find(name) != m_modules.end()) return Utils::ErrorCode::Ok;
    std::string base = "build/bin/modules/";
#ifdef _WIN32
    std::string dllPath = base + name + ".dll";
    std::string dllAlt = base + "lib" + name + ".dll";
#else
    std::string dllPath = base + "lib" + name + ".so";
    std::string dllAlt = base + name + ".so";
#endif
#ifdef _WIN32
    HMODULE h = LoadLibraryA(dllPath.c_str());
    if (!h) h = LoadLibraryA(dllAlt.c_str());
    if (!h) {
        char exePath[MAX_PATH] = {0};
        GetModuleFileNameA(NULL, exePath, MAX_PATH);
        std::string p(exePath);
        auto pos = p.find_last_of("\\/");
        std::string exeDir = pos == std::string::npos ? "." : p.substr(0, pos);
        std::string m1 = exeDir + "\\modules\\" + name + ".dll";
        std::string m2 = exeDir + "\\modules\\lib" + name + ".dll";
        h = LoadLibraryA(m1.c_str());
        if (!h) h = LoadLibraryA(m2.c_str());
    }
    if (!h) return Utils::ErrorCode::MODULE_LIBRARY_LOAD_FAILED;
    FARPROC p = GetProcAddress(h, CreateModuleSymbol());
    if (!p) { FreeLibrary(h); return Utils::ErrorCode::MODULE_SYMBOL_NOT_FOUND; }
    CreateModuleFn fn = reinterpret_cast<CreateModuleFn>(p);
    IModule* raw = fn();
#else
    void* h = dlopen(dllPath.c_str(), RTLD_NOW);
    if (!h) h = dlopen(dllAlt.c_str(), RTLD_NOW);
    if (!h) {
        char exePath[1024] = {0};
        ssize_t n = readlink("/proc/self/exe", exePath, sizeof(exePath)-1);
        std::string p = n > 0 ? std::string(exePath, n) : std::string();
        auto pos = p.find_last_of("\\/");
        std::string exeDir = pos == std::string::npos ? "." : p.substr(0, pos);
        std::string m1 = exeDir + "/modules/" + "lib" + name + ".so";
        std::string m2 = exeDir + "/modules/" + name + ".so";
        h = dlopen(m1.c_str(), RTLD_NOW);
        if (!h) h = dlopen(m2.c_str(), RTLD_NOW);
    }
    if (!h) return Utils::ErrorCode::MODULE_LIBRARY_LOAD_FAILED;
    void* p = dlsym(h, CreateModuleSymbol());
    if (!p) { dlclose(h); return Utils::ErrorCode::MODULE_SYMBOL_NOT_FOUND; }
    CreateModuleFn fn = reinterpret_cast<CreateModuleFn>(p);
    IModule* raw = fn();
#endif
    if (!raw) {
#ifdef _WIN32
        FreeLibrary(h);
#else
        dlclose(h);
#endif
        return Utils::ErrorCode::MODULE_NOT_FOUND;
    }
    IModulePtr mod(raw);
    if (!mod->load(config)) {
#ifdef _WIN32
        FreeLibrary(h);
#else
        dlclose(h);
#endif
        return Utils::ErrorCode::MODULE_LOAD_FAILED;
    }
    mod->init();
    m_modules[name] = mod;
    m_handles[name] = (void*)h;
    return Utils::ErrorCode::Ok;
}

Utils::ErrorCode ModuleManager::startModule(const std::string& name) {
    auto it = m_modules.find(name);
    if (it == m_modules.end()) return Utils::ErrorCode::MODULE_NOT_FOUND;
    if (!it->second->start()) return Utils::ErrorCode::MODULE_START_FAILED;
    return Utils::ErrorCode::Ok;
}

Utils::ErrorCode ModuleManager::stopModule(const std::string& name) {
    auto it = m_modules.find(name);
    if (it == m_modules.end()) return Utils::ErrorCode::MODULE_NOT_FOUND;
    it->second->stop();
    return Utils::ErrorCode::Ok;
}

Utils::ErrorCode ModuleManager::unloadModule(const std::string& name) {
    auto it = m_modules.find(name);
    if (it == m_modules.end()) return Utils::ErrorCode::MODULE_NOT_FOUND;
    it->second->unload();
    m_modules.erase(it);
    auto hIt = m_handles.find(name);
    if (hIt != m_handles.end()) {
#ifdef _WIN32
        FreeLibrary((HMODULE)hIt->second);
#else
        dlclose(hIt->second);
#endif
        m_handles.erase(hIt);
    }
    return Utils::ErrorCode::Ok;
}

IModulePtr ModuleManager::getModule(const std::string& name) {
    auto it = m_modules.find(name);
    if (it == m_modules.end()) return nullptr;
    return it->second;
}

std::vector<std::string> ModuleManager::getAvailableModules() const {
    return m_available;
}

}
