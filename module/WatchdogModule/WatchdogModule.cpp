#include "WatchdogModule.h"
#include <iostream>
#include <fstream>
#include <unistd.h>
#include <sys/wait.h>
#include <chrono>
#include <limits.h>
#include <vector>

WatchdogModule::WatchdogModule() {}
WatchdogModule::~WatchdogModule() { stop(); }

bool WatchdogModule::load(const Module::ModuleConfig& config) {
    return true;
}

void WatchdogModule::init() {
    // Initialization
}

void WatchdogModule::unload() {
    stop();
}

bool WatchdogModule::start() {
    m_running = true;
    return true;
}

void WatchdogModule::stop() {
    m_running = false;
    // Optionally kill children here?
}

bool WatchdogModule::execute() {
    if (!m_running) return false;
    
    ensureConfigLoaded();
    checkProcesses();
    return true;
}

std::string WatchdogModule::getExecutablePath() {
    char result[PATH_MAX];
    ssize_t count = readlink("/proc/self/exe", result, PATH_MAX);
    if (count != -1) {
        std::string path(result, count);
        return path.substr(0, path.find_last_of("/"));
    }
    return ".";
}

void WatchdogModule::ensureConfigLoaded() {
    if (m_configLoaded) return;

    std::string exeDir = getExecutablePath();
    
    // 1. Read HardwareID
    m_hwID = "DEFAULT";
    std::string sysInfoPath = exeDir + "/../../conf/system.info";
    std::ifstream sysInfo(sysInfoPath);
    if (sysInfo.is_open()) {
        std::string line;
        while (std::getline(sysInfo, line)) {
            if (line.find("HardwareID=") == 0) {
                m_hwID = line.substr(11);
                if (!m_hwID.empty() && m_hwID.back() == '\r') m_hwID.pop_back();
                break;
            }
        }
    }

    // 2. Load Config
    std::string procConfigPath = exeDir + "/../../conf/processes.json";
    if (m_json.load(procConfigPath)) {
        m_configLoaded = true;
        
        // Initial Launch
        m_json.traverseArray("processes", [&](const Utils::JsonNode& node) {
            std::string name = node.getString("name");
            std::string executable = node.getString("executable");
            
            bool hwMatch = false;
            node.traverseArray("hardware_id", [&](const Utils::JsonNode& hnode) {
                std::string id = hnode.getString(""); 
                if (id == "ALL" || id == m_hwID) {
                    hwMatch = true;
                }
            });

            if (hwMatch) {
                std::lock_guard<std::mutex> lock(m_mutex);
                startProcess(name, executable, node);
            }
        });
    }
}

void WatchdogModule::startProcess(const std::string& name, const std::string& executable, const Utils::JsonNode& node) {
    if (m_pids.find(name) != m_pids.end()) return;
    
    std::cout << "[Watchdog] Starting process: " << name << std::endl;
    pid_t pid = fork();
    if (pid == 0) {
        // Child
        std::vector<std::string> argsVec;
        argsVec.push_back(executable);
        node.traverseArray("args", [&](const Utils::JsonNode& anode) {
            argsVec.push_back(anode.getString(""));
        });
        
        // Add process name for identification if needed
        argsVec.push_back("--process_name=" + name);

        std::vector<char*> args;
        for (const auto& s : argsVec) args.push_back(const_cast<char*>(s.c_str()));
        args.push_back(nullptr);
        
        std::string exeDir = getExecutablePath();
        std::string execPath = exeDir + "/" + executable;
        
        // Ensure relative paths work if executable is relative
        if (executable.find("/") != std::string::npos) {
             // executable is path
        } else {
             // executable is name in bin/
             execPath = exeDir + "/" + executable;
        }

        execv(execPath.c_str(), args.data());
        perror("execv failed");
        exit(1);
    } else if (pid > 0) {
        m_pids[name] = pid;
    }
}

void WatchdogModule::checkProcesses() {
    int status;
    // Non-blocking wait
    pid_t pid = waitpid(-1, &status, WNOHANG);
    if (pid > 0) {
        std::lock_guard<std::mutex> lock(m_mutex);
        std::string crashedName;
        for (auto it = m_pids.begin(); it != m_pids.end(); ++it) {
            if (it->second == pid) {
                crashedName = it->first;
                m_pids.erase(it);
                break;
            }
        }
        if (!crashedName.empty()) {
            std::cout << "[Watchdog] Process " << crashedName << " exited. Restarting..." << std::endl;
            if (m_configLoaded) {
                    m_json.traverseArray("processes", [&](const Utils::JsonNode& node) {
                    if (node.getString("name") == crashedName) {
                        startProcess(crashedName, node.getString("executable"), node);
                    }
                    });
            }
        }
    }
}

MODULE_EXPORT Module::IModule* create_module() {
    return new WatchdogModule();
}

MODULE_EXPORT void destroy_module(Module::IModule* module) {
    delete module;
}
