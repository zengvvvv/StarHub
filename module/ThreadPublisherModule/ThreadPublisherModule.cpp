#include "modulecore/IModule.h"
#include "baseutil/Logger.h"
#include "pubsub/PubSub.h"
#include <atomic>
#include <thread>
#include <chrono>
#include <sstream>
#include <ctime>
using namespace Module;
using namespace Utils;

class ThreadPublisherModuleImpl : public IModule {
public:
    bool load(const ModuleConfig& config) override {
        m_name = config.name.empty() ? "ThreadPublisherModule" : config.name;
        return true;
    }
    void init() override {
        Logger::init("", LogLevel::DEBUG);
    }
    bool start() override {
        auto& ps = PubSub::instance();
        ps.publishInit("telemetry.time", PublishMode::ZmqInproc, m_name);
        ps.publishInit("device.gps", PublishMode::ZmqInproc, m_name);
        m_run = true;
        m_th = std::thread([this]() {
            while (m_run.load()) {
                std::ostringstream os1;
                auto t = std::time(nullptr);
                os1 << std::to_string((long long)t);
                PubSub::instance().publish("telemetry.time", make(os1.str()));
                double lat = 31.2304;
                double lon = 121.4737;
                std::ostringstream os2;
                os2 << "lat=" << lat << ",lon=" << lon;
                PubSub::instance().publish("device.gps", make(os2.str()));
                std::this_thread::sleep_for(std::chrono::milliseconds(300));
            }
        });
        return true;
    }
    void stop() override {
        m_run = false;
        if (m_th.joinable()) m_th.join();
    }
    void unload() override {}
private:
    std::string m_name;
    std::atomic<bool> m_run{false};
    std::thread m_th;
    static std::shared_ptr<IData> make(const std::string& s) {
        struct D : IData { std::string v; explicit D(std::string x):v(std::move(x)){} std::string toString() const override { return v; } };
        return std::make_shared<D>(s);
    }
};

extern "C" __declspec(dllexport) IModule* CreateModule() {
    return new ThreadPublisherModuleImpl();
}
