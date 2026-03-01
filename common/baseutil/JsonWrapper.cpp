#include "baseutil/JsonWrapper.h"
#include "sonic/sonic.h"
#include <fstream>
#include <sstream>
#include <iostream>

namespace Utils {

struct JsonWrapperImpl {
    sonic_json::Document doc;
};

// JsonNode Implementation
JsonNode::JsonNode(const void* node) : m_node(node) {}
JsonNode::~JsonNode() {}

bool JsonNode::isObject() const {
    const sonic_json::Node* n = static_cast<const sonic_json::Node*>(m_node);
    return n && n->IsObject();
}

bool JsonNode::isArray() const {
    const sonic_json::Node* n = static_cast<const sonic_json::Node*>(m_node);
    return n && n->IsArray();
}

bool JsonNode::isString() const {
    const sonic_json::Node* n = static_cast<const sonic_json::Node*>(m_node);
    return n && n->IsString();
}

bool JsonNode::isInt64() const {
    const sonic_json::Node* n = static_cast<const sonic_json::Node*>(m_node);
    return n && n->IsInt64();
}

bool JsonNode::isDouble() const {
    const sonic_json::Node* n = static_cast<const sonic_json::Node*>(m_node);
    return n && n->IsDouble();
}

bool JsonNode::isBool() const {
    const sonic_json::Node* n = static_cast<const sonic_json::Node*>(m_node);
    return n && n->IsBool();
}

std::string JsonNode::getString(const std::string& key, const std::string& defaultValue) const {
    const sonic_json::Node* n = static_cast<const sonic_json::Node*>(m_node);
    if (!n) return defaultValue;

    if (key.empty()) {
        if (n->IsString()) return n->GetString();
        return defaultValue;
    }

    if (n->IsObject()) {
        auto m = n->FindMember(key);
        if (m != n->MemberEnd() && m->value.IsString()) {
            return m->value.GetString();
        }
    }
    return defaultValue;
}

int JsonNode::getInt(const std::string& key, int defaultValue) const {
    const sonic_json::Node* n = static_cast<const sonic_json::Node*>(m_node);
    if (!n) return defaultValue;

    if (key.empty()) {
        if (n->IsInt64()) return static_cast<int>(n->GetInt64());
        return defaultValue;
    }

    if (n->IsObject()) {
        auto m = n->FindMember(key);
        if (m != n->MemberEnd() && m->value.IsInt64()) {
            return static_cast<int>(m->value.GetInt64());
        }
    }
    return defaultValue;
}

double JsonNode::getDouble(const std::string& key, double defaultValue) const {
    const sonic_json::Node* n = static_cast<const sonic_json::Node*>(m_node);
    if (!n) return defaultValue;

    if (key.empty()) {
        if (n->IsDouble()) return n->GetDouble();
        return defaultValue;
    }

    if (n->IsObject()) {
        auto m = n->FindMember(key);
        if (m != n->MemberEnd() && m->value.IsDouble()) {
            return m->value.GetDouble();
        }
    }
    return defaultValue;
}

bool JsonNode::getBool(const std::string& key, bool defaultValue) const {
    const sonic_json::Node* n = static_cast<const sonic_json::Node*>(m_node);
    if (!n) return defaultValue;

    if (key.empty()) {
        if (n->IsBool()) return n->GetBool();
        return defaultValue;
    }

    if (n->IsObject()) {
        auto m = n->FindMember(key);
        if (m != n->MemberEnd() && m->value.IsBool()) {
            return m->value.GetBool();
        }
    }
    return defaultValue;
}

void JsonNode::traverseArray(const std::string& key, std::function<void(const JsonNode&)> cb) const {
    const sonic_json::Node* n = static_cast<const sonic_json::Node*>(m_node);
    if (!n) return;

    if (key.empty()) {
        if (n->IsArray()) {
             for (size_t i = 0; i < n->Size(); ++i) {
                JsonNode child(&(*n)[i]);
                cb(child);
            }
        }
        return;
    }

    if (n->IsObject()) {
        auto m = n->FindMember(key);
        if (m != n->MemberEnd() && m->value.IsArray()) {
            const auto& arr = m->value;
            for (size_t i = 0; i < arr.Size(); ++i) {
                JsonNode child(&arr[i]);
                cb(child);
            }
        }
    }
}


// JsonWrapper Implementation
JsonWrapper::JsonWrapper() : m_impl(new JsonWrapperImpl()) {}
JsonWrapper::~JsonWrapper() {}

bool JsonWrapper::load(const std::string& path) {
    std::ifstream ifs(path);
    if (!ifs.is_open()) return false;
    std::stringstream buffer;
    buffer << ifs.rdbuf();
    std::string content = buffer.str();
    m_impl->doc.Parse(content);
    return !m_impl->doc.HasParseError();
}

std::string JsonWrapper::getString(const std::string& key, const std::string& defaultValue) const {
    if (m_impl->doc.HasMember(key) && m_impl->doc[key].IsString()) {
        return m_impl->doc[key].GetString();
    }
    return defaultValue;
}

int JsonWrapper::getInt(const std::string& key, int defaultValue) const {
    if (m_impl->doc.HasMember(key) && m_impl->doc[key].IsInt64()) {
        return static_cast<int>(m_impl->doc[key].GetInt64());
    }
    return defaultValue;
}

double JsonWrapper::getDouble(const std::string& key, double defaultValue) const {
    if (m_impl->doc.HasMember(key) && m_impl->doc[key].IsDouble()) {
        return m_impl->doc[key].GetDouble();
    }
    return defaultValue;
}

bool JsonWrapper::getBool(const std::string& key, bool defaultValue) const {
    if (m_impl->doc.HasMember(key) && m_impl->doc[key].IsBool()) {
        return m_impl->doc[key].GetBool();
    }
    return defaultValue;
}

std::string JsonWrapper::getString(const std::string& section, const std::string& key, const std::string& defaultValue) const {
    if (m_impl->doc.HasMember(section) && m_impl->doc[section].IsObject()) {
        const auto& sec = m_impl->doc[section];
        if (sec.HasMember(key) && sec[key].IsString()) {
            return sec[key].GetString();
        }
    }
    return defaultValue;
}

int JsonWrapper::getInt(const std::string& section, const std::string& key, int defaultValue) const {
    if (m_impl->doc.HasMember(section) && m_impl->doc[section].IsObject()) {
        const auto& sec = m_impl->doc[section];
        if (sec.HasMember(key) && sec[key].IsInt64()) {
            return static_cast<int>(sec[key].GetInt64());
        }
    }
    return defaultValue;
}

double JsonWrapper::getDouble(const std::string& section, const std::string& key, double defaultValue) const {
    if (m_impl->doc.HasMember(section) && m_impl->doc[section].IsObject()) {
        const auto& sec = m_impl->doc[section];
        if (sec.HasMember(key) && sec[key].IsDouble()) {
            return sec[key].GetDouble();
        }
    }
    return defaultValue;
}

bool JsonWrapper::getBool(const std::string& section, const std::string& key, bool defaultValue) const {
    if (m_impl->doc.HasMember(section) && m_impl->doc[section].IsObject()) {
        const auto& sec = m_impl->doc[section];
        if (sec.HasMember(key) && sec[key].IsBool()) {
            return sec[key].GetBool();
        }
    }
    return defaultValue;
}

std::vector<std::string> JsonWrapper::getArray(const std::string& section, const std::string& key, const std::vector<std::string>& defaultValue) const {
    if (m_impl->doc.HasMember(section) && m_impl->doc[section].IsObject()) {
        const auto& sec = m_impl->doc[section];
        if (sec.HasMember(key) && sec[key].IsArray()) {
            std::vector<std::string> result;
            const auto& arr = sec[key];
            for (size_t i = 0; i < arr.Size(); ++i) {
                if (arr[i].IsString()) {
                    result.push_back(arr[i].GetString());
                }
            }
            return result;
        }
    }
    return defaultValue;
}

void JsonWrapper::traverseArray(const std::string& key, ArrayCallback cb) const {
    auto m = m_impl->doc.FindMember(key);
    if (m != m_impl->doc.MemberEnd() && m->value.IsArray()) {
        const auto& arr = m->value;
        for (size_t i = 0; i < arr.Size(); ++i) {
            JsonNode node(&arr[i]);
            cb(node);
        }
    }
}

void JsonWrapper::traverseArray(const std::string& section, const std::string& key, ArrayCallback cb) const {
    auto s = m_impl->doc.FindMember(section);
    if (s != m_impl->doc.MemberEnd() && s->value.IsObject()) {
        auto m = s->value.FindMember(key);
        if (m != s->value.MemberEnd() && m->value.IsArray()) {
            const auto& arr = m->value;
            for (size_t i = 0; i < arr.Size(); ++i) {
                JsonNode node(&arr[i]);
                cb(node);
            }
        }
    }
}

}
