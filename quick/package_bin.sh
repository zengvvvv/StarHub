#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
BIN="${ROOT_DIR}/build/bin"
MOD="${BIN}/modules"
mkdir -p "${BIN}/quick" "${MOD}"
echo "[Pack] Copy modules.json to bin/quick"
if [ -f "${ROOT_DIR}/quick/modules.json" ]; then
  cp -f "${ROOT_DIR}/quick/modules.json" "${BIN}/quick/modules.json"
else
  cat > "${BIN}/quick/modules.json" <<EOF
{"service_address":"tcp://localhost:15500","modules":[{"name":"TopicManagerModule","priority":"P0"},{"name":"StatusMonitorModule","priority":"P2"},{"name":"SubscriberModule","priority":"P2"},{"name":"ThreadPublisherModule","priority":"P2"}]}
EOF
fi
echo "[Pack] Ensure libzmq.so present"
if [ -f "${ROOT_DIR}/build/third/zeromq/lib/libzmq.so" ]; then
  cp -f "${ROOT_DIR}/build/third/zeromq/lib/libzmq.so" "${BIN}/libzmq.so" || true
  cp -f "${ROOT_DIR}/build/third/zeromq/lib/libzmq.so" "${MOD}/libzmq.so" || true
fi
echo "[Pack] Done. Run:"
echo "  export LD_LIBRARY_PATH=${ROOT_DIR}/build/third/zeromq/lib:\${LD_LIBRARY_PATH}"
echo "  ${BIN}/App"
