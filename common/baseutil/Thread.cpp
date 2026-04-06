#include "baseutil/Thread.h"
#include "baseutil/Logger.h"
#include <spdlog/fmt/fmt.h>
#include <sstream>
#include <chrono>
#include <ctime>
#include <vector>
#include <algorithm>
#include <map>

#if defined(__linux__) || defined(__APPLE__)
#include <pthread.h>
#endif

namespace Utils {

using namespace BaseUtil; // 用于 Logger 宏

// ============================================================================
// 内部全局监控器（单例）
// ============================================================================
class GlobalThreadMonitor {
public:
    static GlobalThreadMonitor& instance() {
        static GlobalThreadMonitor inst;
        return inst;
    }

    void add(Thread* t) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_threads.push_back(t);
        m_lastCounts[t] = t->getLoopCount();
    }

    void remove(Thread* t) {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = std::remove(m_threads.begin(), m_threads.end(), t);
        if (it != m_threads.end()) {
            m_threads.erase(it, m_threads.end());
        }
        m_lastCounts.erase(t);
    }

    void check() {
        auto now = std::chrono::steady_clock::now();
        if (now - m_lastCheckTime < std::chrono::seconds(60)) {
            return;
        }
        m_lastCheckTime = now;

        std::lock_guard<std::mutex> lock(m_mutex);
        for (auto* t : m_threads) {
            if (!t->isRunning()) continue;

            uint64_t currentCount = t->getLoopCount();
            uint64_t lastCount = m_lastCounts[t];
            uint64_t diff = currentCount - lastCount;
            
            m_lastCounts[t] = currentCount;

            if (diff <= 1) { 
                LOGS_WARN("Thread {} ALARM: Loop count stalled (Diff: {}, Total: {}). Possible deadlock/block or idle.", 
                    t->getName(), diff, currentCount);
            } else {
                double rate = diff / 60.0;
                LOGS_INFO("Thread {} status: OK. Total Loops: {}, Rate: {:.2f} loops/sec", 
                    t->getName(), currentCount, rate);
            }
        }
    }

private:
    GlobalThreadMonitor() : m_lastCheckTime(std::chrono::steady_clock::now()) {}
    ~GlobalThreadMonitor() = default;

    std::mutex m_mutex;
    std::vector<Thread*> m_threads;
    std::map<Thread*, uint64_t> m_lastCounts;
    std::chrono::steady_clock::time_point m_lastCheckTime;
};

// ============================================================================
// 线程实现
// ============================================================================

Thread::Thread(const std::string& name, Task task)
    : m_name(name), m_running(false), m_totalCount(0), m_task(std::move(task)) {
}

Thread::~Thread() {
    stop();
}

bool Thread::start() {
    if (m_running.exchange(true)) {
        return false;
    }

    m_totalCount.store(0, std::memory_order_relaxed);
    GlobalThreadMonitor::instance().add(this);
    m_thread = std::make_unique<std::thread>(&Thread::threadEntry, this);

    LOGS_INFO("Thread {} started", m_name);
    return true;
}

void Thread::stop() {
    if (!m_running.exchange(false)) {
        return;
    }

    // 唤醒可能正在 sleep() 中等待的线程
    {
        std::lock_guard<std::mutex> lock(m_wakeMutex);
        m_wakeCv.notify_all();
    }

    GlobalThreadMonitor::instance().remove(this);

    if (m_thread && m_thread->joinable()) {
        m_thread->join();
    }

    LOGS_INFO("Thread {} stopped. Final Loop Count: {}", m_name, m_totalCount.load());
}

void Thread::join() {
    if (m_thread && m_thread->joinable()) {
        m_thread->join();
    }
}

bool Thread::isRunning() {
    if (m_running.load(std::memory_order_relaxed)) {
        m_totalCount.fetch_add(1, std::memory_order_relaxed);
        return true;
    }
    return false;
}

void Thread::checkAllThreads() {
    GlobalThreadMonitor::instance().check();
}

std::string Thread::getName() const {
    return m_name;
}

std::string Thread::getId() const {
    return m_id;
}

uint64_t Thread::getLoopCount() const {
    return m_totalCount.load(std::memory_order_relaxed);
}

void Thread::Sleep(uint64_t ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

void Thread::Usleep(uint64_t us) {
    std::this_thread::sleep_for(std::chrono::microseconds(us));
}

bool Thread::sleep(uint64_t ms) {
    if (!m_running.load(std::memory_order_relaxed)) {
        return false;
    }
    
    std::unique_lock<std::mutex> lock(m_wakeMutex);
    // wait_for 返回值：若超时返回 false，若谓词为真返回 true
    // 我们的谓词是 !m_running。
    // 如果超时（即正常休眠结束），谓词仍为 false（m_running 为 true），wait_for 返回 false。
    // 如果被 notify 且 m_running 变 false，wait_for 返回 true。
    bool stopped = m_wakeCv.wait_for(lock, std::chrono::milliseconds(ms), [this] { 
        return !m_running.load(std::memory_order_relaxed); 
    });
    
    // 如果 stopped 为 true，说明被中断了，返回 false
    // 如果 stopped 为 false，说明超时了，返回 true
    return !stopped;
}

void Thread::run() {
    if (m_task) {
        m_task();
    }
}

void Thread::threadEntry() {
#if defined(__linux__) || defined(__APPLE__)
    pthread_setname_np(pthread_self(), m_name.substr(0, 15).c_str());
#endif

    std::stringstream ss;
    ss << std::this_thread::get_id();
    m_id = ss.str();

    try {
        run();
    } catch (const std::exception& e) {
        LOGS_ERROR("Thread {} exception: {}", m_name, e.what());
    } catch (...) {
        LOGS_ERROR("Thread {} unknown exception", m_name);
    }
}

} // namespace Utils
