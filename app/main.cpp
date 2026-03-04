#include <iostream>
#include <thread>
#include <chrono>
#include <memory>
#include "pubsub/PubSub.h"
#include "pubsub/TopicManagerClient.h"
#include "baseutil/Thread.h"
#include "baseutil/Logger.h"
#include "datatypes/DataTypes.h"

// 模拟 TopicManager 服务端 (仅用于演示，实际应为独立进程)
#include "common/pubsub/SimpleTopicManager.cpp"

using namespace Utils;

int main() {
    // 1. 启动 TopicManager 服务 (模拟)
    SimpleTopicManager tm;
    tm.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(500)); // 等待服务启动

    // 2. 初始化日志 (假设 Logger 已恢复)
    // LOG_SYSTEM_INIT("log/app.log");

    // 3. 启动 PubSub
    auto& pubsub = PubSub::instance();

    // 4. 订阅者：先启动订阅 (此时 Publisher 可能还没注册)
    std::cout << "Subscribing to 'sensor/data'..." << std::endl;
    pubsub.subscribe("sensor/data", "main", [](const std::string& topic, std::shared_ptr<IData> data) {
        std::cout << "Received on " << topic << ": " << data->toString() << std::endl;
    });

    // 5. 发布者：注册并开始发布
    std::cout << "Registering publisher 'sensor/data'..." << std::endl;
    pubsub.publishInit("sensor/data", PublishMode::ZmqTcp, "sensor_module");

    // 6. 主循环
    int count = 0;
    while (true) {
        // A. 关键步骤：驱动心跳
        // 这会检查是否需要发送心跳 (每5秒一次)
        // 发送心跳 -> TM 收到 -> TM 广播 -> Sub 收到广播 -> Sub 连接 Pub
        TopicManagerClient::instance().tick();

        // B. 模拟业务发布
        if (count % 100 == 0) { // 每 100ms * 10 = 1s 发布一次
            auto data = std::make_shared<StringData>("Hello World " + std::to_string(count));
            pubsub.publish("sensor/data", data);
            std::cout << "Published: " << data->toString() << std::endl;
        }

        // C. 线程监控 (如果 Thread 模块存在)
        // Thread::checkAllThreads();

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        count++;
    }

    return 0;
}
