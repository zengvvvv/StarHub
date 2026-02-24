#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
cd "${ROOT_DIR}"
echo "[Build] Configure (Ninja, ENABLE_PUBSUB_ZMQ=ON, BUILD_THIRD=OFF)"
cmake -S . -B build -G "Ninja" -DBUILD_THIRD=OFF -DENABLE_PUBSUB_ZMQ=ON
echo "[Build] Compile all"
cmake --build build --config Release --target TopicManagerModule ThreadPublisherModule StatusMonitorModule SubscriberModule App
echo "[Build] Done"
