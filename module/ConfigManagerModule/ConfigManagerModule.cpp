#include "ConfigManagerModule.h"
#include "baseutil/Logger.h"
#include <fstream>
#include <sstream>

namespace Module {

bool ConfigManagerModule::load(const ModuleConfig& config) {
    // Usually config path comes from env or args. For simplicity, use a fixed path or relative.
    m_configPath = "config/app_config.json";
    loadConfigFromFile();
    
    // Init ZMQ
    try {
        m_ctx = std::make_unique<zmq::context_t>(1);
        m_sock = std::make_unique<zmq::socket_t>(*m_ctx, zmq::socket_type::rep);
        m_sock->bind(m_bindAddress);
        Utils::Logger::log(Utils::LogLevel::INFO, "ConfigManager bound to " + m_bindAddress);
    } catch (const std::exception& e) {
        Utils::Logger::log(Utils::LogLevel::ERROR, "ConfigManager init failed: " + std::string(e.what()));
        return false;
    }
    
    return true;
}

void ConfigManagerModule::init() {
}

bool ConfigManagerModule::start() {
    return true;
}

void ConfigManagerModule::stop() {
    if (m_sock) m_sock->close();
    if (m_ctx) m_ctx->close();
}

void ConfigManagerModule::unload() {
    stop();
}

bool ConfigManagerModule::execute() {
    // Non-blocking recv to allow module loop to run
    zmq::message_t msg;
    try {
        m_sock->set(zmq::sockopt::rcvtimeo, 10); // 10ms
        auto res = m_sock->recv(msg, zmq::recv_flags::none);
        if (res) {
            std::string reqStr(static_cast<const char*>(msg.data()), msg.size());
            std::string respStr = handleRequest(reqStr);
            zmq::message_t resp(respStr.data(), respStr.size());
            m_sock->send(resp, zmq::send_flags::none);
        }
    } catch (...) {
        // ignore timeout
    }
    return true;
}

void ConfigManagerModule::loadConfigFromFile() {
    std::ifstream ifs(m_configPath);
    if (!ifs.is_open()) {
        Utils::Logger::log(Utils::LogLevel::WARN, "Config file not found, creating empty.");
        m_doc.SetObject();
        return;
    }
    std::stringstream buffer;
    buffer << ifs.rdbuf();
    m_doc.Parse(buffer.str());
    if (m_doc.HasParseError()) {
        Utils::Logger::log(Utils::LogLevel::ERROR, "Config parse error, resetting.");
        m_doc.SetObject();
    }
}

bool ConfigManagerModule::saveConfigToFile() {
    std::ofstream ofs(m_configPath);
    if (!ofs.is_open()) return false;
    
    sonic_json::WriteBuffer buffer;
    sonic_json::Writer<sonic_json::WriteBuffer> writer(buffer);
    m_doc.Serialize(writer);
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
        respDoc.AddMember("success", false, alloc);
        respDoc.AddMember("error", "Invalid JSON", alloc);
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
                    respDoc.AddMember("success", true, alloc);
                    // Copy value. Sonic-json value copy needs allocator if it's string/object
                    // For simplicity, let's assume simple types or strings for now.
                    // We need to Clone the value.
                    sonic_json::Node& val = m_doc[sec][key];
                    // Create a copy manually since Node copy might not be trivial across docs
                    // Or re-parse? Sonic allows copying nodes.
                    // Let's just serialize the value to string and re-parse into response for safety/simplicity here?
                    // Or use CopyFrom.
                    sonic_json::Node valCopy;
                    valCopy.CopyFrom(val, alloc);
                    respDoc.AddMember("value", valCopy, alloc);
                } else {
                    respDoc.AddMember("success", false, alloc);
                    respDoc.AddMember("error", "Key not found", alloc);
                }
            } else {
                respDoc.AddMember("success", false, alloc);
                respDoc.AddMember("error", "Missing section/key", alloc);
            }
        } else if (type == "SET") {
             if (reqDoc.HasMember("section") && reqDoc.HasMember("key") && reqDoc.HasMember("value")) {
                std::string sec = reqDoc["section"].GetString();
                std::string key = reqDoc["key"].GetString();
                
                if (!m_doc.HasMember(sec)) {
                    m_doc.AddMember(sonic_json::StringView(sec), sonic_json::Node(sonic_json::kObjectType), m_doc.GetAllocator());
                }
                
                // Remove old if exists
                if (m_doc[sec].HasMember(key)) {
                    m_doc[sec].RemoveMember(key);
                }
                
                sonic_json::Node val;
                val.CopyFrom(reqDoc["value"], m_doc.GetAllocator());
                m_doc[sec].AddMember(sonic_json::StringView(key), val, m_doc.GetAllocator());
                
                saveConfigToFile();
                respDoc.AddMember("success", true, alloc);
             } else {
                respDoc.AddMember("success", false, alloc);
                respDoc.AddMember("error", "Missing params", alloc);
             }
        } else {
            respDoc.AddMember("success", false, alloc);
            respDoc.AddMember("error", "Unknown type", alloc);
        }
    }
    
    sonic_json::WriteBuffer buffer;
    sonic_json::Writer<sonic_json::WriteBuffer> writer(buffer);
    respDoc.Serialize(writer);
    return buffer.ToString();
}

}
