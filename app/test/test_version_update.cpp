#include <gtest/gtest.h>
#include "VersionUpdateModule.h"
#include "zmq.hpp"
#include <thread>
#include <atomic>
#include <sonic/sonic.h>

class VersionUpdateTest : public ::testing::Test {
protected:
    std::shared_ptr<Module::VersionUpdateModule> module;
    std::atomic<bool> run{true};
    std::unique_ptr<std::thread> moduleThread;
    zmq::context_t ctx;
    zmq::socket_t client;

    void SetUp() override {
        module = std::make_shared<Module::VersionUpdateModule>();
        Module::ModuleConfig config;
        config.name = "VersionUpdate";
        module->load(config);
        module->start();

        moduleThread = std::make_unique<std::thread>([this]() {
            while (run) {
                module->execute();
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        });

        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        ctx = zmq::context_t(1);
        client = zmq::socket_t(ctx, zmq::socket_type::req);
        client.connect("tcp://localhost:15003");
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

TEST_F(VersionUpdateTest, TestSshExec) {
    // Basic test to see if it responds. 
    // We try to execute "echo hello" on localhost.
    // If SSH keys are not set up, it will fail (ret != 0), but the module should handle it and return JSON.
    
    std::string req = R"({"type":"SSH_EXEC", "ip":"127.0.0.1", "cmd":"echo hello"})";
    std::string resp = sendRequest(req);
    
    sonic_json::Document doc;
    doc.Parse(resp);
    EXPECT_FALSE(doc.HasParseError());
    EXPECT_TRUE(doc.HasMember("ret"));
    EXPECT_TRUE(doc.HasMember("output"));
    
    // We don't assert ret == 0 because SSH might not be configured in the test environment.
    // But if it is configured, it would be 0.
    // If ret == 0, output should contain "hello".
    if (doc["ret"].GetInt() == 0) {
        std::string out = doc["output"].GetString();
        EXPECT_NE(out.find("hello"), std::string::npos);
    }
}

TEST_F(VersionUpdateTest, TestUpdate) {
    std::string req = R"({"type":"UPDATE", "version_url":"http://test/v1.tar.gz"})";
    std::string resp = sendRequest(req);
    
    sonic_json::Document doc;
    doc.Parse(resp);
    EXPECT_FALSE(doc.HasParseError());
    EXPECT_TRUE(doc.HasMember("status"));
    EXPECT_STREQ(doc["status"].GetString(), "started");
}

TEST_F(VersionUpdateTest, TestInvalidType) {
    std::string req = R"({"type":"UNKNOWN"})";
    std::string resp = sendRequest(req);
    
    sonic_json::Document doc;
    doc.Parse(resp);
    EXPECT_FALSE(doc.HasParseError());
    EXPECT_TRUE(doc.HasMember("error"));
}
