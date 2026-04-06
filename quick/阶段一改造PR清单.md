# 阶段一改造 PR 清单（1-2 周）

本文将“高优先级改造项”拆解为可执行的最小 PR，目标是降低一次性改动风险，确保每个 PR 都可独立回归和回滚。

## PR-0：应用层 CMake 父子目录聚合修正

### 目标

- 修复 `app/CMakeLists.txt` 未按父目录聚合子目录管理的问题。
- 让 `app/` 与 `common/` 的编排模式一致，减少子工程“存在但未接线”的风险。

### 主要改动

- 在 `app/CMakeLists.txt` 中增加对子目录的 `add_subdirectory(...)`：
  - `app/app`
  - `app/TopicManagerService`
  - `app/ZmqTest`
- 对依赖未满足的测试目标采用条件守卫：
  - `app/test/test_datatypes_main.cpp` 构建的 `test_datatypes` 依赖 `datatypes` target
  - `test_logger` 依赖模块 target（`LogManagerModule`、`TopicManagerModule`）

### 验收标准

- 父目录可见子目录接线，构建日志中能看到被纳入或被条件跳过的子工程。
- 默认构建不因缺失可选依赖而失败。

### 风险与回滚

- 风险：直接纳入所有子目录会触发缺失 target 导致构建失败。
- 回滚：保留条件守卫并逐步补齐依赖后再放开。

## PR-1：统一模块导出 ABI（create_module/destroy_module）

### 目标

- 统一动态模块导出符号，消除 `create` 与 `CreateModule` 并存导致的加载失败风险。
- 为后续模块热插拔和版本演进打稳定 ABI 基线。

### 主要改动

- 在 `include/modulecore/IModule.h` 增加统一导出约定（函数签名与导出宏）。
- 在 `common/modulecore/ModuleManager.cpp` 调整 `dlsym` 查找为统一符号（建议先向后兼容旧符号一个版本）。
- 在模块实现中统一导出函数：
  - `module/StatusMonitorModule/StatusMonitorModule.cpp`
  - `module/ThreadPublisherModule/ThreadPublisherModule.cpp`
  - 其余导出不一致模块（按检索结果补齐）

### 验收标准

- 默认模块均可成功 `dlopen + dlsym + load + start`。
- 日志中不再出现导出符号找不到错误。
- 兼容期内旧模块仍可加载（如保留 fallback）。

### 风险与回滚

- 风险：旧模块二进制与新加载器 ABI 不匹配。
- 回滚：保留旧符号 fallback（`create` / `CreateModule`）即可快速恢复。

## PR-2：补齐生命周期闭环（executeAll 与状态机语义）

### 目标

- 让 `IModule` 与 `ModuleManager` 生命周期语义一致，避免接口与调度脱节。

### 主要改动

- 在 `include/modulecore/ModuleManager.h` 显式声明 `executeAll()`。
- 在 `common/modulecore/ModuleManager.cpp` 实现统一调度策略：
  - 遍历模块执行 `execute()`
  - 处理返回值与异常（例如失败计数、告警、降级）
- 校验 `app/app/main.cpp` 与 `app/main.cpp` 的调用路径一致性。

### 验收标准

- 编译通过，`executeAll()` 可被主循环稳定调用。
- 模块 `execute()` 失败时有明确行为（日志+策略），不出现静默失败。

### 风险与回滚

- 风险：某些模块未实现期望 execute 语义导致误判。
- 回滚：保留“失败仅告警不熔断”的兼容策略，逐步收紧。

## PR-3：配置加载失败语义修正（fail-fast）

### 目标

- 关键配置加载失败时立即失败，避免系统以“假成功”运行。

### 主要改动

- 修改 `common/baseutil/Config.cpp` 中 `Config::init` 的返回语义：
  - `load(path)` 失败时返回 `false`
  - 明确错误日志上下文（path、errno/原因）
- 梳理调用方处理逻辑：
  - `app/app/main.cpp`
  - `app/main.cpp`（如果使用配置初始化）

### 验收标准

- 配置不存在/损坏时，启动流程可明确失败并给出可定位日志。
- 正常配置路径下行为与原逻辑一致。

### 风险与回滚

- 风险：已有脚本依赖“失败也继续”行为。
- 回滚：增加临时兼容开关（例如环境变量允许非严格模式）。

## PR-4：测试纳入 CTest 主链路

### 目标

- 将现有测试目标纳入默认测试流程，避免“有测试文件但不执行”。

### 主要改动

- 在合适层级启用 `enable_testing()`。
- 在测试 CMake 中补充 `add_test(...)`。
- 修正 `app/test/CMakeLists.txt` 只构建单一测试的问题，逐步纳入已有测试源码。

### 验收标准

- `ctest --output-on-failure` 能执行阶段一纳入的全部测试。
- CI（若已有）可直接调用统一测试命令。

### 风险与回滚

- 风险：现存测试依赖环境（端口/文件）导致 flaky。
- 回滚：先分层纳入（稳定单测先入，集成测试后入），并在 CI 分组执行。

## 建议执行顺序

1. PR-0（应用层 CMake 聚合修正）
2. PR-1（ABI 统一）
3. PR-2（生命周期闭环）
4. PR-3（配置 fail-fast）
5. PR-4（测试接入）

该顺序的原因是：先修复构建接线，再稳定模块加载和调度契约，随后收紧失败语义，最后用测试兜底回归。

## 每个 PR 的统一检查清单

- 编译：`./quick/build.sh`
- 运行：最小启动路径可执行（主进程 + 关键模块）
- 日志：无新增高频错误日志
- 回归：受影响测试用例通过
- 文档：更新对应设计说明/README 索引
