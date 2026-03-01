#pragma once

#include <string>
#include <vector>
#include <mutex>
#include <memory>
#include <atomic>
#include "baseutil/JsonWrapper.h"

namespace Utils {

struct ModuleEntry {
    std::string name;
    int priority;
};

struct ProcessEntry {
    std::string name;
    std::vector<ModuleEntry> modules;
};

class Config {
public:
    static Config& instance();

    bool init(const std::string& path);
    
    // Unified Interface
    std::string getConfig(const std::string& module, const std::string& key, const std::string& defaultValue = "") const;
    int getConfig(const std::string& module, const std::string& key, int defaultValue) const;
    double getConfig(const std::string& module, const std::string& key, double defaultValue) const;
    bool getConfig(const std::string& module, const std::string& key, bool defaultValue) const;
    std::vector<std::string> getConfig(const std::string& module, const std::string& key, const std::vector<std::string>& defaultValue) const;

    // System/Process Management Helper
    std::vector<ModuleEntry> getModules(const std::string& processName = "") const;
    std::vector<ProcessEntry> getProcesses() const;
    
    // Optimization: Manual reload check instead of thread
    void checkReload();

private:
    Config();
    ~Config();
    
    void reload();
    unsigned long long getMtime(const std::string& path);

    std::string m_path;
    std::unique_ptr<JsonWrapper> m_jsonWrapper;
    mutable std::mutex m_mutex;
    unsigned long long m_lastMtime{0};
};

}
