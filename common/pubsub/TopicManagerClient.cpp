#include "pubsub/TopicManagerClient.h"
#include "baseutil/Logger.h"
#include "zmq.hpp"
#include "sonic/sonic.h"
#include <mutex>

namespace Utils {

static std::unique_ptr<zmq::context_t> g_tmCtx;
static std::unique_ptr<zmq::socket_t> g_tmSocket;
static std::mutex g_tmMutex;
static std::string g_tmAddress = "tcp://localhost:15001";

TopicManagerClient& TopicManagerClient::instance() {
    static TopicManagerClient inst;
    return inst;
}

void TopicManagerClient::setServiceAddress(const std::string& addr) {
    std::lock_guard<std::mutex> lock(g_tmMutex);
    g_tmAddress = addr;
    // Reset connection if address changes
    if (g_tmSocket) {
        g_tmSocket->close();
        g_tmSocket.reset();
    }
}

TopicManagerClient::TopicManagerClient() {
    g_tmCtx = std::make_unique<zmq::context_t>(1);
}

TopicManagerClient::~TopicManagerClient() {
    // Clean up
}

Utils::TopicResponse TopicManagerClient::registerTopic(const std::string& topic, const std::string& owner, const std::vector<std::string>& prefer) {
    std::lock_guard<std::mutex> lock(g_tmMutex);
    
    // TopicResponse constructor: success, endpoint, error
    Utils::TopicResponse response(false, "", "Unknown error");
    std::cout << "DEBUG: registerTopic " << topic << std::endl;

    try {
        if (!g_tmSocket) {
            g_tmSocket = std::make_unique<zmq::socket_t>(*g_tmCtx, zmq::socket_type::req);
            g_tmSocket->set(zmq::sockopt::rcvtimeo, 2000); // 2s timeout
            g_tmSocket->set(zmq::sockopt::sndtimeo, 2000);
            g_tmSocket->connect(g_tmAddress);
        }

        sonic_json::Document doc;
        auto& alloc = doc.GetAllocator();
        doc.SetObject();
        doc.AddMember("cmd", sonic_json::Node("register", alloc), alloc);
        doc.AddMember("topic", sonic_json::Node(topic, alloc), alloc);
        doc.AddMember("owner", sonic_json::Node(owner, alloc), alloc);
        
        sonic_json::Node preferArr(sonic_json::kArray);
        for (const auto& p : prefer) {
            preferArr.PushBack(sonic_json::Node(p, alloc), alloc);
        }
        doc.AddMember("prefer", std::move(preferArr), alloc);

        sonic_json::WriteBuffer buffer;
        doc.Serialize(buffer);
        std::string reqStr = buffer.ToString();

        zmq::message_t req(reqStr.data(), reqStr.size());
        g_tmSocket->send(req, zmq::send_flags::none);

        zmq::message_t rep;
        auto res = g_tmSocket->recv(rep, zmq::recv_flags::none);
        if (res) {
            std::string repStr(static_cast<const char*>(rep.data()), rep.size());
            sonic_json::Document respDoc;
            respDoc.Parse(repStr);
            
            if (!respDoc.HasParseError() && respDoc.HasMember("success") && respDoc["success"].GetBool()) {
                response.success = true;
                response.error = "";
                if (respDoc.HasMember("endpoint")) {
                    response.endpoint = respDoc["endpoint"].GetString();
                }
            } else {
                if (respDoc.HasMember("error")) {
                    response.error = respDoc["error"].GetString();
                }
            }
        }
    } catch (const std::exception& e) {
        response.error = e.what();
    }
    
    return response;
}

TopicDiscoveryResponse TopicManagerClient::queryTopic(const std::string& topic) {
    std::lock_guard<std::mutex> lock(g_tmMutex);
    TopicDiscoveryResponse response;
    response.success = false;
    
    try {
        if (!g_tmSocket) {
            g_tmSocket = std::make_unique<zmq::socket_t>(*g_tmCtx, zmq::socket_type::req);
            g_tmSocket->set(zmq::sockopt::rcvtimeo, 2000);
            g_tmSocket->set(zmq::sockopt::sndtimeo, 2000);
            g_tmSocket->connect(g_tmAddress);
        }

        sonic_json::Document doc;
        auto& alloc = doc.GetAllocator();
        doc.SetObject();
        doc.AddMember("cmd", sonic_json::Node("query", alloc), alloc);
        doc.AddMember("topic", sonic_json::Node(topic, alloc), alloc);

        sonic_json::WriteBuffer buffer;
        doc.Serialize(buffer);
        std::string reqStr = buffer.ToString();

        zmq::message_t req(reqStr.data(), reqStr.size());
        g_tmSocket->send(req, zmq::send_flags::none);

        zmq::message_t rep;
        auto res = g_tmSocket->recv(rep, zmq::recv_flags::none);
        if (res) {
             std::string repStr(static_cast<const char*>(rep.data()), rep.size());
             sonic_json::Document respDoc;
             respDoc.Parse(repStr);

             if (!respDoc.HasParseError() && respDoc.HasMember("success") && respDoc["success"].GetBool()) {
                 response.success = true;
                 if (respDoc.HasMember("endpoint")) {
                     std::string eps = respDoc["endpoint"].GetString();
                     // split by ;
                     size_t pos = 0;
                     while ((pos = eps.find(';')) != std::string::npos) {
                         response.endpoints.push_back(eps.substr(0, pos));
                         eps.erase(0, pos + 1);
                     }
                     if (!eps.empty()) response.endpoints.push_back(eps);
                 }
             }
        }
    } catch (...) {
    }

    return response;
}

}
