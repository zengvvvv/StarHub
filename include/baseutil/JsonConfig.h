#pragma once
#include <string>
#include <vector>
#include <mutex>
#include <functional>
#include <atomic>
#include <thread>
#include "sonic/sonic.h"

namespace Utils {

struct ModuleEntry { std::string name; int priority; };
struct ProcessEntry { std::string name; std::vector<ModuleEntry> modules; };

// Separate configuration data holding from loading/parsing logic if needed,
// but for now, we'll keep simple structure in JsonConfig and add generic access.
// Or better, create a new ConfigManager to handle generic config, and keep JsonConfig for specific structure?
// User asked to separate Json operation and Config encapsulation.
// Let's make JsonConfig a wrapper around sonic document with thread safety, 
// and provide a high-level Config interface.

// Actually, existing JsonConfig is specific to modules/processes. 
// We should refactor it to be a generic config provider.

class JsonConfig {
public:
    static JsonConfig& instance();

    // Load config from file
    bool load(const std::string& path);

    // Specific accessors (to be deprecated or kept as helpers)
    std::string serviceAddress() const;
    const std::vector<ModuleEntry>& modules(const std::string& processName = "") const;
    const std::vector<ProcessEntry>& processes() const;

    // Generic accessor
    // format: moduleName, key, defaultValue
    // We can use a path like "topic_manager.bind_address"
    std::string getString(const std::string& section, const std::string& key, const std::string& defaultValue = "") const;
    int getInt(const std::string& section, const std::string& key, int defaultValue = 0) const;
    double getDouble(const std::string& section, const std::string& key, double defaultValue = 0.0) const;
    bool getBool(const std::string& section, const std::string& key, bool defaultValue = false) const;
    std::vector<std::string> getArray(const std::string& section, const std::string& key) const;

    void setOnReload(std::function<void()> cb);
    void startWatch(int intervalMs);
    void stopWatch();

private:
    JsonConfig() = default;
    ~JsonConfig();
    JsonConfig(const JsonConfig&) = delete;
    JsonConfig& operator=(const JsonConfig&) = delete;

    void reloadIfChanged();
    bool parseJson(const std::string& js);
    unsigned long long getMtime(const std::string& path);

    mutable std::mutex m_mutex;
    std::string m_path;
    unsigned long long m_mtime{0};
    
    // Parsed data cache
    std::string m_service;
    std::vector<ModuleEntry> m_modules;
    std::vector<ProcessEntry> m_processes;
    
    // Store raw sonic document or a thread-safe copy of map?
    // Sonic document is not thread safe for read/write but we lock m_mutex.
    // However, keeping sonic node is tricky if we re-parse.
    // Let's store a deep copy of config map for generic access or just re-parse to map?
    // Storing sonic::Document is fine as long as we protect access.
    // But sonic document memory management is bound to allocator.
    // Let's use a simple std::map<string, sonic_json::Node*> or just keep the document.
    // Since we need to support reload, we can swap document.
    
    // To implement "section" -> "key", we can assume root keys are sections.
    // We will parse into a custom map for fast access or just use document traversal under lock.
    // For simplicity and safety, let's use document traversal under lock.
    // But we need to keep the document string buffer alive or copy data. 
    // Sonic requires buffer.
    
    std::string m_jsonContent; // Keep the buffer
    sonic_json::Document m_doc; // The document

    std::function<void()> m_cb;
    std::atomic<bool> m_run{false};
    std::thread m_th;
};

}
