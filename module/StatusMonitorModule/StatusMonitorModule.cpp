#include "modulecore/IModule.h"
#include "baseutil/Logger.h"
#include "pubsub/PubSub.h"
#include <atomic>
#include <thread>
#include <chrono>
#include <sstream>
using namespace Module;
using namespace Utils;

class StatusMonitorModuleImpl : public IModule {
public:
    bool load(const ModuleConfig& config) override {
        m_name = config.name.empty() ? "StatusMonitorModule" : config.name;
        return true;
    }
    void init() override {
        Logger::init("", LogLevel::DEBUG);
    }
    bool start() override {
        auto& ps = PubSub::instance();
        ps.publishInit("device.status", PublishMode::ZmqInproc, m_name);
        m_run = true;
        m_th = std::thread([this]() {
            bool ok = true;
            while (m_run.load()) {
                std::ostringstream os;
                os << (ok ? "OK" : "WARN");
                PubSub::instance().publish("device.status", make(os.str()));
                ok = !ok;
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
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
    return new StatusMonitorModuleImpl();
}
