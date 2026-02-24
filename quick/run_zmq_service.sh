#!/usr/bin/env bash
set -e
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
cd "$ROOT_DIR"
cmake -S . -B build -G "Ninja" -DBUILD_THIRD=ON
cmake --build build --config Release
cp -f build/third/zeromq/bin/libzmq.dll build/bin/ || true
echo "Starting TopicManagerService..."
exec build/bin/TopicManagerService.exe
