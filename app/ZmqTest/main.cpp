#include "baseutil/Logger.h"
#include <iostream>
#include <string>
#include "zmq.hpp"
#include <thread>
#include <chrono>

static std::string req(const std::string& payload) {
    zmq::context_t ctx(1);
    zmq::socket_t s(ctx, zmq::socket_type::req);
    s.connect("tcp://localhost:15555");
    zmq::message_t msg(payload.data(), payload.size());
    s.send(msg, zmq::send_flags::none);
    zmq::message_t resp;
    if (s.recv(resp, zmq::recv_flags::none)) {
        return std::string(static_cast<const char*>(resp.data()), resp.size());
    }
    return "";
}

int main() {
    Utils::Logger::init("", Utils::LogLevel::INFO);
    auto rep = req("REGISTER demo.zmq ZmqTcp app");
    if (rep.rfind("OK ", 0) != 0) {
        std::cerr << "register failed: " << rep << std::endl;
        return 1;
    }
    std::string connectAddr = rep.substr(3);
    zmq::context_t ctx(1);
    zmq::socket_t pub(ctx, zmq::socket_type::pub);
    std::string bindAddr = connectAddr;
    auto pos = bindAddr.find("://localhost:");
    if (pos != std::string::npos) bindAddr.replace(pos + 3, 9, "*:");
    pub.bind(bindAddr);

    zmq::socket_t sub(ctx, zmq::socket_type::sub);
    sub.connect(connectAddr);
    sub.set(zmq::sockopt::subscribe, "");

  std::this_thread::sleep_for(std::chrono::milliseconds(200));

    std::string payload = "hello_zmq";
    zmq::message_t m(payload.data(), payload.size());
    pub.send(m, zmq::send_flags::none);

    zmq::message_t recvMsg;
    sub.recv(recvMsg, zmq::recv_flags::none);
    std::cout << "ZMQ:" << std::string(static_cast<const char*>(recvMsg.data()), recvMsg.size()) << std::endl;
    return 0;
}
