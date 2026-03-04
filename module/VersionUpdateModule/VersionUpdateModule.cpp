#include "VersionUpdateModule.h"
#include <iostream>
#include <chrono>

namespace Module {

VersionUpdateModule::VersionUpdateModule() {
}

VersionUpdateModule::~VersionUpdateModule() {
    stop();
}

bool VersionUpdateModule::load(const Module::ModuleConfig& config) {
    std::cout << "[VersionUpdateModule] Loading..." << std::endl;
    // In a real scenario, we might load config from the passed object
    // For now, we keep defaults or parse if needed
    return true;
}

void VersionUpdateModule::init() {
    std::cout << "[VersionUpdateModule] Initializing..." << std::endl;
    try {
        m_ctx = std::make_unique<zmq::context_t>(1);
        m_sock = std::make_unique<zmq::socket_t>(*m_ctx, zmq::socket_type::rep);
        m_sock->set(zmq::sockopt::linger, 0);
        m_sock->bind(m_bindAddress);
        std::cout << "[VersionUpdateModule] Bound to " << m_bindAddress << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "[VersionUpdateModule] Init failed: " << e.what() << std::endl;
    }
}

bool VersionUpdateModule::start() {
    std::cout << "[VersionUpdateModule] Starting..." << std::endl;
    m_running = true;
    m_thread = std::make_unique<std::thread>([this]() {
        while (m_running) {
            this->handleRequest();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    });
    return true;
}

void VersionUpdateModule::stop() {
    std::cout << "[VersionUpdateModule] Stopping..." << std::endl;
    m_running = false;
    if (m_thread && m_thread->joinable()) {
        m_thread->join();
    }
}

void VersionUpdateModule::unload() {
    std::cout << "[VersionUpdateModule] Unloading..." << std::endl;
    m_sock.reset();
    m_ctx.reset();
}

bool VersionUpdateModule::execute() {
    if (!m_running) return false;
    // N+0 Mode: Execute periodic task
    this->handleRequest();
    return true;
}

void VersionUpdateModule::handleRequest() {
    if (!m_sock) return;

    zmq::message_t request;
    try {
        // Non-blocking receive to allow loop to check m_running
        if (m_sock->recv(request, zmq::recv_flags::dontwait)) {
            std::string reqStr(static_cast<char*>(request.data()), request.size());
            std::string respStr = processRequest(reqStr);
            
            zmq::message_t response(respStr.data(), respStr.size());
            m_sock->send(response, zmq::send_flags::none);
        }
    } catch (const zmq::error_t& e) {
        if (e.num() != EAGAIN) {
            std::cerr << "[VersionUpdateModule] ZMQ Error: " << e.what() << std::endl;
        }
    }
}

std::string VersionUpdateModule::processRequest(const std::string& reqStr) {
    sonic_json::Document doc;
    doc.Parse(reqStr);

    sonic_json::Document resp;
    auto& alloc = resp.GetAllocator();
    resp.SetObject();

    if (doc.HasParseError()) {
        resp.AddMember("success", sonic_json::Node(false), alloc);
        resp.AddMember("error", sonic_json::Node("Parse error", alloc), alloc);
    } else {
        std::string cmd;
        if (doc.HasMember("command") && doc["command"].IsString()) {
            cmd = doc["command"].GetString();
        }

        if (cmd == "get_version") {
            resp.AddMember("success", sonic_json::Node(true), alloc);
            std::lock_guard<std::mutex> lock(m_mutex);
            resp.AddMember("version", sonic_json::Node(m_version, alloc), alloc);
        } else if (cmd == "check_update") {
            resp.AddMember("success", sonic_json::Node(true), alloc);
            resp.AddMember("has_update", sonic_json::Node(false), alloc); // Mock response
        } else {
            resp.AddMember("success", sonic_json::Node(false), alloc);
            resp.AddMember("error", sonic_json::Node("Unknown command", alloc), alloc);
        }
    }

    sonic_json::WriteBuffer buffer;
    resp.Serialize(buffer);
    return buffer.ToString();
}

} // namespace Module
