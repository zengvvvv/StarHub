#pragma once
#include <memory>
#include <string>
#include "baseutil/ErrorCode.h"

namespace Module {

struct ModuleConfig {
    std::string name;
};

class IModule {
public:
    virtual ~IModule() {}
    virtual bool load(const ModuleConfig& config) = 0;
    virtual void init() = 0;
    virtual bool start() = 0;
    virtual void stop() = 0;
    virtual void unload() = 0;
    virtual bool execute() { return true; }
};

using IModulePtr = std::shared_ptr<IModule>;
typedef IModule* (*CreateModuleFn)();
inline const char* CreateModuleSymbol() { return "CreateModule"; }

#if defined(_WIN32) || defined(_WIN64)
    #define MODULE_EXPORT extern "C" __declspec(dllexport)
#else
    #define MODULE_EXPORT extern "C" __attribute__((visibility("default")))
#endif

}
