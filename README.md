# 星枢 StraHub

> 模块化运行时框架（Modular Runtime Framework）

本项目严格遵循特定的目录结构和开发规范。

## 快速入门

详细的工程目录结构和开发规范请参考：[quick/概要设计说明书.md](quick/概要设计说明书.md) 和 [quick/详细设计说明书.md](quick/详细设计说明书.md)。

框架分层、核心组件与演进建议可参考：[quick/框架结构与改进建议.md](quick/框架结构与改进建议.md)

## 构建与运行

请使用 `quick/build.sh` 脚本进行构建：
```bash
./quick/build.sh
```

## 目录概览

- `app/`: 应用程序源码
- `common/`: 公共组件源码
- `module/`: 模块源码
- `third/`: 第三方库源码
- `include/`: 头文件
- `lib/`: 库文件
- `build/`: 构建输出
- `quick/`: 脚本和文档
