#include <gtest/gtest.h>
#include "TopicManagerModule.h"
#include "pubsub/TopicManagerClient.h"
#include "zmq.hpp"
#include <thread>
#include <atomic>

class TopicManagerTest : public ::testing::Test {
protected:
    std::shared_ptr<Module::TopicManagerModule> module;
    std::atomic<bool> run{true};
    std::unique_ptr<std::thread> moduleThread;

    void SetUp() override {
        module = std::make_shared<Module::TopicManagerModule>();
        Module::ModuleConfig config;
        config.name = "TopicManager";
        // Ensure config singleton is clean or initialized if possible, 
        // but here we just rely on default values or mocked config if we could mock it.
        // For now, load() uses Config::instance(), we assume it returns defaults or valid values.
        module->load(config);
        module->start();
        
        // Wait for server to bind
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        
        // Setup client
        Utils::TopicManagerClient::instance().setServiceAddress("tcp://localhost:15001");
    }

    void TearDown() override {
        module->stop();
    }
};

TEST_F(TopicManagerTest, TestRegisterTopic) {
    auto resp = Utils::TopicManagerClient::instance().registerTopic("test_topic", "test_owner", {});
    EXPECT_TRUE(resp.success);
    EXPECT_FALSE(resp.endpoint.empty());
    // Endpoint should be tcp://*:15100 (first port)
    EXPECT_NE(resp.endpoint.find("15100"), std::string::npos);
}

TEST_F(TopicManagerTest, TestSubscribeQuery) {
    // First register
    Utils::TopicManagerClient::instance().registerTopic("test_topic_2", "test_owner", {});
    
    // Then query
    auto info = Utils::TopicManagerClient::instance().getTopicInfo("test_topic_2", "test_owner");
    EXPECT_EQ(info.topic, "test_topic_2");
    EXPECT_EQ(info.mode, Utils::PublishMode::ZmqTcp);
    EXPECT_FALSE(info.address.empty());
    // Address should be localhost:15101 (since 15100 used by previous test if sequence matters, or new port)
    // Actually TopicManagerModule instance is fresh per test? No, static members in Config? 
    // TopicManagerModule is a class, member variables are per instance.
    // So ports reset to 15100.
    EXPECT_NE(info.address.find("15100"), std::string::npos); 
}

TEST_F(TopicManagerTest, TestQueryNonExistent) {
    auto info = Utils::TopicManagerClient::instance().getTopicInfo("non_existent", "none");
    EXPECT_EQ(info.mode, Utils::PublishMode::Sync);
}
