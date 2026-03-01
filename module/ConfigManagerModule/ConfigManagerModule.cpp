#include "ConfigManagerModule.h"
#include "baseutil/Logger.h"
#include <fstream>
#include <sstream>

namespace Module {

bool ConfigManagerModule::load(const Module::ModuleConfig& config) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_configPath = "config/app_config.json";
    loadConfigFromFile();
    return true;
}

void ConfigManagerModule::init() {
    try {
        m_ctx = std::make_unique<zmq::context_t>(1);
        m_sock = std::make_unique<zmq::socket_t>(*m_ctx, zmq::socket_type::rep);
        m_sock->set(zmq::sockopt::linger, 0);
        m_sock->bind(m_bindAddress);
        Utils::Logger::log(Utils::LogLevel::INFO, "ConfigManager bound to " + m_bindAddress);
    } catch (const std::exception& e) {
        Utils::Logger::log(Utils::LogLevel::ERROR, "ConfigManager init failed: " + std::string(e.what()));
    }
}

bool ConfigManagerModule::start() {
    m_running = true;
    m_thread = std::make_unique<std::thread>([this]() {
        while (m_running) {
            execute();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    });
    return true;
}

void ConfigManagerModule::stop() {
    m_running = false;
    if (m_thread && m_thread->joinable()) {
        m_thread->join();
    }
    if (m_sock) m_sock->close();
    if (m_ctx) m_ctx->close();
}

void ConfigManagerModule::unload() { stop(); }

bool ConfigManagerModule::execute() {
    if (!m_sock) return false;
    zmq::message_t msg;
    try {
        m_sock->set(zmq::sockopt::rcvtimeo, 10);
        auto res = m_sock->recv(msg, zmq::recv_flags::none);
        if (res) {
            std::string reqStr(static_cast<const char*>(msg.data()), msg.size());
            std::string respStr = handleRequest(reqStr);
            zmq::message_t resp(respStr.data(), respStr.size());
            m_sock->send(resp, zmq::send_flags::none);
        }
    } catch (...) {}
    return true;
}

void ConfigManagerModule::loadConfigFromFile() {
    std::ifstream ifs(m_configPath);
    if (!ifs.is_open()) {
        m_doc.SetObject();
        return;
    }
    std::stringstream buffer;
    buffer << ifs.rdbuf();
    m_doc.Parse(buffer.str());
    if (m_doc.HasParseError()) {
        m_doc.SetObject();
    }
}

bool ConfigManagerModule::saveConfigToFile() {
    std::ofstream ofs(m_configPath);
    if (!ofs.is_open()) return false;
    
    sonic_json::WriteBuffer buffer;
    m_doc.Serialize(buffer);
    ofs << buffer.ToString();
    return true;
}

std::string ConfigManagerModule::handleRequest(const std::string& reqStr) {
    sonic_json::Document reqDoc;
    reqDoc.Parse(reqStr);
    
    sonic_json::Document respDoc;
    auto& alloc = respDoc.GetAllocator();
    respDoc.SetObject();
    
    if (reqDoc.HasParseError()) {
        respDoc.AddMember("success", sonic_json::Node(false), alloc);
        respDoc.AddMember("error", sonic_json::Node("Invalid JSON", alloc), alloc);
    } else {
        std::string type;
        if (reqDoc.HasMember("type") && reqDoc["type"].IsString()) {
            type = reqDoc["type"].GetString();
        }
        
        std::lock_guard<std::mutex> lock(m_mutex);
        
        if (type == "GET") {
            if (reqDoc.HasMember("section") && reqDoc.HasMember("key")) {
                std::string sec = reqDoc["section"].GetString();
                std::string key = reqDoc["key"].GetString();
                if (m_doc.HasMember(sec) && m_doc[sec].HasMember(key)) {
                    respDoc.AddMember("success", sonic_json::Node(true), alloc);
                    sonic_json::Node& val = m_doc[sec][key];
                    sonic_json::Node valCopy;
                    valCopy.CopyFrom(val, alloc);
                    respDoc.AddMember("value", std::move(valCopy), alloc);
                } else {
                    respDoc.AddMember("success", sonic_json::Node(false), alloc);
                    respDoc.AddMember("error", sonic_json::Node("Key not found", alloc), alloc);
                }
            } else {
                respDoc.AddMember("success", sonic_json::Node(false), alloc);
                respDoc.AddMember("error", sonic_json::Node("Missing section/key", alloc), alloc);
            }
        } else if (type == "SET") {
             if (reqDoc.HasMember("section") && reqDoc.HasMember("key") && reqDoc.HasMember("value")) {
                std::string sec = reqDoc["section"].GetString();
                std::string key = reqDoc["key"].GetString();
                
                if (!m_doc.HasMember(sec)) {
                    m_doc.AddMember(sonic_json::StringView(sec), sonic_json::Node(sonic_json::kObject), m_doc.GetAllocator());
                }
                
                if (m_doc[sec].HasMember(key)) {
                    m_doc[sec].RemoveMember(key);
                }
                
                sonic_json::Node val;
                val.CopyFrom(reqDoc["value"], m_doc.GetAllocator());
                m_doc[sec].AddMember(sonic_json::StringView(key), std::move(val), m_doc.GetAllocator());
                
                saveConfigToFile();
                respDoc.AddMember("success", sonic_json::Node(true), alloc);
             } else {
                respDoc.AddMember("success", sonic_json::Node(false), alloc);
                respDoc.AddMember("error", sonic_json::Node("Missing params", alloc), alloc);
             }
        } else {
            respDoc.AddMember("success", sonic_json::Node(false), alloc);
            respDoc.AddMember("error", sonic_json::Node("Unknown type", alloc), alloc);
        }
    }
    
    sonic_json::WriteBuffer buffer;
    respDoc.Serialize(buffer);
    return buffer.ToString();
}

}
