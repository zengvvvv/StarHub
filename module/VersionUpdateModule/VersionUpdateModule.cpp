#include "VersionUpdateModule.h"
#include "baseutil/Logger.h"
#include "sonic/sonic.h"
#include <cstdlib>
#include <array>
#include <cstdio>
#include <iostream>

namespace Module {

bool VersionUpdateModule::load(const ModuleConfig& config) {
    m_name = config.name;
    
    try {
        m_ctx = std::make_unique<zmq::context_t>(1);
        m_sock = std::make_unique<zmq::socket_t>(*m_ctx, zmq::socket_type::rep);
        m_sock->bind(m_bindAddress);
        Utils::Logger::log(Utils::LogLevel::INFO, "VersionUpdateModule bound to " + m_bindAddress);
    } catch (const std::exception& e) {
        Utils::Logger::log(Utils::LogLevel::ERROR, "VersionUpdateModule init failed: " + std::string(e.what()));
        return false;
    }
    return true;
}

void VersionUpdateModule::init() {
}

bool VersionUpdateModule::start() {
    return true;
}

void VersionUpdateModule::stop() {
    if (m_sock) m_sock->close();
    if (m_ctx) m_ctx->close();
}

void VersionUpdateModule::unload() {
    stop();
}

bool VersionUpdateModule::execute() {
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
    } catch (...) {
    }
    return true;
}

std::string VersionUpdateModule::handleRequest(const std::string& reqStr) {
    sonic_json::Document reqDoc;
    reqDoc.Parse(reqStr);
    
    sonic_json::Document respDoc;
    auto& alloc = respDoc.GetAllocator();
    respDoc.SetObject();
    
    if (reqDoc.HasParseError()) {
        respDoc.AddMember("error", "Invalid JSON", alloc);
        sonic_json::WriteBuffer buffer;
        sonic_json::Writer<sonic_json::WriteBuffer> writer(buffer);
        respDoc.Serialize(writer);
        return buffer.ToString();
    }
    
    std::string type;
    if (reqDoc.HasMember("type") && reqDoc["type"].IsString()) {
        type = reqDoc["type"].GetString();
    }
    
    if (type == "SSH_EXEC") {
        if (reqDoc.HasMember("ip") && reqDoc["ip"].IsString() && 
            reqDoc.HasMember("cmd") && reqDoc["cmd"].IsString()) {
            std::string ip = reqDoc["ip"].GetString();
            std::string cmd = reqDoc["cmd"].GetString();
            std::string output;
            int ret = sshExec(ip, cmd, output);
            respDoc.AddMember("ret", ret, alloc);
            respDoc.AddMember("output", output, alloc);
        } else {
             respDoc.AddMember("error", "Missing or invalid ip/cmd", alloc);
        }
    } else if (type == "SCP_SEND") {
        if (reqDoc.HasMember("ip") && reqDoc["ip"].IsString() && 
            reqDoc.HasMember("local") && reqDoc["local"].IsString() && 
            reqDoc.HasMember("remote") && reqDoc["remote"].IsString()) {
            std::string ip = reqDoc["ip"].GetString();
            std::string local = reqDoc["local"].GetString();
            std::string remote = reqDoc["remote"].GetString();
            int ret = scpSend(ip, local, remote);
            respDoc.AddMember("ret", ret, alloc);
        } else {
            respDoc.AddMember("error", "Missing or invalid ip/local/remote", alloc);
        }
    } else if (type == "UPDATE") {
        if (reqDoc.HasMember("version_url") && reqDoc["version_url"].IsString()) {
             // Mock update logic
             respDoc.AddMember("status", "started", alloc);
             // In real world, we would trigger a thread to download and update
        } else {
             respDoc.AddMember("error", "Missing version_url", alloc);
        }
    } else {
        respDoc.AddMember("error", "Unknown type", alloc);
    }
    
    sonic_json::WriteBuffer buffer;
    sonic_json::Writer<sonic_json::WriteBuffer> writer(buffer);
    respDoc.Serialize(writer);
    return buffer.ToString();
}

int VersionUpdateModule::sshExec(const std::string& ip, const std::string& cmd, std::string& output) {
    // Fallback to key-based auth or assume sshpass is handled if password provided (not implemented here for simplicity)
    // We use "ssh -o BatchMode=yes -o StrictHostKeyChecking=no user@ip cmd"
    // Assuming 'root' user for embedded context or configurable
    std::string user = "root"; 
    std::string fullCmd = "ssh -o BatchMode=yes -o StrictHostKeyChecking=no " + user + "@" + ip + " \"" + cmd + "\" 2>&1";
    
    FILE* pipe = popen(fullCmd.c_str(), "r");
    if (!pipe) return -1;
    
    char buffer[128];
    while (fgets(buffer, 128, pipe) != NULL) {
        output += buffer;
    }
    return pclose(pipe);
}

int VersionUpdateModule::scpSend(const std::string& ip, const std::string& localPath, const std::string& remotePath) {
    std::string user = "root";
    std::string fullCmd = "scp -o BatchMode=yes -o StrictHostKeyChecking=no " + localPath + " " + user + "@" + ip + ":" + remotePath;
    int ret = system(fullCmd.c_str());
    return ret;
}

}
