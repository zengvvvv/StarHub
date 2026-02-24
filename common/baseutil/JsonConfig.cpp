#include "baseutil/JsonConfig.h"
#include "sonic/sonic.h"
#include <fstream>
#ifdef _WIN32
#include <Windows.h>
#else
#include <sys/stat.h>
#endif
namespace Utils {
JsonConfig& JsonConfig::instance() { static JsonConfig inst; return inst; }
JsonConfig::~JsonConfig() { stopWatch(); }
unsigned long long JsonConfig::getMtime(const std::string& path) {
#ifdef _WIN32
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &fad)) {
        ULARGE_INTEGER li; li.LowPart = fad.ftLastWriteTime.dwLowDateTime; li.HighPart = fad.ftLastWriteTime.dwHighDateTime; return li.QuadPart;
    }
    return 0ULL;
#else
    struct stat st; if (stat(path.c_str(), &st) == 0) return (unsigned long long)st.st_mtime; return 0ULL;
#endif
}
bool JsonConfig::parseJson(const std::string& js) {
    sonic_json::Document doc; doc.Parse(js); if (doc.HasParseError() || !doc.IsObject()) return false;
    auto m = doc.FindMember("service_address"); if (m != doc.MemberEnd() && m->value.IsString()) m_service = m->value.GetString();
    m_modules.clear();
    auto mm = doc.FindMember("modules");
    if (mm != doc.MemberEnd() && mm->value.IsArray()) {
        for (size_t i=0;i<mm->value.Size();++i) {
            auto& item = mm->value[i]; if (!item.IsObject()) continue;
            auto n = item.FindMember("name"); auto p = item.FindMember("priority");
            if (n != item.MemberEnd() && n->value.IsString()) {
                int pv = 2;
                if (p != item.MemberEnd() && p->value.IsString()) {
                    std::string s = p->value.GetString();
                    if (s == "P0") pv = 0; else if (s == "P1") pv = 1; else if (s == "P2") pv = 2; else if (s == "P3") pv = 3;
                }
                m_modules.push_back(ModuleEntry{n->value.GetString(), pv});
            }
        }
    }
    return true;
}
bool JsonConfig::load(const std::string& path) {
    std::ifstream ifs(path.c_str(), std::ios::in|std::ios::binary); if (!ifs.is_open()) return false;
    std::string js((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    std::lock_guard<std::mutex> lock(m_mutex);
    m_path = path;
    bool ok = parseJson(js);
    m_mtime = getMtime(path);
    return ok;
}
std::string JsonConfig::serviceAddress() const { std::lock_guard<std::mutex> lock(m_mutex); return m_service; }
const std::vector<ModuleEntry>& JsonConfig::modules() const { return m_modules; }
void JsonConfig::setOnReload(std::function<void()> cb) { std::lock_guard<std::mutex> lock(m_mutex); m_cb = cb; }
bool JsonConfig::reloadIfChanged() {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_path.empty()) return false;
    auto mt = getMtime(m_path); if (mt == 0 || mt == m_mtime) return false;
    std::ifstream ifs(m_path.c_str(), std::ios::in|std::ios::binary); if (!ifs.is_open()) return false;
    std::string js((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    bool ok = parseJson(js); if (ok) { m_mtime = mt; if (m_cb) m_cb(); }
    return ok;
}
void JsonConfig::startWatch(int intervalMs) {
    stopWatch();
    m_run = true;
    m_th = std::thread([this, intervalMs](){
        while (m_run.load()) {
            reloadIfChanged();
            std::this_thread::sleep_for(std::chrono::milliseconds(intervalMs));
        }
    });
}
void JsonConfig::stopWatch() {
    m_run = false;
    if (m_th.joinable()) m_th.join();
}
}
