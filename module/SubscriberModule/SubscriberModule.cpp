#include "SubscriberModule.h"
#include "baseutil/Logger.h"
#include "pubsub/PubSub.h"
#include <iostream>

using namespace Module;
using namespace Utils;

bool SubscriberModule::load(const ModuleConfig& config) {
    m_name = config.name.empty() ? "SubscriberModule" : config.name;
    return true;
}

void SubscriberModule::init() {
    Logger::init("", LogLevel::DEBUG);
}

bool SubscriberModule::start() {
    auto& ps = PubSub::instance();
    m_id1 = ps.subscribe("telemetry.time", m_name, [](const std::string& t, std::shared_ptr<IData> d){
        std::cout << "[Subscriber] " << t << ":" << d->encode() << std::endl;
    });
    m_id2 = ps.subscribe("device.status", m_name, [](const std::string& t, std::shared_ptr<IData> d){
        std::cout << "[Subscriber] " << t << ":" << d->encode() << std::endl;
    });
    return true;
}

void SubscriberModule::stop() {
    auto& ps = PubSub::instance();
    ps.unsubscribe(m_id1, "telemetry.time");
    ps.unsubscribe(m_id2, "device.status");
}

void SubscriberModule::unload() {}

MODULE_EXPORT IModule* create_module() {
    return new SubscriberModule();
}

MODULE_EXPORT void destroy_module(IModule* module) {
    delete module;
}
