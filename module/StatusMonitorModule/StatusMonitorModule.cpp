#include "StatusMonitorModule.h"
#include "baseutil/Logger.h"
#include "pubsub/PubSub.h"
#include "datatypes/DataTypes.h"
#include <sstream>

using namespace Module;
using namespace Utils;
using namespace Utils;

bool StatusMonitorModule::load(const ModuleConfig& config) {
    m_name = config.name.empty() ? "StatusMonitorModule" : config.name;
    return true;
}

void StatusMonitorModule::init() {
    Logger::init("", LogLevel::DEBUG);
}

bool StatusMonitorModule::start() {
    auto& ps = PubSub::instance();
    ps.publishInit("device.status", PublishMode::ZmqInproc, m_name);
    m_run = true;
    m_th = std::thread([this]() {
        bool ok = true;
        while (m_run.load()) {
            std::ostringstream os;
            os << (ok ? "OK" : "WARN");
            PubSub::instance().publish("device.status", std::make_shared<StringData>(os.str()));
            ok = !ok;
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
    });
    return true;
}

void StatusMonitorModule::stop() {
    m_run = false;
    if (m_th.joinable()) m_th.join();
}

void StatusMonitorModule::unload() {}

MODULE_EXPORT IModule* CreateModule() {
    return new StatusMonitorModule();
}
