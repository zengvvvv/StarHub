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
    m_th = std::thread([this]() {
        while (m_run.load()) {
            std::ostringstream os1;
            auto t = std::time(nullptr);
            os1 << std::to_string((long long)t);
            PubSub::instance().publish("telemetry.time", std::make_shared<StringData>(os1.str()));
            double lat = 31.2304;
            double lon = 121.4737;
            std::ostringstream os2;
            os2 << "lat=" << lat << ",lon=" << lon;
            PubSub::instance().publish("device.gps", std::make_shared<StringData>(os2.str()));
            std::this_thread::sleep_for(std::chrono::milliseconds(300));
        }
    });
    return true;
}

void ThreadPublisherModule::stop() {
    m_run = false;
    if (m_th.joinable()) m_th.join();
}

void ThreadPublisherModule::unload() {}

MODULE_EXPORT IModule* CreateModule() {
    return new ThreadPublisherModule();
}
