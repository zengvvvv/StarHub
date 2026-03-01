#include "baseutil/JsonConfig.h"
#include <fstream>
#include <iostream>

#ifdef _WIN32
#include <Windows.h>
#else
#include <sys/stat.h>
#endif

namespace Utils {

JsonConfig& JsonConfig::instance() {
    static JsonConfig inst;
    return inst;
}

JsonConfig::~JsonConfig() {
    stopWatch();
}

unsigned long long JsonConfig::getMtime(const std::string& path) {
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

bool JsonConfig::parseJson(const std::string& js) {
    // Note: We must hold lock before calling this, but this is private and called by load/reload which hold lock.
    // Wait, m_doc uses m_jsonContent, so we must update m_jsonContent first.
    
    sonic_json::Document doc;
    doc.Parse(js);
    if (doc.HasParseError() || !doc.IsObject()) return false;

    // Update internal structures for legacy accessors
    // We can do this from the temp doc before swapping
    
    // Service Address
    std::string service;
    auto m = doc.FindMember("service_address");
    if (m != doc.MemberEnd() && m->value.IsString()) service = m->value.GetString();

    // Modules
    std::vector<ModuleEntry> modules;
    auto mm = doc.FindMember("modules");
    if (mm != doc.MemberEnd() && mm->value.IsArray()) {
        for (size_t i=0; i<mm->value.Size(); ++i) {
            auto& item = mm->value[i];
            if (!item.IsObject()) continue;
            auto n = item.FindMember("name");
            auto p = item.FindMember("priority");
            if (n != item.MemberEnd() && n->value.IsString()) {
                int pv = 2;
                if (p != item.MemberEnd() && p->value.IsString()) {
                    std::string s = p->value.GetString();
                    if (s == "P0") pv = 0; else if (s == "P1") pv = 1; else if (s == "P2") pv = 2; else if (s == "P3") pv = 3;
                }
                modules.push_back(ModuleEntry{n->value.GetString(), pv});
            }
        }
    }

    // Processes
    std::vector<ProcessEntry> processes;
    auto pp = doc.FindMember("processes");
    if (pp != doc.MemberEnd() && pp->value.IsArray()) {
        for (size_t i=0; i<pp->value.Size(); ++i) {
            auto& item = pp->value[i];
            if (!item.IsObject()) continue;
            auto n = item.FindMember("name");
            if (n != item.MemberEnd() && n->value.IsString()) {
                ProcessEntry pe;
                pe.name = n->value.GetString();
                auto pmm = item.FindMember("modules");
                if (pmm != item.MemberEnd() && pmm->value.IsArray()) {
                    for (size_t j=0; j<pmm->value.Size(); ++j) {
                        auto& mitem = pmm->value[j];
                        auto mn = mitem.FindMember("name");
                        auto mp = mitem.FindMember("priority");
                        if (mn != mitem.MemberEnd() && mn->value.IsString()) {
                            int pv = 2;
                            if (mp != mitem.MemberEnd() && mp->value.IsString()) {
                                std::string s = mp->value.GetString();
                                if (s == "P0") pv = 0; else if (s == "P1") pv = 1; else if (s == "P2") pv = 2; else if (s == "P3") pv = 3;
                            }
                            pe.modules.push_back(ModuleEntry{mn->value.GetString(), pv});
                        }
                    }
                }
                processes.push_back(pe);
            }
        }
    }

    // Commit changes
    m_jsonContent = js; // Update buffer
    // Re-parse into member doc because doc uses reference to js string which was local/param
    // Now we parse from m_jsonContent which is member
    m_doc.Parse(m_jsonContent); 
    
    m_service = service;
    m_modules = modules;
    m_processes = processes;

    return true;
}

bool JsonConfig::load(const std::string& path) {
    std::ifstream ifs(path.c_str(), std::ios::in | std::ios::binary);
    if (!ifs.is_open()) return false;
    std::string js((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    
    std::lock_guard<std::mutex> lock(m_mutex);
    m_path = path;
    bool ok = parseJson(js);
    m_mtime = getMtime(path);
    return ok;
}

std::string JsonConfig::serviceAddress() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_service;
}

const std::vector<ModuleEntry>& JsonConfig::modules(const std::string& processName) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (processName.empty()) return m_modules;
    for (const auto& p : m_processes) {
        if (p.name == processName) return p.modules;
    }
    static std::vector<ModuleEntry> empty;
    return empty;
}

const std::vector<ProcessEntry>& JsonConfig::processes() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_processes;
}

// Generic Accessors
std::string JsonConfig::getString(const std::string& section, const std::string& key, const std::string& defaultValue) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_doc.HasParseError()) return defaultValue;
    
    auto s = m_doc.FindMember(section.c_str());
    if (s != m_doc.MemberEnd() && s->value.IsObject()) {
        auto k = s->value.FindMember(key.c_str());
        if (k != s->value.MemberEnd() && k->value.IsString()) {
            return k->value.GetString();
        }
    }
    return defaultValue;
}

int JsonConfig::getInt(const std::string& section, const std::string& key, int defaultValue) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_doc.HasParseError()) return defaultValue;

    auto s = m_doc.FindMember(section.c_str());
    if (s != m_doc.MemberEnd() && s->value.IsObject()) {
        auto k = s->value.FindMember(key.c_str());
        if (k != s->value.MemberEnd() && k->value.IsInt64()) {
            return static_cast<int>(k->value.GetInt64());
        }
    }
    return defaultValue;
}

double JsonConfig::getDouble(const std::string& section, const std::string& key, double defaultValue) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_doc.HasParseError()) return defaultValue;

    auto s = m_doc.FindMember(section.c_str());
    if (s != m_doc.MemberEnd() && s->value.IsObject()) {
        auto k = s->value.FindMember(key.c_str());
        if (k != s->value.MemberEnd() && k->value.IsDouble()) {
            return k->value.GetDouble();
        }
    }
    return defaultValue;
}

bool JsonConfig::getBool(const std::string& section, const std::string& key, bool defaultValue) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_doc.HasParseError()) return defaultValue;

    auto s = m_doc.FindMember(section.c_str());
    if (s != m_doc.MemberEnd() && s->value.IsObject()) {
        auto k = s->value.FindMember(key.c_str());
        if (k != s->value.MemberEnd() && k->value.IsBool()) {
            return k->value.GetBool();
        }
    }
    return defaultValue;
}

std::vector<std::string> JsonConfig::getArray(const std::string& section, const std::string& key) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<std::string> res;
    if (m_doc.HasParseError()) return res;

    auto s = m_doc.FindMember(section.c_str());
    if (s != m_doc.MemberEnd() && s->value.IsObject()) {
        auto k = s->value.FindMember(key.c_str());
        if (k != s->value.MemberEnd() && k->value.IsArray()) {
            for (size_t i = 0; i < k->value.Size(); ++i) {
                if (k->value[i].IsString()) {
                    res.push_back(k->value[i].GetString());
                }
            }
        }
    }
    return res;
}

void JsonConfig::setOnReload(std::function<void()> cb) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_cb = cb;
}

void JsonConfig::reloadIfChanged() {
    std::function<void()> cb;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_path.empty()) return;
        
        auto mt = getMtime(m_path);
        if (mt == 0 || mt == m_mtime) return;
        
        std::ifstream ifs(m_path.c_str(), std::ios::in | std::ios::binary);
        if (!ifs.is_open()) return;
        
        std::string js((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
        
        if (parseJson(js)) {
            m_mtime = mt;
            cb = m_cb;
        }
    }
    if (cb) cb();
}

void JsonConfig::startWatch(int intervalMs) {
    stopWatch();
    m_run = true;
    m_th = std::thread([this, intervalMs]() {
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
