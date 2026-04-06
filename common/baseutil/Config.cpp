#include "baseutil/Config.h"
#include "baseutil/Logger.h"
#include <iostream>
#include <thread>
#include <chrono>

#ifdef _WIN32
#include <Windows.h>
#else
#include <sys/stat.h>
#endif

namespace Utils {

Config& Config::instance() {
    static Config inst;
    return inst;
}

Config::Config() {}

Config::~Config() {}

bool Config::init(const std::string& path) {
    m_path = path;
    std::unique_ptr<JsonWrapper> wrapper(new JsonWrapper());
    if (!wrapper->load(path)) {
        LOGS_ERROR("Config: Failed to load config: {}", path);
        return false;
    }
    
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_jsonWrapper = std::move(wrapper);
        m_lastMtime = getMtime(path);
    }
    
    return true;
}

unsigned long long Config::getMtime(const std::string& path) {
#ifdef _WIN32
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &fad)) {
        ULARGE_INTEGER li;
        li.LowPart = fad.ftLastWriteTime.dwLowDateTime;
        li.HighPart = fad.ftLastWriteTime.dwHighDateTime;
        return li.QuadPart;
    }
    return 0ULL;
#else
    struct stat st;
    if (stat(path.c_str(), &st) == 0) return (unsigned long long)st.st_mtime;
    return 0ULL;
#endif
}

void Config::checkReload() {
    reload();
}

void Config::reload() {
    unsigned long long currentMtime = getMtime(m_path);
    if (currentMtime == 0 || currentMtime == m_lastMtime) return;

    std::unique_ptr<JsonWrapper> wrapper(new JsonWrapper());
    if (wrapper->load(m_path)) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_jsonWrapper = std::move(wrapper);
        m_lastMtime = currentMtime;
        LOGS_INFO("Config reloaded: {}", m_path);
    }
}

std::string Config::getConfig(const std::string& module, const std::string& key, const std::string& defaultValue) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_jsonWrapper) return defaultValue;
    return m_jsonWrapper->getString(module, key, defaultValue);
}

int Config::getConfig(const std::string& module, const std::string& key, int defaultValue) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_jsonWrapper) return defaultValue;
    return m_jsonWrapper->getInt(module, key, defaultValue);
}

double Config::getConfig(const std::string& module, const std::string& key, double defaultValue) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_jsonWrapper) return defaultValue;
    return m_jsonWrapper->getDouble(module, key, defaultValue);
}

bool Config::getConfig(const std::string& module, const std::string& key, bool defaultValue) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_jsonWrapper) return defaultValue;
    return m_jsonWrapper->getBool(module, key, defaultValue);
}

std::vector<std::string> Config::getConfig(const std::string& module, const std::string& key, const std::vector<std::string>& defaultValue) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_jsonWrapper) return defaultValue;
    return m_jsonWrapper->getArray(module, key, defaultValue);
}

// Helper to parse priority string to int
static int parsePriority(const std::string& p) {
    if (p == "P0") return 0;
    if (p == "P1") return 1;
    if (p == "P2") return 2;
    if (p == "P3") return 3;
    return 2; // Default
}

std::vector<ModuleEntry> Config::getModules(const std::string& processName) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<ModuleEntry> result;
    if (!m_jsonWrapper) return result;

    if (processName.empty()) {
         m_jsonWrapper->traverseArray("modules", [&](const JsonNode& item) {
            if (!item.isObject()) return;
            ModuleEntry me;
            
            std::string name = item.getString("name");
            if (!name.empty()) {
                me.name = name;
            }
            
            std::string p = item.getString("priority");
            me.priority = 2;
            if (!p.empty()) {
                me.priority = parsePriority(p);
            }
            result.push_back(me);
        });
    } else {
        bool found = false;
        m_jsonWrapper->traverseArray("processes", [&](const JsonNode& item) {
            if (found) return;
            if (item.getString("name") == processName) {
                found = true;
                item.traverseArray("modules", [&](const JsonNode& mItem) {
                    ModuleEntry me;
                    me.name = mItem.getString("name");
                    me.priority = mItem.getInt("priority", 2);
                    result.push_back(me);
                });
            }
        });
    }
    
    return result;
}

std::vector<ProcessEntry> Config::getProcesses() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<ProcessEntry> result;
    if (!m_jsonWrapper) return result;

    m_jsonWrapper->traverseArray("processes", [&](const JsonNode& item) {
        ProcessEntry pe;
        pe.name = item.getString("name");
        
        item.traverseArray("modules", [&](const JsonNode& mItem) {
            ModuleEntry me;
            me.name = mItem.getString("name");
            me.priority = mItem.getInt("priority", 2);
            pe.modules.push_back(me);
        });
        
        result.push_back(pe);
    });
    return result;
}

}
