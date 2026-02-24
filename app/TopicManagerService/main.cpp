#include "pubsub/TopicInfo.h"
#include "pubsub/PublishMode.h"
#include "baseutil/Logger.h"
#include <map>
#include <vector>
#include <mutex>
#include <string>
#include <sstream>
#include <iostream>

#include "zmq.hpp"

struct TopicRecord {
    Utils::TopicInfo info;
};

class PortBitmap {
public:
    PortBitmap(uint16_t start, uint16_t end) : m_start(start), m_end(end) {
        m_bits.resize(end - start + 1, false);
    }
    uint16_t allocate() {
        for (size_t i = 0; i < m_bits.size(); ++i) {
            if (!m_bits[i]) { m_bits[i] = true; return m_start + static_cast<uint16_t>(i); }
        }
        return 0;
    }
    void release(uint16_t port) {
        if (port < m_start || port > m_end) return;
        m_bits[port - m_start] = false;
    }
private:
    uint16_t m_start, m_end;
    std::vector<bool> m_bits;
};

int main() {
    Utils::Logger::init("", Utils::LogLevel::INFO);
    zmq::context_t ctx(1);
    zmq::socket_t rep(ctx, zmq::socket_type::rep);
    rep.bind("tcp://*:15555");

    std::map<std::string, TopicRecord> table;
    PortBitmap ports(5555, 5655);
    std::mutex mtx;

    while (true) {
        zmq::message_t req;
        rep.recv(req, zmq::recv_flags::none);
        std::string msg(static_cast<const char*>(req.data()), req.size());

        std::string type, topic, modeStr, owner;
        {
            std::istringstream iss(msg);
            iss >> type >> topic >> modeStr >> owner;
        }

        std::string reply;
        std::lock_guard<std::mutex> lock(mtx);
        if (type == "REGISTER") {
            auto it = table.find(topic);
            if (it != table.end()) {
                reply = "ERROR TOPIC_CONFLICT";
            } else {
                uint16_t port = ports.allocate();
                if (port == 0) {
                    reply = "ERROR PORT_EXHAUSTED";
                } else {
                    Utils::TopicInfo info;
                    info.mode = Utils::PublishMode::ZmqTcp;
                    info.address = "tcp://*:" + std::to_string(port);
                    info.owner = owner;
                    info.port = port;
                    table[topic] = TopicRecord{info};
                    reply = "OK tcp://localhost:" + std::to_string(port);
                }
            }
        } else if (type == "QUERY") {
            auto it = table.find(topic);
            if (it == table.end()) {
                reply = "ERROR NOT_FOUND";
            } else {
                reply = "OK tcp://localhost:" + std::to_string(it->second.info.port);
            }
        } else if (type == "UNREGISTER") {
            auto it = table.find(topic);
            if (it != table.end()) {
                ports.release(it->second.info.port);
                table.erase(it);
                reply = "OK";
            } else {
                reply = "ERROR NOT_FOUND";
            }
        } else {
            reply = "ERROR BAD_REQUEST";
        }

        zmq::message_t resp(reply.data(), reply.size());
        rep.send(resp, zmq::send_flags::none);
    }

    return 0;
}
