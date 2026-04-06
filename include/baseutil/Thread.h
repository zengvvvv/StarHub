#pragma once

#include <string>
#include <thread>
#include <atomic>
#include <mutex>
#include <functional>
#include <condition_variable>

namespace Utils {

/**
 * @brief 线程基类，具备循环计数和效率监控功能。
 * 
 * 封装了 std::thread，提供启动/停止控制。
 * 特性：
 * 1. 生命周期日志记录（启动/停止）。
 * 2. 性能与存活监控：
 *    - 采用被动式全局监控（N+0 模型）。
 *    - 主应用程序循环必须定期调用 Thread::checkAllThreads()。
 *    - 跟踪总循环计数以计算运行效率（循环/秒）并检测阻塞。
 * 3. 封装休眠功能：
 *    - 提供静态 Sleep 方法用于简单休眠。
 *    - 提供成员 sleep 方法支持可中断休眠（响应 stop()）。
 */
class Thread {
public:
    // 任务类型定义
    using Task = std::function<void()>;

    /**
     * @brief 构造函数
     * @param name 线程名称
     * @param task 可选的任务函数。如果提供，线程将运行此任务；否则需派生类重写 run()。
     * 
     * 注意：如果使用 task 参数，任务函数内部可以通过捕获 `this` 或者持有 Thread 对象的引用
     * 来调用 isRunning() 或 sleep()。
     */
    explicit Thread(const std::string& name, Task task = nullptr);
    virtual ~Thread();

    // 禁止拷贝
    Thread(const Thread&) = delete;
    Thread& operator=(const Thread&) = delete;

    /**
     * @brief 启动线程并注册到全局监控器。
     * @return 如果成功启动返回 true，如果已经在运行则返回 false。
     */
    bool start();

    /**
     * @brief 停止线程并从全局监控器注销。
     * 将运行标志设置为 false，唤醒可能的休眠，并等待线程退出。
     */
    void stop();

    /**
     * @brief 等待线程结束。
     */
    void join();

    /**
     * @brief 检查线程是否正在运行并更新循环计数器。
     * 
     * 重要：此方法具有增加循环计数器的副作用。
     * 旨在每次循环迭代中调用一次。
     * 示例：while (isRunning()) { ... }
     * 
     * @return 如果线程应继续运行则返回 true。
     */
    bool isRunning();

    /**
     * @brief 定期检查所有注册线程的状态和效率。
     * 
     * 此方法应从主应用程序循环（例如，每次循环迭代或每秒）调用。
     * 它内部会限制检查频率（例如，每60秒一次），因此可以频繁调用。
     */
    static void checkAllThreads();

    std::string getName() const;
    std::string getId() const;

    // 监控器内部使用
    uint64_t getLoopCount() const;

    /**
     * @brief 静态休眠辅助函数（毫秒）。
     * 简单的 std::this_thread::sleep_for 封装。
     * @param ms 休眠毫秒数
     */
    static void Sleep(uint64_t ms);

    /**
     * @brief 静态休眠辅助函数（微秒）。
     * @param us 休眠微秒数
     */
    static void Usleep(uint64_t us);

    /**
     * @brief 可中断的休眠（毫秒）。
     * 
     * 在休眠期间如果调用了 stop()，此函数会立即返回 false。
     * 推荐在 run() 循环中使用此函数替代 Sleep()，以实现快速退出。
     * 
     * @param ms 休眠毫秒数
     * @return true 如果休眠完成，false 如果被中断（线程停止）。
     */
    bool sleep(uint64_t ms);

protected:
    /**
     * @brief 线程入口点。
     * 
     * 如果构造函数提供了 Task，默认实现将调用它。
     * 如果继承自 Thread，可以重写此方法以实现自定义逻辑。
     * 
     * 请使用 while(isRunning()) { ... } 循环模式以确保监控工作正常。
     */
    virtual void run();

private:
    void threadEntry();

    std::string m_name;
    std::string m_id;
    std::atomic<bool> m_running;
    std::unique_ptr<std::thread> m_thread;
    Task m_task;
    
    // 用于可中断休眠的条件变量
    std::mutex m_wakeMutex;
    std::condition_variable m_wakeCv;

    // 性能监控
    std::atomic<uint64_t> m_totalCount;
};

} // namespace Utils
