#!/bin/bash
set -e

# Kill any existing App instances
pkill -f "./build/bin/App" || true

# Start WatchdogNode
echo "Starting WatchdogNode..."
# WatchdogNode will start CoreService, MonitorNode, and BusinessNode automatically
./build/bin/App --process_name=WatchdogNode &
PID_WD=$!

echo "Watchdog started (PID $PID_WD). It will manage other processes."
echo "Press Ctrl+C to stop."

# Wait for Watchdog
wait $PID_WD
