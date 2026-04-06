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
    m_lastExecTime = std::chrono::steady_clock::now();
    // N+0 Mode: Driven by Main Loop
    return true;
}

void StatusMonitorModule::stop() {
    m_run = false;
    // N+0 Mode: No thread to join
}

void StatusMonitorModule::unload() {}

bool StatusMonitorModule::execute() {
    if (!m_run) return false;
    
    auto now = std::chrono::steady_clock::now();
    if (std::chrono::duration_cast<std::chrono::milliseconds>(now - m_lastExecTime).count() >= 500) {
        m_lastExecTime = now;
        
        std::ostringstream os;
        os << (m_ok ? "OK" : "WARN");
        PubSub::instance().publish("device.status", std::make_shared<StringData>(os.str()));
        m_ok = !m_ok;
    }
    return true;
}

MODULE_EXPORT IModule* create_module() {
    return new StatusMonitorModule();
}

MODULE_EXPORT void destroy_module(IModule* module) {
    delete module;
}
