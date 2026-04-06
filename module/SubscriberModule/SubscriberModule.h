#pragma once
#include "modulecore/IModule.h"
#include <string>

namespace Module {

class SubscriberModule : public IModule {
public:
    bool load(const ModuleConfig& config) override;
    void init() override;
    bool start() override;
    void stop() override;
    void unload() override;
private:
    std::string m_name;
    int64_t m_id1{0};
    int64_t m_id2{0};
};

}

MODULE_EXPORT Module::IModule* create_module();
MODULE_EXPORT void destroy_module(Module::IModule* module);
