#include <gtest/gtest.h>
#include <thread>
#include <chrono>
#include "VersionUpdateModule.h"
#include <zmq.hpp>
#include "sonic/sonic.h"

class VersionUpdateTest : public ::testing::Test {
protected:
    void SetUp() override {
        module = std::make_unique<Module::VersionUpdateModule>();
        module->init();
        module->start();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    void TearDown() override {
        module->stop();
        module->unload();
    }

    std::unique_ptr<Module::VersionUpdateModule> module;
};

TEST_F(VersionUpdateTest, GetVersion) {
    zmq::context_t ctx(1);
    zmq::socket_t sock(ctx, zmq::socket_type::req);
    sock.connect("tcp://localhost:15003");

    sonic_json::Document doc;
    auto& alloc = doc.GetAllocator();
    doc.SetObject();
    doc.AddMember("command", sonic_json::Node("get_version", alloc), alloc);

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
    EXPECT_TRUE(respDoc["success"].GetBool());
    EXPECT_TRUE(respDoc.HasMember("version"));
}
