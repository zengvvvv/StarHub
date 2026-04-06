#include "ThreadPublisherModule.h"
#include "baseutil/Logger.h"
#include "pubsub/PubSub.h"
#include "datatypes/DataTypes.h"
#include <sstream>
#include <ctime>
#include <chrono>

using namespace Module;
using namespace Utils;
using namespace Utils;

bool ThreadPublisherModule::load(const ModuleConfig& config) {
    m_name = config.name.empty() ? "ThreadPublisherModule" : config.name;
    return true;
}

void ThreadPublisherModule::init() {
    Logger::init("", LogLevel::DEBUG);
}

bool ThreadPublisherModule::start() {
    auto& ps = PubSub::instance();
    ps.publishInit("telemetry.time", PublishMode::ZmqInproc, m_name);
    ps.publishInit("device.gps", PublishMode::ZmqInproc, m_name);
    m_run = true;
    m_lastExecTime = std::chrono::steady_clock::now();
    // N+0 Mode: Driven by Main Loop
    return true;
}

void ThreadPublisherModule::stop() {
    m_run = false;
    // N+0 Mode: No thread to join
}

void ThreadPublisherModule::unload() {}

bool ThreadPublisherModule::execute() {
    if (!m_run) return false;
    
    auto now = std::chrono::steady_clock::now();
    if (std::chrono::duration_cast<std::chrono::milliseconds>(now - m_lastExecTime).count() >= 300) {
        m_lastExecTime = now;
        
        std::ostringstream os1;
        auto t = std::time(nullptr);
        os1 << std::to_string((long long)t);
        PubSub::instance().publish("telemetry.time", std::make_shared<StringData>(os1.str()));
        
        double lat = 31.2304;
        double lon = 121.4737;
        std::ostringstream os2;
        os2 << "lat=" << lat << ",lon=" << lon;
        PubSub::instance().publish("device.gps", std::make_shared<StringData>(os2.str()));
    }
    return true;
}

MODULE_EXPORT IModule* create_module() {
    return new ThreadPublisherModule();
}

MODULE_EXPORT void destroy_module(IModule* module) {
    delete module;
}
