#include <gtest/gtest.h>
#include "ConfigManagerModule.h"
#include "zmq.hpp"
#include <thread>
#include <atomic>
#include <sonic/sonic.h>

class ConfigManagerTest : public ::testing::Test {
protected:
    std::shared_ptr<Module::ConfigManagerModule> module;
    std::atomic<bool> run{true};
    std::unique_ptr<std::thread> moduleThread;
    zmq::context_t ctx;
    zmq::socket_t client;

    void SetUp() override {
        module = std::make_shared<Module::ConfigManagerModule>();
        Module::ModuleConfig config;
        config.name = "ConfigManager";
        module->load(config);
        module->start();

        // Run execute in a loop thread
        moduleThread = std::make_unique<std::thread>([this]() {
            while (run) {
                module->execute();
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        });

        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        ctx = zmq::context_t(1);
        client = zmq::socket_t(ctx, zmq::socket_type::req);
        client.connect("tcp://localhost:15002");
        client.set(zmq::sockopt::rcvtimeo, 1000);
        client.set(zmq::sockopt::sndtimeo, 1000);
    }

    void TearDown() override {
        run = false;
        if (moduleThread && moduleThread->joinable()) {
            moduleThread->join();
        }
        module->stop();
        client.close();
        ctx.close();
    }

    std::string sendRequest(const std::string& reqStr) {
        zmq::message_t msg(reqStr.data(), reqStr.size());
        client.send(msg, zmq::send_flags::none);
        zmq::message_t resp;
        auto res = client.recv(resp, zmq::recv_flags::none);
        if (res) {
            return std::string(static_cast<const char*>(resp.data()), resp.size());
        }
        return "";
    }
};

TEST_F(ConfigManagerTest, TestSetGet) {
    std::string setReq = R"({"type":"SET", "section":"TestSec", "key":"myKey", "value":"myVal"})";
    std::string setResp = sendRequest(setReq);
    
    sonic_json::Document doc;
    doc.Parse(setResp);
    EXPECT_FALSE(doc.HasParseError());
    EXPECT_TRUE(doc["success"].GetBool());

    std::string getReq = R"({"type":"GET", "section":"TestSec", "key":"myKey"})";
    std::string getResp = sendRequest(getReq);
    
    doc.Parse(getResp);
    EXPECT_FALSE(doc.HasParseError());
    EXPECT_TRUE(doc["success"].GetBool());
    EXPECT_STREQ(doc["value"].GetString(), "myVal");
}

TEST_F(ConfigManagerTest, TestGetMissing) {
    std::string getReq = R"({"type":"GET", "section":"Missing", "key":"None"})";
    std::string getResp = sendRequest(getReq);
    
    sonic_json::Document doc;
    doc.Parse(getResp);
    EXPECT_FALSE(doc.HasParseError());
    EXPECT_FALSE(doc["success"].GetBool());
}

TEST_F(ConfigManagerTest, TestUpdateValue) {
    // Initial SET
    std::string setReq1 = R"({"type":"SET", "section":"TestSec", "key":"updKey", "value":123})";
    sendRequest(setReq1);
    
    // Update SET
    std::string setReq2 = R"({"type":"SET", "section":"TestSec", "key":"updKey", "value":456})";
    sendRequest(setReq2);
    
    // Verify
    std::string getReq = R"({"type":"GET", "section":"TestSec", "key":"updKey"})";
    std::string getResp = sendRequest(getReq);
    
    sonic_json::Document doc;
    doc.Parse(getResp);
    EXPECT_TRUE(doc["success"].GetBool());
    EXPECT_EQ(doc["value"].GetInt(), 456);
}
