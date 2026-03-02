#include <gtest/gtest.h>
#include "baseutil/Logger.h"
#include "baseutil/Config.h"
#include "pubsub/TopicManagerClient.h"
#include "modulecore/IModule.h"
#include "../../module/LogManagerModule/LogManagerModule.h" 
#include "../../module/TopicManagerModule/TopicManagerModule.h"
#include <thread>
#include <chrono>
#include <fstream>
#include <filesystem>
#include <memory>

class LoggerTest : public ::testing::Test {
protected:
    void SetUp() override {
        if (std::filesystem::exists("logs")) {
            std::filesystem::remove_all("logs");
        }
        
        std::ofstream ofs("config.json");
        ofs << R"({
            "TopicManager": {
                "bind_address": "tcp://*:15555",
                "start_port": 15600,
                "end_port": 15699
            },
            "LogManager": {
                "bind_address": "tcp://*:15554"
            }
        })";
        ofs.close();

        Utils::Config::instance().init("config.json");
        Utils::TopicManagerClient::instance().setServiceAddress("tcp://localhost:15555");
    }

    void TearDown() override {
        // std::filesystem::remove("config.json");
    }
};

class TestModule : public Module::IModule {
public:
    virtual ~TestModule() = default;

    virtual void init() override {
        std::string topic = "sys.log.testnode." + m_moduleName;
        auto resp = Utils::TopicManagerClient::instance().registerTopic(topic, m_moduleName, {"ipc", "tcp"});
        if (resp.success) {
             auto logger = BaseUtil::Logger::getInstance(m_moduleName);
             logger->setZmqSink(resp.endpoint, true);
             logger->info("Registered log topic: " + topic + " at " + resp.endpoint);
        } else {
             std::cerr << "Failed to register topic: " << topic << std::endl;
        }
    }
    
    virtual bool start() override { return true; }
    virtual void stop() override {}
    virtual void unload() override {}
};

TEST_F(LoggerTest, BasicLogging) {
    // 1. Start TopicManagerModule
    auto topicManager = std::make_unique<Module::TopicManagerModule>();
    Module::ModuleConfig tmConfig;
    tmConfig.name = "TopicManager";
    ASSERT_TRUE(topicManager->load(tmConfig));
    topicManager->init();
    ASSERT_TRUE(topicManager->start());

    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    // 2. Start LogManagerModule
    auto logManager = std::make_unique<Module::LogManagerModule>();
    Module::ModuleConfig lmConfig;
    lmConfig.name = "LogManager";
    ASSERT_TRUE(logManager->load(lmConfig));
    logManager->init();
    ASSERT_TRUE(logManager->start());

    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    // 3. Initialize a Test Module
    auto testModule = std::make_shared<TestModule>();
    Module::ModuleConfig testConfig;
    testConfig.name = "TestModule";
    ASSERT_TRUE(testModule->load(testConfig));
    testModule->init(); 
    ASSERT_TRUE(testModule->start());

    std::this_thread::sleep_for(std::chrono::seconds(2));

    // 4. Send logs
    auto logger = BaseUtil::Logger::getInstance("TestModule");
    
    logger->info("Hello World Info");
    logger->error("Hello World Error");
    logger->warn("Hello World Warn");
    logger->debug("Hello World Debug");

    // Wait for async log transmission
    std::this_thread::sleep_for(std::chrono::seconds(2));

    // 5. Verify log file exists
    ASSERT_TRUE(std::filesystem::exists("logs/TestModule.log"));

    std::ifstream ifs("logs/TestModule.log");
    std::string content((std::istreambuf_iterator<char>(ifs)), (std::istreambuf_iterator<char>()));
    
    EXPECT_NE(content.find("Hello World Info"), std::string::npos);
    EXPECT_NE(content.find("Hello World Error"), std::string::npos);
    EXPECT_NE(content.find("Hello World Warn"), std::string::npos);

    testModule->stop();
    logManager->stop();
    topicManager->stop();
}
