#pragma once

#include <string>
#include <thread>
#include <atomic>
#include <mutex>

namespace Utils {

/**
 * @brief Thread base class with loop counting and efficiency monitoring.
 * 
 * Encapsulates std::thread with start/stop control.
 * Features:
 * 1. Lifecycle logging (start/stop).
 * 2. Performance & Liveness monitoring: 
 *    - Uses a PASSIVE global monitor (N+0 model).
 *    - The main application loop MUST call Thread::checkAllThreads() periodically.
 *    - Tracks total loop count to calculate running efficiency (loops/sec) and detect blocking.
 */
class Thread {
public:
    explicit Thread(const std::string& name);
    virtual ~Thread();

    // Disable copy
    Thread(const Thread&) = delete;
    Thread& operator=(const Thread&) = delete;

    /**
     * @brief Start the thread and register to global monitor.
     * @return true if started successfully, false if already running.
     */
    bool start();

    /**
     * @brief Stop the thread and unregister from global monitor.
     * Sets the running flag to false and waits for the thread to exit.
     */
    void stop();

    /**
     * @brief Wait for the thread to finish.
     */
    void join();

    /**
     * @brief Check if thread is running AND update loop counter.
     * 
     * IMPORTANT: This method has a side effect of incrementing the loop counter.
     * It is intended to be called ONCE per loop iteration in the run() method.
     * Example: while (isRunning()) { ... }
     * 
     * @return true if thread should continue running.
     */
    bool isRunning();

    /**
     * @brief Periodically check all registered threads for status and efficiency.
     * 
     * This method should be called from the main application loop (e.g., every loop iteration or 1s).
     * It internally throttles the check frequency (e.g., once every 60s), so it is safe to call frequently.
     */
    static void checkAllThreads();

    std::string getName() const;
    std::string getId() const;

    // Internal use for monitor
    uint64_t getLoopCount() const;

protected:
    /**
     * @brief Thread entry point. Must be implemented by derived classes.
     * Use while(isRunning()) { ... } loop pattern to ensure monitoring works.
     */
    virtual void run() = 0;

private:
    void threadEntry();

    std::string m_name;
    std::string m_id;
    std::atomic<bool> m_running;
    std::unique_ptr<std::thread> m_thread;
    
    // Performance monitoring
    // Use memory_order_relaxed for minimal overhead on embedded multi-core CPUs.
    // This counter is updated frequently (per loop) but read infrequently (monitor check).
    // Strict consistency is not required for monitoring statistics.
    std::atomic<uint64_t> m_totalCount;
};

} // namespace Utils
