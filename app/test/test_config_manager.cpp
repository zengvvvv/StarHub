#include <gtest/gtest.h>
#include <thread>
#include <chrono>
#include "ConfigManagerModule.h"
#include <zmq.hpp>
#include "sonic/sonic.h"

class ConfigManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        module = std::make_unique<Module::ConfigManagerModule>();
        module->init();
        module->start();
        // Give it a moment to bind
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    void TearDown() override {
        module->stop();
        module->unload();
    }

    std::unique_ptr<Module::ConfigManagerModule> module;
};

TEST_F(ConfigManagerTest, LoadConfig) {
    Module::ModuleConfig config;
    config.name = "ConfigManager";
    EXPECT_TRUE(module->load(config));
}

TEST_F(ConfigManagerTest, RequestHandling) {
    zmq::context_t ctx(1);
    zmq::socket_t sock(ctx, zmq::socket_type::req);
    sock.connect("tcp://localhost:15002");

    sonic_json::Document doc;
    auto& alloc = doc.GetAllocator();
    doc.SetObject();
    doc.AddMember("command", sonic_json::Node("get_config", alloc), alloc);
    doc.AddMember("key", sonic_json::Node("test_key", alloc), alloc);

    sonic_json::WriteBuffer buffer;
    doc.Serialize(buffer);
    std::string reqStr = buffer.ToString();

    zmq::message_t request(reqStr.data(), reqStr.size());
    sock.send(request, zmq::send_flags::none);

    zmq::message_t response;
    sock.recv(response, zmq::recv_flags::none);
    std::string respStr(static_cast<char*>(response.data()), response.size());

    sonic_json::Document respDoc;
    respDoc.Parse(respStr);
    EXPECT_FALSE(respDoc.HasParseError());
    EXPECT_TRUE(respDoc.HasMember("success"));
}
