#pragma once
#include <string>
#include <vector>
#include <functional>
#include <atomic>
#include <thread>
#include <mutex>
namespace Utils {
struct ModuleEntry { std::string name; int priority; };
class JsonConfig {
public:
    static JsonConfig& instance();
    bool load(const std::string& path);
    std::string serviceAddress() const;
    const std::vector<ModuleEntry>& modules() const;
    void setOnReload(std::function<void()> cb);
    bool reloadIfChanged();
    void startWatch(int intervalMs);
    void stopWatch();
private:
    JsonConfig() = default;
    ~JsonConfig();
    JsonConfig(const JsonConfig&) = delete;
    JsonConfig& operator=(const JsonConfig&) = delete;
    std::string m_path;
    std::string m_service;
    std::vector<ModuleEntry> m_modules;
    std::function<void()> m_cb;
    std::atomic<bool> m_run{false};
    std::thread m_th;
    mutable std::mutex m_mutex;
    unsigned long long m_mtime{0};
    unsigned long long getMtime(const std::string& path);
    bool parseJson(const std::string& js);
};
}
