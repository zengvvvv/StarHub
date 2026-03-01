#pragma once
#include "IData.h"
#include "shine_serial.hpp"
#include <string>
#include <vector>

namespace Utils {

// 引入全局命名空间的序列化函数，避免被类内的宏展开生成的同名函数遮蔽
using ::shine_serial_encode_field;
using ::shine_serial_decode_field;

/**
 * @brief 通用字符串数据包装类
 * 封装单个字符串值，支持序列化
 */
class StringData : public Utils::IData {
public:
    std::string v;
    
    // 显式构造函数，避免隐式转换
    explicit StringData(const std::string& val) : v(val) {}
    
    // SHINE_SERIAL 宏会自动生成默认构造函数 StringData() {}
    // 因此这里不能再手动定义 StringData() = default;

    std::string encode() override { return shine_serial_encode(); }
    bool decode(const std::string& data) override { return shine_serial_decode(data); }
    
    SHINE_SERIAL(StringData, v)
};

/**
 * @brief 主题管理请求数据结构
 * 用于向 TopicManager 发送注册/查询请求
 */
class TopicRequest : public Utils::IData {
public:
    std::string type;   // 请求类型: "PUBLISH_INIT", "SUBSCRIBE_QUERY"
    std::string topic;  // 主题名称
    std::string owner;  // 请求发起者ID
    std::vector<std::string> prefer; // 偏好模式 (仅用于 PUBLISH_INIT)

    TopicRequest(const std::string& t, const std::string& top, const std::string& own, const std::vector<std::string>& pref)
        : type(t), topic(top), owner(own), prefer(pref) {}

    // SHINE_SERIAL 宏会自动生成默认构造函数

    std::string encode() override { return shine_serial_encode(); }
    bool decode(const std::string& data) override { return shine_serial_decode(data); }
    
    SHINE_SERIAL(TopicRequest, type, topic, owner, prefer)
};

/**
 * @brief 主题管理响应数据结构
 * 用于 TopicManager 返回注册/查询结果
 */
class TopicResponse : public Utils::IData {
public:
    bool success;       // 是否成功
    std::string endpoint; // 分配的端点地址 (如 inproc://topic_a)
    std::string error;    // 错误信息 (如果失败)

    TopicResponse(bool s, const std::string& ep, const std::string& err)
        : success(s), endpoint(ep), error(err) {}

    // SHINE_SERIAL 宏会自动生成默认构造函数

    std::string encode() override { return shine_serial_encode(); }
    bool decode(const std::string& data) override { return shine_serial_decode(data); }
    
    SHINE_SERIAL(TopicResponse, success, endpoint, error)
};

/**
 * @brief 传感器数据示例
 */
class SensorData : public Utils::IData {
public:
    int sensorId;
    double value;
    std::string timestamp;

    SensorData(int i, double v, const std::string& t) : sensorId(i), value(v), timestamp(t) {}

    // SHINE_SERIAL 宏会自动生成默认构造函数

    std::string encode() override { return shine_serial_encode(); }
    bool decode(const std::string& data) override { return shine_serial_decode(data); }

    SHINE_SERIAL(SensorData, sensorId, value, timestamp)
};

/**
 * @brief 控制命令示例
 */
class ControlCommand : public Utils::IData {
public:
    std::string command;
    std::vector<int> params;

    ControlCommand(const std::string& cmd, const std::vector<int>& p) : command(cmd), params(p) {}

    // SHINE_SERIAL 宏会自动生成默认构造函数

    std::string encode() override { return shine_serial_encode(); }
    bool decode(const std::string& data) override { return shine_serial_decode(data); }

    SHINE_SERIAL(ControlCommand, command, params)
};

}
