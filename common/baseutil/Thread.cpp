#include "baseutil/Thread.h"
#include "baseutil/Logger.h"
#include <spdlog/fmt/fmt.h>
#include <sstream>
#include <chrono>
#include <ctime>
#include <vector>
#include <algorithm>
#include <map>
#include <condition_variable>

#if defined(__linux__) || defined(__APPLE__)
#include <pthread.h>
#endif

namespace Utils {

using namespace BaseUtil; // For Logger macros

// ============================================================================
// Internal Global Monitor (Singleton)
// Solves the "N+0" thread issue by running check logic in main thread.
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
        // Initialize last count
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
        // Check if 60 seconds have passed since last check
        if (now - m_lastCheckTime < std::chrono::seconds(60)) {
            return;
        }
        
        // Update last check time
        m_lastCheckTime = now;

        std::lock_guard<std::mutex> lock(m_mutex);
        for (auto* t : m_threads) {
            // We use isRunning() here but be careful not to increment count via isRunning() call
            // But Thread::isRunning() increments count. 
            // Calling it once per 60s is negligible.
            if (!t->isRunning()) continue;

            uint64_t currentCount = t->getLoopCount();
            uint64_t lastCount = m_lastCounts[t];
            uint64_t diff = currentCount - lastCount;
            
            // Update for next time
            m_lastCounts[t] = currentCount;

            if (diff <= 1) { // Threshold 1 because monitor itself adds 1 via isRunning() check!
                LOGS_WARN("Thread {} ALARM: Loop count stalled (Diff: {}, Total: {}). Possible deadlock/block or idle.", 
                    t->getName(), diff, currentCount);
            } else {
                // Calculate rough rate (loops per second)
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
// Thread Implementation
// ============================================================================

Thread::Thread(const std::string& name)
    : m_name(name), m_running(false), m_totalCount(0) {
}

Thread::~Thread() {
    stop();
}

bool Thread::start() {
    if (m_running.exchange(true)) {
        return false;
    }

    m_totalCount.store(0, std::memory_order_relaxed);

    // Register to Global Monitor
    GlobalThreadMonitor::instance().add(this);

    // Start worker thread
    m_thread = std::make_unique<std::thread>(&Thread::threadEntry, this);

    LOGS_INFO("Thread {} started", m_name);
    return true;
}

void Thread::stop() {
    if (!m_running.exchange(false)) {
        return;
    }

    // Unregister from Global Monitor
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
    // Side effect: increment loop count
    // This assumes isRunning() is called once per loop iteration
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
