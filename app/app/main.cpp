#include "baseutil/Logger.h"
#include "pubsub/PubSub.h"
#include "IData.h"
#include "modulecore/ModuleManager.h"
#include "pubsub/TopicManagerClient.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include "baseutil/JsonConfig.h"
#include "sonic/sonic.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <atomic>

using namespace Utils;

class TextData : public IData {
public:
    explicit TextData(std::string v) : m_v(std::move(v)) {}
    std::string toString() const override { return m_v; }
private:
    std::string m_v;
};

int main() {
    Logger::init("", LogLevel::DEBUG);
    auto& mm = Module::ModuleManager::instance();
    TopicManagerClient& tmc = TopicManagerClient::instance();
    Utils::JsonConfig::instance().load("quick/modules.json");
    tmc.setServiceAddress(Utils::JsonConfig::instance().serviceAddress());
    Utils::JsonConfig::instance().startWatch(500);
    std::vector<std::pair<std::string,int> > plan;
    for (auto& me : Utils::JsonConfig::instance().modules()) plan.push_back(std::make_pair(me.name, me.priority));
    if (plan.empty()) {
        mm.scanModules("build/bin/modules");
        auto avail = mm.getAvailableModules();
        for (size_t i=0;i<avail.size();++i) plan.push_back(std::make_pair(avail[i], 2));
    }
    std::sort(plan.begin(), plan.end(), [](const std::pair<std::string,int>& a, const std::pair<std::string,int>& b){
        return a.second < b.second;
    });
    bool okLoad = true;
    int currentPriority = -1;
    for (size_t i=0;i<plan.size();++i) {
        if (plan[i].second != currentPriority) {
            currentPriority = plan[i].second;
        }
        Module::ModuleConfig c; c.name = plan[i].first;
        auto rc = mm.loadModule(plan[i].first, c);
        std::cout << "Load " << plan[i].first << ":" << (int)rc << std::endl;
        if ((int)rc == 0) {
            auto rs = mm.startModule(plan[i].first);
            std::cout << "Start " << plan[i].first << ":" << (int)rs << std::endl;
            okLoad = okLoad && ((int)rs == 0);
        } else {
            okLoad = false;
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(3000));
    for (size_t i=0;i<plan.size();++i) mm.stopModule(plan[i].first);
    for (size_t i=0;i<plan.size();++i) mm.unloadModule(plan[i].first);
    return 0;
}
