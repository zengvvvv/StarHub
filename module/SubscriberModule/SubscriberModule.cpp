#include "modulecore/IModule.h"
#include "baseutil/Logger.h"
#include "pubsub/PubSub.h"
#include <iostream>
using namespace Module;
using namespace Utils;

class SubscriberModuleImpl : public IModule {
public:
    bool load(const ModuleConfig& config) override {
        m_name = config.name.empty() ? "SubscriberModule" : config.name;
        return true;
    }
    void init() override {
        Logger::init("", LogLevel::DEBUG);
    }
    bool start() override {
        auto& ps = PubSub::instance();
        m_id1 = ps.subscribe("telemetry.time", m_name, [](const std::string& t, std::shared_ptr<IData> d){
            std::cout << "[Subscriber] " << t << ":" << d->toString() << std::endl;
        });
        m_id2 = ps.subscribe("device.status", m_name, [](const std::string& t, std::shared_ptr<IData> d){
            std::cout << "[Subscriber] " << t << ":" << d->toString() << std::endl;
        });
        return true;
    }
    void stop() override {
        auto& ps = PubSub::instance();
        ps.unsubscribe(m_id1, "telemetry.time");
        ps.unsubscribe(m_id2, "device.status");
    }
    void unload() override {}
private:
    std::string m_name;
    int64_t m_id1{0};
    int64_t m_id2{0};
};

extern "C" __declspec(dllexport) IModule* CreateModule() {
    return new SubscriberModuleImpl();
}
