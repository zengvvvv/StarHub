#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
cd "${ROOT_DIR}"

echo "[Step] Kill running App if any"
pkill -f "App" || true

echo "[Step] Ensure modules.json exists"
if [ ! -f "quick/modules.json" ]; then
  cat > quick/modules.json <<EOF
{
  "service_address": "tcp://localhost:15500",
  "modules": [
    {"name":"TopicManagerModule","priority":"P0"},
    {"name":"StatusMonitorModule","priority":"P2"},
    {"name":"SubscriberModule","priority":"P2"},
    {"name":"ThreadPublisherModule","priority":"P2"}
  ]
fi

echo "[Step] Configure CMake (ENABLE_PUBSUB_ZMQ=ON, BUILD_THIRD=OFF)"

echo "[Step] Configure CMake (ENABLE_PUBSUB_ZMQ=ON, BUILD_THIRD=OFF)"
cmake -S . -B build -G "Ninja" -DBUILD_THIRD=OFF -DENABLE_PUBSUB_ZMQ=ON

echo "[Step] Build"
cmake --build build --config Release

echo "[Step] Ensure libzmq.so is available"
if [ -f "build/third/zeromq/lib/libzmq.so" ]; then
  cp -f "build/third/zeromq/lib/libzmq.so" "build/bin/libzmq.so" || true
  cp -f "build/third/zeromq/lib/libzmq.so" "build/bin/modules/libzmq.so" || true
fi

echo "[Run] build/bin/App"
export LD_LIBRARY_PATH="${ROOT_DIR}/build/third/zeromq/lib:${LD_LIBRARY_PATH:-}"
"build/bin/App"
