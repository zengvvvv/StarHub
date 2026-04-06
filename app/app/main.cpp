#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include "baseutil/Config.h"
#include "baseutil/Thread.h"
#include "modulecore/ModuleManager.h"

// Helper to parse args
std::string getProcessName(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg.find("--process_name=") == 0) {
            return arg.substr(15);
        }
    }
    return "";
}

int main(int argc, char* argv[]) {
    // 1. Initialize Config
    std::string configPath = "../conf/modules.json"; 
    
    // 2. Determine Mode
    std::vector<std::pair<std::string, int>> plan;
    std::string processName = getProcessName(argc, argv);
    
    if (argc == 1 || processName.empty()) {
        // Daemon Mode
        std::cout << "[Main] Starting Daemon (Watchdog)..." << std::endl;
        plan.push_back({"WatchdogModule", 1});
    } else {
        // Process Mode
        std::cout << "[Main] Starting Process: " << processName << std::endl;
        if (Utils::Config::instance().init(configPath)) {
            auto modules = Utils::Config::instance().getModules(processName);
            for (const auto& m : modules) {
                plan.push_back({m.name, m.priority});
            }
        } else {
            std::cerr << "[Main] Warning: Could not load config at " << configPath << std::endl;
        }
    }

    // 3. Load Modules
    Module::ModuleManager& mm = Module::ModuleManager::instance();
    for (const auto& p : plan) {
        if (!mm.loadModule(p.first)) {
            std::cerr << "[Main] Failed to load module: " << p.first << std::endl;
        } else {
            std::cout << "[Main] Loaded module: " << p.first << std::endl;
        }
    }

    // 4. Start Modules
    mm.startAll();

    // 5. Main Loop (Single Threaded Event Loop)
    // Optimization: Use main thread for periodic tasks instead of dedicated threads.
    while (true) {
        // Sleep for a short interval (e.g. 100ms) to allow responsive handling
        // N+0 Mode: Main loop drives module execution
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        // Periodic check for config updates
        Utils::Config::instance().checkReload();

        // 3. [新增] 驱动线程监控
        // 内部会自动节流 (默认60s)，不会阻塞主循环
        Utils::Thread::checkAllThreads(); 
        
        // Execute periodic tasks for modules (e.g. Watchdog checks)
        mm.executeAll();
    }

    // 6. Stop
    mm.stopAll();
    return 0;
}
