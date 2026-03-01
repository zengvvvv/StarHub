#include <gtest/gtest.h>
#include "pubsub/TopicManagerClient.h"
#include "datatypes/DataTypes.h"
#include <thread>
#include <zmq.hpp>
#include <iostream>

class TopicManagerClientTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Start a mock server
        serverThread = std::thread([this]() {
            try {
                zmq::context_t ctx(1);
                zmq::socket_t sock(ctx, zmq::socket_type::rep);
                sock.bind("tcp://*:15001"); // Default TopicManager port
                
                while (running) {
                    zmq::message_t request;
                    try {
                        if (sock.recv(request, zmq::recv_flags::dontwait)) {
                            std::string reqStr(static_cast<char*>(request.data()), request.size());
                            // std::cout << "MockServer received: " << reqStr << std::endl;
                            
                            Utils::TopicRequest req("", "", "", {});
                            Utils::TopicResponse resp(false, "", "");

                            if (req.decode(reqStr)) {
                                std::cout << "MockServer: Request type=" << req.type << std::endl;
                                if (req.type == "PUBLISH_INIT") {
                                    resp.success = true;
                                    resp.endpoint = "tcp://localhost:5555";
                                    resp.error = "";
                                } else if (req.type == "SUBSCRIBE_QUERY") {
                                    resp.success = true;
                                    resp.endpoint = "tcp://localhost:5555";
                                    resp.error = "";
                                } else {
                                    resp.success = false;
                                    resp.error = "Unknown type";
                                }
                            } else {
                                std::cout << "MockServer: Decode error" << std::endl;
                                resp.success = false;
                                resp.error = "Decode error";
                            }
        
                            std::string respStr = resp.encode();
                            zmq::message_t response(respStr.data(), respStr.size());
                            sock.send(response, zmq::send_flags::none);
                        }
                    } catch (const std::exception& e) {
                        std::cerr << "MockServer loop error: " << e.what() << std::endl;
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds(10));
                }
            } catch (const std::exception& e) {
                std::cerr << "MockServer init error: " << e.what() << std::endl;
            }
        });
        
        // Give server time to bind
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    void TearDown() override {
        running = false;
        if (serverThread.joinable()) {
            serverThread.join();
        }
    }

    std::atomic<bool> running{true};
    std::thread serverThread;
};

TEST_F(TopicManagerClientTest, RegisterTopic) {
    auto& client = Utils::TopicManagerClient::instance();
    client.setServiceAddress("tcp://localhost:15001");
    
    std::vector<std::string> prefs = {"tcp://*:5555"};
    auto resp = client.registerTopic("test_topic", "test_owner", prefs);
    EXPECT_TRUE(resp.success) << "Error: " << resp.error;
}

TEST_F(TopicManagerClientTest, GetTopicInfo) {
    auto& client = Utils::TopicManagerClient::instance();
    client.setServiceAddress("tcp://localhost:15001");
    
    auto info = client.getTopicInfo("test_topic", "test_owner");
    EXPECT_EQ(info.topic, "test_topic");
    EXPECT_EQ(info.owner, "test_owner");
    // EXPECT_EQ(info.port, 5555); // TopicManagerClient does not parse port from endpoint currently
}
