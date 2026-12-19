#!/usr/bin/env bash
# Coordinated SeaLaunch-Mini lake takeoff run:
#   - capture the Gazebo GUI window with xwd for 14 s
#   - 1.5 s after capture starts, run run_demo.py (10 s of setpoint + telemetry)
# Prerequisites: lake GUI scene is running (run_gui.sh).
set +u
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEMO_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
WORK="$DEMO_DIR/work"
mkdir -p "$WORK"
WS="${SEALAUNCH_WS:-/root/sealaunch_ws}"
source /opt/ros/noetic/setup.bash
source "$WS/devel/setup.bash"
export DISPLAY="${DISPLAY:-:0}"
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/mnt/wslg/runtime-dir}"

export OUT_CSV="$WORK/demo_takeoff.csv"
bash "$SCRIPT_DIR/capture_xwd.sh" 14 "$WORK/xwd_frames" > "$WORK/capture.log" 2>&1 &
CAP_PID=$!
sleep 1.5
python3 "$SCRIPT_DIR/run_demo.py" | tee "$WORK/run_demo.log"
wait "$CAP_PID"
cat "$WORK/capture.log"
