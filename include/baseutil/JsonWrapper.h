#pragma once

#include <string>
#include <vector>
#include <functional>
#include <memory>

namespace Utils {

class JsonNode {
public:
    JsonNode(const void* node);
    ~JsonNode();

    bool isObject() const;
    bool isArray() const;
    bool isString() const;
    bool isInt64() const;
    bool isDouble() const;
    bool isBool() const;

    std::string getString(const std::string& key = "", const std::string& defaultValue = "") const;
    int getInt(const std::string& key = "", int defaultValue = 0) const;
    double getDouble(const std::string& key = "", double defaultValue = 0.0) const;
    bool getBool(const std::string& key = "", bool defaultValue = false) const;

    // For traversing nested arrays in a node
    void traverseArray(const std::string& key, std::function<void(const JsonNode&)> cb) const;

private:
    const void* m_node;
};

using ArrayCallback = std::function<void(const JsonNode&)>;

struct JsonWrapperImpl;

class JsonWrapper {
public:
    JsonWrapper();
    ~JsonWrapper();

    bool load(const std::string& path);
    
    // Generic Getters
    std::string getString(const std::string& key, const std::string& defaultValue = "") const;
    int getInt(const std::string& key, int defaultValue = 0) const;
    double getDouble(const std::string& key, double defaultValue = 0.0) const;
    bool getBool(const std::string& key, bool defaultValue = false) const;
    
    // Section based Getters (module name as first level node)
    std::string getString(const std::string& section, const std::string& key, const std::string& defaultValue = "") const;
    int getInt(const std::string& section, const std::string& key, int defaultValue = 0) const;
    double getDouble(const std::string& section, const std::string& key, double defaultValue = 0.0) const;
    bool getBool(const std::string& section, const std::string& key, bool defaultValue = false) const;
    std::vector<std::string> getArray(const std::string& section, const std::string& key, const std::vector<std::string>& defaultValue = {}) const;

    // Array Traversal
    void traverseArray(const std::string& key, ArrayCallback cb) const;
    void traverseArray(const std::string& section, const std::string& key, ArrayCallback cb) const;

private:
    std::unique_ptr<JsonWrapperImpl> m_impl;
};

}
